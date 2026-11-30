//! Adapter for the experimental expression and simple statement parser in `compiler/parser.rn`.
//!
//! The Ran VM receives token kinds relative to the expression or statement tail.
//! It writes [status, consumed tokens, end of records] followed by postfix records
//! [node kind, token offset, child/field count]. Bindings prepend [10, name offset,
//! is mutable]. A `for` header ends each expression with [11, start, end];
//! statement calls end with [12, 0, argument count]. Rust retains token payloads,
//! builds the Expr AST and shares the existing semantic checks. Struct values
//! end in [13, field token, 0], then [14, type token, field count]. Pattern
//! records 15–17 encode a literal/wildcard, a negative integer, or an enum
//! variant with binding names. A match expression emits 18 after its scrutinee,
//! 19 after each arm value (with patterns preceding that value), and 20 at }.
//! Statement match arms use just the pattern records; => is not consumed.
use super::{binary_operator, compile, runtime, Expr, MatchExprArm, MatchPattern, Parser, Token};
use std::sync::OnceLock;

const SOURCE: &str = include_str!("../compiler/parser.rn");
const MAX_WINDOW: usize = 4096;
// Each nested list, struct or match can add two VM frames per expression.
// Leave room for main, the statement wrapper and pattern helpers under the cap of 256.
const MAX_RAN_DEPTH: usize = 124;

fn token_kind(token: &Token, struct_name: bool) -> i64 {
    match token {
        Token::Number(_) => 1,
        Token::Float(_) => 42,
        Token::String(_) => 43,
        Token::Ident(name) => match name.as_str() {
            "true" => 4,
            "false" => 5,
            "unsafe" => 6,
            "match" => 7,
            "mut" if struct_name => 34,
            "mut" => 33,
            "let" if struct_name => 36,
            "let" => 35,
            "_" if struct_name => 38,
            "_" => 37,
            _ if struct_name => 3,
            _ => 2,
        },
        Token::LParen => 8,
        Token::RParen => 9,
        Token::LBracket => 10,
        Token::RBracket => 11,
        Token::LBrace => 12,
        Token::RBrace => 13,
        Token::Comma => 14,
        Token::Dot => 15,
        Token::ColonColon => 16,
        Token::Semicolon => 17,
        Token::Equal => 18,
        Token::OrOr => 20,
        Token::AndAnd => 21,
        Token::EqualEqual => 22,
        Token::BangEqual => 23,
        Token::Less => 24,
        Token::LessEqual => 25,
        Token::Greater => 26,
        Token::GreaterEqual => 27,
        Token::Plus => 28,
        Token::Minus => 29,
        Token::Star => 30,
        Token::Slash => 31,
        Token::Bang => 32,
        Token::Colon => 39,
        Token::Pipe => 40,
        Token::FatArrow => 41,
        _ => 0, // EOF or punctuation that can only terminate an expression.
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum StatementForm {
    Binding = 1,
    DelimitedCall = 2,
    Assignment = 3,
    Return = 4,
    Condition = 5,
    Call = 6,
    ForHeader = 7,
    Patterns = 8,
}

pub(super) struct StatementTail {
    // Binding names are token positions in the original source, not offsets.
    pub(super) binding: Option<(usize, bool)>,
    pub(super) value: Option<Expr>,
    pub(super) end: usize,
}

fn run_window(kinds: Vec<i64>, budget: usize, form: Option<StatementForm>, allow_struct: bool) -> Result<Vec<i64>, String> {
    static IR: OnceLock<Result<String, String>> = OnceLock::new();
    let ir = IR.get_or_init(|| compile(SOURCE)).as_ref()
        .map_err(|error| format!("не удалось собрать парсер на Ran: {error}"))?;
    let size = 3 + 3 * kinds.len();
    let mut input = kinds;
    input.push(-1); // Not EOF: the parser requests a larger window if it reaches this sentinel.
    let parameters = [
        ("depth_budget", budget as i64),
        ("statement_form", form.map_or(0, |form| form as i64)),
        ("struct_literals", i64::from(allow_struct)),
    ];
    runtime::run_bootstrap_ir(ir, input, size, &parameters)
        .map_err(|error| format!("парсер на Ran: {error}"))
}

fn bad_record() -> String {
    "парсер на Ran: повреждённая запись дерева выражения".into()
}

// Returns token count and only the occupied payload records (without the header).
fn parse_window(parser: &Parser, form: Option<StatementForm>) -> Result<Option<(usize, Vec<i64>)>, String> {
    let tokens = &parser.tokens[parser.pos..];
    let max = tokens.len().min(MAX_WINDOW);
    let mut len = max.min(32);
    while len > 0 {
        let kinds = tokens[..len].iter().map(|token| {
            let struct_name = matches!(token, Token::Ident(name) if parser.struct_names.contains_key(name));
            token_kind(token, struct_name)
        }).collect();
        let used_depth = if form.is_some() { parser.expression_depth } else { parser.expression_depth - 1 };
        let budget = (super::EXPRESSION_DEPTH_LIMIT - used_depth).min(MAX_RAN_DEPTH);
        let mut records = run_window(kinds, budget, form, parser.allow_struct_literal)?;
        match records[0] {
            0 => return Ok(None),
            1 => {
                let consumed = usize::try_from(records[1]).map_err(|_| bad_record())?;
                let end = usize::try_from(records[2]).map_err(|_| bad_record())?;
                if consumed == 0 || consumed >= len || !(3..=records.len()).contains(&end) || end % 3 != 0 {
                    return Err(bad_record());
                }
                records.truncate(end);
                records.drain(..3);
                return Ok(Some((consumed, records)));
            }
            2 if len < max => len = (len * 2).min(max),
            2 => return Ok(None),
            _ => return Err(bad_record()),
        }
    }
    Ok(None)
}

pub(super) fn try_expression(parser: &Parser) -> Result<Option<(Expr, usize)>, String> {
    let Some((consumed, records)) = parse_window(parser, None)? else { return Ok(None); };
    let end = parser.pos + consumed;
    Ok(decode(parser, &parser.tokens[parser.pos..end], &records)?.map(|expr| (expr, end)))
}

pub(super) fn try_statement(parser: &Parser, form: StatementForm) -> Result<Option<StatementTail>, String> {
    let Some((consumed, records)) = parse_window(parser, Some(form))? else { return Ok(None); };
    let end = parser.pos + consumed;
    let tokens = &parser.tokens[parser.pos..end];
    let (binding, expr_records) = if form == StatementForm::Binding {
        let [10, offset, mutable, rest @ ..] = records.as_slice() else { return Err(bad_record()); };
        let offset = usize::try_from(*offset).map_err(|_| bad_record())?;
        if !matches!(tokens.get(offset), Some(Token::Ident(_))) || !matches!(mutable, 0 | 1) {
            return Err(bad_record());
        }
        (Some((parser.pos + offset, *mutable == 1)), rest)
    } else {
        (None, records.as_slice())
    };
    let value = if form == StatementForm::Return && tokens == [Token::Semicolon] && expr_records.is_empty() {
        None
    } else {
        let Some(expr) = decode(parser, tokens, expr_records)? else { return Ok(None); };
        Some(expr)
    };
    Ok(Some(StatementTail { binding, value, end }))
}

pub(super) fn try_call(parser: &Parser) -> Result<Option<(Vec<Expr>, usize)>, String> {
    let Some((consumed, records)) = parse_window(parser, Some(StatementForm::Call))? else { return Ok(None); };
    let [exprs @ .., 12, 0, count] = records.as_slice() else { return Err(bad_record()); };
    let end = parser.pos + consumed;
    let Some(args) = decode_stack(parser, &parser.tokens[parser.pos..end], exprs)? else { return Ok(None); };
    if usize::try_from(*count).ok() != Some(args.len()) { return Err(bad_record()); }
    Ok(Some((args, end)))
}

pub(super) struct ForExpression {
    pub(super) start: usize,
    end: usize,
    records: std::ops::Range<usize>,
}

pub(super) struct ForHeader {
    origin: usize,
    records: Vec<i64>,
    pub(super) initial: ForExpression,
    pub(super) condition: ForExpression,
    pub(super) update: ForExpression,
}

impl ForHeader {
    pub(super) fn decode(&self, parser: &Parser, expr: &ForExpression) -> Result<Option<(Expr, usize)>, String> {
        if parser.pos != expr.start { return Err(bad_record()); }
        let value = decode(parser, &parser.tokens[self.origin..expr.end], &self.records[expr.records.clone()])?;
        Ok(value.map(|value| (value, expr.end)))
    }
}

pub(super) fn try_for_header(parser: &Parser) -> Result<Option<ForHeader>, String> {
    let origin = parser.pos;
    let Some((consumed, records)) = parse_window(parser, Some(StatementForm::ForHeader))? else { return Ok(None); };
    let mut from = 0;
    let mut regions = Vec::new();
    let mut previous_end = 0;
    for (i, row) in records.chunks_exact(3).enumerate() {
        if let [11, start, end] = row {
            let start = usize::try_from(*start).map_err(|_| bad_record())?;
            let end = usize::try_from(*end).map_err(|_| bad_record())?;
            if start <= previous_end || end <= start || end >= consumed || from == i * 3 { return Err(bad_record()); }
            regions.push(ForExpression { start: origin + start, end: origin + end, records: from..i * 3 });
            previous_end = end;
            from = i * 3 + 3;
        }
    }
    let [initial, condition, update] = regions.try_into().map_err(|_| bad_record())?;
    if from != records.len() || previous_end + 1 != consumed || initial.start != origin + 5
        || condition.start != initial.end + 1 || update.start != condition.end + 3 {
        return Err(bad_record());
    }
    Ok(Some(ForHeader { origin, records, initial, condition, update }))
}

fn name_at(tokens: &[Token], index: usize) -> Result<String, String> {
    match tokens.get(index) {
        Some(Token::Ident(name)) => Ok(name.clone()),
        _ => Err(bad_record()),
    }
}

fn decode_pattern(tokens: &[Token], row: &[i64]) -> Result<MatchPattern, String> {
    let at = usize::try_from(row[1]).map_err(|_| bad_record())?;
    let count = usize::try_from(row[2]).map_err(|_| bad_record())?;
    let token = tokens.get(at).ok_or_else(bad_record)?;
    match (row[0], token) {
        (15, Token::Number(n)) => Ok(MatchPattern::Int(*n)),
        (15, Token::String(s)) => Ok(MatchPattern::Str(s.clone())),
        (15, Token::Ident(s)) if s == "_" => Ok(MatchPattern::Wildcard),
        (15, Token::Ident(s)) if s == "true" || s == "false" => Ok(MatchPattern::Bool(s == "true")),
        (16, Token::Number(n)) => n.checked_neg().map(MatchPattern::Int).ok_or_else(bad_record),
        (17, Token::Ident(name)) if count <= (tokens.len() - at) / 2 => {
            let variant = name_at(tokens, at + 2)?;
            let bindings = (0..count).map(|i| name_at(tokens, at + 4 + 2 * i)).collect::<Result<_, _>>()?;
            Ok(MatchPattern::EnumVariant(name.clone(), variant, bindings))
        }
        _ => Err(bad_record()),
    }
}

pub(super) fn try_patterns(parser: &Parser) -> Result<Option<(Vec<MatchPattern>, usize)>, String> {
    let Some((consumed, records)) = parse_window(parser, Some(StatementForm::Patterns))? else { return Ok(None); };
    let end = parser.pos + consumed;
    let tokens = &parser.tokens[parser.pos..end];
    let patterns = records.chunks_exact(3).map(|row| decode_pattern(tokens, row)).collect::<Result<Vec<_>, _>>()?;
    if patterns.is_empty() || parser.tokens.get(end) != Some(&Token::FatArrow) { return Err(bad_record()); }
    Ok(Some((patterns, end)))
}

struct MatchFrame {
    start: usize,
    base: usize,
    scrutinee: Expr,
    patterns: Vec<MatchPattern>,
    arms: Vec<MatchExprArm>,
}

fn decode(parser: &Parser, tokens: &[Token], records: &[i64]) -> Result<Option<Expr>, String> {
    let Some(mut stack) = decode_stack(parser, tokens, records)? else { return Ok(None); };
    if stack.len() != 1 { return Err(bad_record()); }
    Ok(stack.pop())
}

fn decode_stack(parser: &Parser, tokens: &[Token], records: &[i64]) -> Result<Option<Vec<Expr>>, String> {
    let ident = |index| name_at(tokens, index);
    let mut stack = Vec::<Expr>::new();
    let mut unsafe_scopes = Vec::new();
    let mut fields = Vec::new();
    let mut matches = Vec::<MatchFrame>::new();
    for row in records.chunks_exact(3) {
        let at = usize::try_from(row[1]).map_err(|_| bad_record())?;
        let count = usize::try_from(row[2]).map_err(|_| bad_record())?;
        let token = tokens.get(at).ok_or_else(bad_record)?;
        let expr = match row[0] {
            0 => match token {
                Token::Number(value) => Expr::Int(*value),
                Token::Float(value) => Expr::Float(*value),
                Token::String(value) => Expr::Str(value.clone()),
                Token::Ident(name) if name == "true" || name == "false" => Expr::Bool(name == "true"),
                Token::Ident(name) => Expr::Var(name.clone()),
                _ => return Err(bad_record()),
            },
            1 => {
                let op = match token {
                    Token::Minus => "UNARY_NEG",
                    Token::Bang => "LOGICAL_NOT",
                    _ => return Err(bad_record()),
                };
                Expr::Unary(op, Box::new(stack.pop().ok_or_else(bad_record)?))
            }
            2 => {
                let (op, _) = binary_operator(token).ok_or_else(bad_record)?;
                let right = stack.pop().ok_or_else(bad_record)?;
                let left = stack.pop().ok_or_else(bad_record)?;
                Expr::Binary(Box::new(left), op.to_owned(), Box::new(right))
            }
            3 | 4 | 7 => {
                let tail = stack.len().checked_sub(count).ok_or_else(bad_record)?;
                let args = stack.split_off(tail);
                match row[0] {
                    3 => Expr::Array(args),
                    4 => {
                        let name = ident(at)?;
                        if unsafe_scopes.is_empty() && parser.unsafe_depth == 0 && parser.ffi_functions.contains_key(&name) {
                            return Ok(None); // Let stage 0 emit its existing error and source location.
                        }
                        let Ok(call) = parser.finish_call(name, args) else { return Ok(None); };
                        call
                    }
                    _ => Expr::EnumInit(ident(at)?, ident(at + 2)?, args),
                }
            }
            5 | 6 => {
                let name = ident(at)?;
                if count > (tokens.len() - at - 1) / 2 { return Err(bad_record()); }
                let path: Vec<_> = (1..=count).map(|n| ident(at + 2 * n)).collect::<Result<_, _>>()?;
                if row[0] == 5 {
                    let name = if path.is_empty() { name } else { format!("{name}__{}", path.join("__")) };
                    Expr::Index(name, Box::new(stack.pop().ok_or_else(bad_record)?))
                } else {
                    Expr::Field(name, path)
                }
            }
            8 => {
                unsafe_scopes.push((at, stack.len()));
                continue;
            }
            9 => {
                if unsafe_scopes.pop() != Some((at, stack.len().checked_sub(1).ok_or_else(bad_record)?)) {
                    return Err(bad_record());
                }
                Expr::Unsafe(Box::new(stack.pop().ok_or_else(bad_record)?))
            }
            13 => {
                fields.push((ident(at)?, stack.pop().ok_or_else(bad_record)?));
                continue;
            }
            14 => {
                let tail = fields.len().checked_sub(count).ok_or_else(bad_record)?;
                Expr::StructInit(ident(at)?, fields.split_off(tail))
            }
            15..=17 => {
                let frame = matches.last_mut().ok_or_else(bad_record)?;
                frame.patterns.push(decode_pattern(tokens, row)?);
                continue;
            }
            18 => {
                if parser.in_task { return Ok(None); } // Preserve the stage 0 diagnostic.
                let scrutinee = stack.pop().ok_or_else(bad_record)?;
                matches.push(MatchFrame { start: at, base: stack.len(), scrutinee, patterns: Vec::new(), arms: Vec::new() });
                continue;
            }
            19 => {
                let frame = matches.last_mut().ok_or_else(bad_record)?;
                if frame.patterns.is_empty() || stack.len() != frame.base + 1 { return Err(bad_record()); }
                frame.arms.push(MatchExprArm {
                    patterns: std::mem::take(&mut frame.patterns),
                    value: stack.pop().ok_or_else(bad_record)?,
                });
                continue;
            }
            20 => {
                let frame = matches.pop().ok_or_else(bad_record)?;
                if frame.start != at || frame.base != stack.len() || !frame.patterns.is_empty() { return Err(bad_record()); }
                Expr::Match(Box::new(frame.scrutinee), frame.arms)
            }
            _ => return Err(bad_record()),
        };
        stack.push(expr);
    }
    if !unsafe_scopes.is_empty() || !fields.is_empty() || !matches.is_empty() { return Err(bad_record()); }
    Ok(Some(stack))
}

#[cfg(test)]
mod tests {
    use super::*;
    use super::super::{compile_with_frontend, lexer, Frontend};

    fn raw_window(source: &str, budget: usize, form: Option<StatementForm>) -> Vec<i64> {
        raw_with_structs(source, budget, form, &[], true)
    }

    fn raw_with_structs(source: &str, budget: usize, form: Option<StatementForm>, names: &[&str], allow_struct: bool) -> Vec<i64> {
        let (tokens, _) = lexer::lex_with_spans(source).unwrap();
        let kinds = tokens.iter().map(|token| {
            token_kind(token, matches!(token, Token::Ident(name) if names.contains(&name.as_str())))
        }).collect();
        run_window(kinds, budget, form, allow_struct).unwrap()
    }

    fn raw(source: &str, budget: usize) -> Vec<i64> { raw_window(source, budget, None) }

    #[test]
    fn ran_builds_statement_records_and_consumes_the_delimiters() {
        let records = raw_window("mut x = 2 + 3; print(9);", 128, Some(StatementForm::Binding));
        assert_eq!(&records[..15], &[1, 7, 15, 10, 1, 1, 0, 3, 0, 0, 5, 0, 2, 4, 0]);
        let records = raw_window("= 9; }", 128, Some(StatementForm::Assignment));
        assert_eq!(&records[..6], &[1, 3, 6, 0, 1, 0]);
        let records = raw_window("(x); }", 128, Some(StatementForm::DelimitedCall));
        assert_eq!(&records[..6], &[1, 4, 6, 0, 1, 0]);
        let records = raw_window("(x) {", 128, Some(StatementForm::Condition));
        assert_eq!(&records[..6], &[1, 3, 6, 0, 1, 0]);
        assert_eq!(&raw_window("; }", 128, Some(StatementForm::Return))[..3], &[1, 1, 3]);
        assert_eq!(&raw_window("x; }", 128, Some(StatementForm::Return))[..6], &[1, 2, 6, 0, 0, 0]);
    }

    #[test]
    fn ran_records_call_arguments_and_all_three_for_expressions() {
        let call = raw_window("(x, y + 2);", 128, Some(StatementForm::Call));
        assert_eq!(&call[..18], &[1, 8, 18, 0, 1, 0, 0, 3, 0, 0, 5, 0, 2, 4, 0, 12, 0, 2]);
        let empty = raw_window("();", 128, Some(StatementForm::Call));
        assert_eq!(&empty[..6], &[1, 3, 6, 12, 0, 0]);
        let header = raw_window("(let mut i = 0; i < 3; i = i + 1) {", 128, Some(StatementForm::ForHeader));
        assert_eq!(&header[..3], &[1, 17, 33]);
        let ranges: Vec<_> = header[3..33].chunks_exact(3).filter(|row| row[0] == 11).collect();
        assert_eq!(ranges, [[11, 5, 6], [11, 7, 10], [11, 13, 16]]);
    }

    #[test]
    fn ran_emits_nested_structs_and_match_arms_without_rust_parsing() {
        let records = raw_with_structs("A { x: B { true: 1, }, y: 2, };", 124, None, &["A", "B"], true);
        assert_eq!(&records[..24], &[1, 17, 24,
            0, 8, 0, 13, 6, 0, 14, 4, 1, 13, 2, 0, 0, 14, 0, 13, 12, 0, 14, 0, 2]);
        let disabled = raw_with_structs("A { x: 1 };", 124, None, &["A"], false);
        assert_eq!(&disabled[..6], &[1, 1, 6, 0, 0, 0]);

        // Even if struct literals are disabled on entry, match (<expr>) enables them
        // in the scrutinee. Bare match A leaves its opening brace for the arms.
        for source in ["match (A { x: 1 }) { _ => 7 }", "match A { _ => 7 }"] {
            let records = raw_with_structs(source, 124, None, &["A"], source == "match A { _ => 7 }");
            assert_eq!(records[0], 1, "{source}");
            let kinds: Vec<_> = records[3..records[2] as usize].chunks_exact(3).map(|row| row[0]).collect();
            assert!(kinds.ends_with(&[18, 15, 0, 19, 20]));
            assert_eq!(kinds.contains(&14), source.starts_with("match ("));
        }
    }

    #[test]
    fn ran_emits_pattern_alternatives_and_rejects_invalid_syntax() {
        let records = raw_window(r#"-7 | "ё" | false | Value::Pair(_, n) =>"#, 124, Some(StatementForm::Patterns));
        assert_eq!(&records[..15], &[1, 15, 15, 16, 1, 0, 15, 3, 0, 15, 5, 0, 17, 7, 2]);
        for source in ["1.5 =>", "-true =>", "Enum::Pair(x,) =>", "1 | =>", "1 {", "_::Variant =>"] {
            assert_eq!(raw_window(source, 124, Some(StatementForm::Patterns))[0], 0, "{source}");
        }
        for source in ["A { x 1 }", "A { x: 1 y: 2 }", "match x { _ => }", "match x { _ => 3; }"] {
            assert_eq!(raw_with_structs(source, 124, None, &["A"], true)[0], 0, "{source}");
        }
        // Hit the real VM budget with nested list/match helpers, not just parentheses.
        let deep = format!("{}1{}", "match 1 { _ => ".repeat(130), "}".repeat(130));
        assert_eq!(raw(&deep, MAX_RAN_DEPTH)[0], 0);
    }

    #[test]
    fn malformed_statement_tails_decline_instead_of_emitting_partial_records() {
        for (form, source) in [
            (StatementForm::Binding, "mut x 1;"),
            (StatementForm::DelimitedCall, "(x) }"),
            (StatementForm::DelimitedCall, "(x, y);"),
            (StatementForm::Assignment, "= ;"),
            (StatementForm::Return, "x }"),
            (StatementForm::Condition, "(x {"),
            (StatementForm::Call, "(x,);"),
            (StatementForm::ForHeader, "(let i = 0; i < 3; i = i + 1)"),
            (StatementForm::ForHeader, "(let mut i = 0; i < 3 i = i + 1)"),
        ] {
            assert_eq!(raw_window(source, 128, Some(form))[0], 0, "{source}");
        }
    }

    #[test]
    fn ran_builds_the_postfix_tree_without_the_rust_parser() {
        let records = raw("-x + f(2, 3) * 4 - 5;", 128);
        assert_eq!(
            &records[..records[2] as usize],
            [1, 13, 33, // success, next token, end of records
             0, 1, 0, 1, 0, 0, // x, unary -
             0, 5, 0, 0, 7, 0, 4, 3, 2, // 2, 3, f with two arguments
             0, 10, 0, 2, 9, 0, 2, 2, 0, // 4, multiply, add
             0, 12, 0, 2, 11, 0] // 5, subtract
        );
    }

    #[test]
    fn reports_window_exhaustion_not_a_partial_ast() {
        let records = run_window(vec![1, 28, 1], 128, None, true).unwrap();
        assert_eq!(records[0], 2);
        let records = run_window(vec![1, 28, 1, 0], 128, None, true).unwrap();
        assert_eq!(&records[..3], &[1, 3, 12]);
        assert_eq!(raw("(((1)))", 3)[0], 0);
        assert_eq!(raw("(((1)))", 4)[0], 1);
        assert_eq!(raw("match x { _ => 0 }", 128)[0], 1);
    }

    #[test]
    fn produces_the_same_ir_for_real_programs_and_its_own_source() {
        let wider_window = format!("fn main() {{ print(array_len([{}]) + 1); }}", vec!["42"; 100].join(","));
        for source in [
            SOURCE,
            include_str!("../compiler/lexer.rn"),
            include_str!("../examples/backend_conformance.rn"),
            include_str!("../examples/backend_language_features.rn"),
            include_str!("../examples/ffi_strlen.rn"),
            include_str!("../examples/bootstrap_match.rn"),
            &wider_window,
            "fn main() { print(!(false || true && false) || (15 - 9 - 4 == 2)); }",
            "fn main() { let xs = [1, 2, 3,]; print(xs[(1 + 1) - 1]); print(1.5 * -2.0); }",
        ] {
            assert_eq!(compile_with_frontend(source, Frontend::RanParser).unwrap(), compile(source).unwrap());
        }
    }

    #[test]
    fn retains_bootstrap_diagnostics_and_unsafe_checks() {
        for source in [
            "fn main() { print(1 + ); }",
            "struct A { x: i64 } fn main() { let a = A { x: 1, x: 2 }; }",
            "struct A { x: i64 } fn main() { let a = A { x 1 }; }",
            "fn main() { print(match true { true => 1 }); }",
            "fn main() { print(match 1 { 1.5 => 2, _ => 3 }); }",
            "fn main() { match 1 { 1 | => { print(1); } } }",
            "fn main() { spawn { print(match true { _ => 1 }); } }",
            "fn main() { let a = [1, 2; }",
            "fn id(x: i64) -> i64 { return x; } fn main() { let x = id(1,); }",
            "fn main() { print(array_len(42)); }",
            "fn main() { print(1 + true); }",
            "fn main() { let x = 1; let x = array_len(42); }",
            "fn main() { let x = 1; x = ; }",
            "fn main() { return 1 + ; }",
            "fn value() -> i64 { return; } fn main() {}",
            "fn main() { if (1) {} }",
            "fn main() { spawn { let x = 2; } }",
            "fn main() { for (let mut i = i; true; i = i + 1) {} }",
            "fn main() { for (let mut i = 0; 42; i = i + 1) {} }",
            "fn main() { for (let mut i = 0; i < 3; other = i + 1) {} }",
            "fn main() { for (let mut i = 0; i < 3; i = true) {} }",
            "fn noop() {} fn main() { noop(1,); }",
            r#"unsafe extern "C" { fn strlen(s: *const u8) -> i64; }
fn main() { print(unsafe { strlen("ok") } + strlen("not ok")); }"#,
        ] {
            assert_eq!(compile_with_frontend(source, Frontend::RanParser).unwrap_err(), compile(source).unwrap_err());
        }
    }
}
