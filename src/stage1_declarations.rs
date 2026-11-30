//! Structural syntax for the experimental Ran frontend, in one VM pass.
//!
//! Each token gets a pair [tag, offset] in the output. Header and binding
//! syntax and matching braces come from Ran; Rust retains payloads and types.
use super::{compile, runtime, Token};
use std::collections::BTreeMap;
use std::sync::OnceLock;

const SOURCE: &str = include_str!("../compiler/declarations.rn");

#[derive(Clone, Debug, PartialEq, Eq)]
pub(super) struct TypeSyntax {
    pub(super) start: usize,
    pub(super) end: usize,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub(super) struct Parameter {
    pub(super) name: usize,
    pub(super) ty: TypeSyntax,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub(super) struct Header {
    pub(super) params: Vec<Parameter>,
    pub(super) result: Option<TypeSyntax>,
    pub(super) body: usize,
}

pub(super) struct Layout {
    pub(super) headers: BTreeMap<usize, Header>,
    pub(super) enums: Vec<usize>,
    entries: Vec<i64>,
}

impl Layout {
    fn entry(&self, index: usize, tag: i64) -> Option<usize> {
        let &[actual, offset] = self.entries.get(1 + index * 2..3 + index * 2)? else { return None; };
        if actual != tag { return None; }
        usize::try_from(offset).ok()
    }

    pub(super) fn block_end(&self, open: usize) -> Option<usize> { self.entry(open, 3) }
    pub(super) fn binding_name(&self, start: usize) -> Option<usize> { self.entry(start, 4) }
    pub(super) fn field_type(&self, name: usize) -> Option<TypeSyntax> {
        Some(TypeSyntax { start: name + 2, end: self.entry(name, 6)? })
    }
    pub(super) fn variant_end(&self, name: usize) -> Option<usize> { self.entry(name, 7) }
    pub(super) fn payload_type(&self, start: usize) -> Option<TypeSyntax> {
        Some(TypeSyntax { start, end: self.entry(start, 8)? })
    }
}

fn token_kind(token: &Token) -> i64 {
    match token {
        Token::Eof => 0,
        Token::Ident(name) => match name.as_str() {
            "fn" => 2, "enum" => 3, "let" => 4, "mut" => 5, "i64" => 6, "struct" => 19, _ => 1,
        },
        Token::LParen => 7, Token::RParen => 8, Token::LBracket => 9, Token::RBracket => 10,
        Token::LBrace => 11, Token::RBrace => 12, Token::Colon => 13, Token::Comma => 14,
        Token::Equal => 15, Token::Minus => 16, Token::Greater => 17,
        _ => 18,
    }
}

pub(super) fn parse(tokens: &[Token]) -> Result<Option<Layout>, String> {
    static IR: OnceLock<Result<String, String>> = OnceLock::new();
    let ir = IR.get_or_init(|| compile(SOURCE)).as_ref()
        .map_err(|error| format!("не удалось собрать парсер объявлений на Ran: {error}"))?;
    // EOF plus two padded lookaheads: Ran logical operators are eager.
    let input = tokens.iter().map(token_kind).chain([0, 0]).collect();
    let entries = runtime::run_bootstrap_ir(ir, input, 1 + 2 * tokens.len(), &[])
        .map_err(|error| format!("парсер объявлений на Ran: {error}"))?;
    match entries[0] {
        0 => return Ok(None),
        1 => {},
        _ => return Err(bad_layout()),
    }
    let mut layout = Layout { entries, headers: BTreeMap::new(), enums: Vec::new() };
    for (index, token) in tokens.iter().enumerate() {
        if let Some(body) = layout.entry(index, 1) {
            let header = decode_header(&layout, tokens, index, body)?;
            layout.headers.insert(index, header);
        } else if let Some(name) = layout.entry(index, 5) {
            if !matches!(tokens.get(name), Some(Token::Ident(_))) { return Err(bad_layout()); }
            layout.enums.push(name);
        } else if let Some(close) = layout.block_end(index) {
            if *token != Token::LBrace || close <= index || tokens.get(close) != Some(&Token::RBrace) {
                return Err(bad_layout());
            }
        } else if let Some(name) = layout.binding_name(index) {
            if !matches!(tokens.get(name), Some(Token::Ident(_))) || tokens.get(name + 1) != Some(&Token::Equal) {
                return Err(bad_layout());
            }
        }
        if let Some(ty) = layout.field_type(index).or_else(|| layout.payload_type(index)) {
            if !valid_type(tokens, &ty) { return Err(bad_layout()); }
        }
        if let Some(end) = layout.variant_end(index) {
            if end <= index || !matches!(tokens.get(end), Some(Token::Comma | Token::RBrace)) {
                return Err(bad_layout());
            }
        }
    }
    Ok(Some(layout))
}

fn bad_layout() -> String { "парсер на Ran: повреждённая запись объявления или блока".into() }

fn valid_type(tokens: &[Token], ty: &TypeSyntax) -> bool {
    matches!(tokens.get(ty.start..ty.end),
        Some([Token::Ident(_)]) |
        Some([Token::LBracket, Token::Ident(_), Token::RBracket]))
}

fn decode_header(layout: &Layout, tokens: &[Token], start: usize, body: usize) -> Result<Header, String> {
    if body <= start + 3 || tokens.get(body) != Some(&Token::LBrace)
        || !matches!(tokens.get(start + 1), Some(Token::Ident(_))) {
        return Err(bad_layout());
    }
    let mut params = Vec::new();
    let mut cursor = start + 3;
    while tokens[cursor] != Token::RParen {
        let end = layout.entry(cursor, 2).ok_or_else(bad_layout)?;
        if end <= cursor + 2 || end >= body || !matches!(tokens[cursor], Token::Ident(_)) {
            return Err(bad_layout());
        }
        params.push(Parameter { name: cursor, ty: TypeSyntax { start: cursor + 2, end } });
        cursor = end + usize::from(tokens[end] == Token::Comma);
    }
    let result = if cursor + 1 == body { None } else {
        let start = cursor + 3;
        if start >= body { return Err(bad_layout()); }
        Some(TypeSyntax { start, end: body })
    };
    Ok(Header { params, result, body })
}

#[cfg(test)]
mod tests {
    use super::*;
    use super::super::{compile_with_frontend, lexer, Frontend};

    #[test]
    fn ran_records_real_headers_bindings_and_nested_braces() {
        let (tokens, _) = lexer::lex_with_spans(r#"
            unsafe extern "C" { fn strlen(s: *const u8) -> i64; }
            enum Tag { Ready }
            let mut counter = 0;
            fn bump(values: [i64], tag: Tag,) -> Tag {
                { let text = "}"; }
                return tag;
            }
            fn main() {}
        "#).unwrap();
        let layout = parse(&tokens).unwrap().unwrap();
        assert_eq!(layout.headers.len(), 2); // Not the FFI declaration.
        assert_eq!(layout.enums.len(), 1);
        assert_eq!(tokens[layout.enums[0]], Token::Ident("Tag".into()));
        let (start, bump) = layout.headers.iter().next().unwrap();
        assert_eq!(tokens[start + 1], Token::Ident("bump".into()));
        let array = &bump.params[0].ty;
        assert_eq!(&tokens[array.start..array.end], &[Token::LBracket, Token::Ident("i64".into()), Token::RBracket]);
        let tag = &bump.params[1].ty;
        assert_eq!(&tokens[tag.start..tag.end], &[Token::Ident("Tag".into())]);
        let result = bump.result.as_ref().unwrap();
        assert_eq!(&tokens[result.start..result.end], &[Token::Ident("Tag".into())]);
        let inner = bump.body + 1;
        let close = layout.block_end(inner).unwrap();
        assert_eq!(tokens[close - 2], Token::String("}".into()));
        assert_eq!(tokens[close + 1], Token::Ident("return".into()));
        assert!(layout.block_end(bump.body).unwrap() > close);
        assert_eq!(layout.binding_name(inner + 1), Some(inner + 2));
        let global = tokens.iter().position(|token| *token == Token::Ident("let".into())).unwrap();
        assert_eq!(layout.binding_name(global), Some(global + 2));
    }

    #[test]
    fn ran_records_struct_fields_and_enum_payloads() {
        let (tokens, _) = lexer::lex_with_spans("struct S { xs: [i64], n: i64, } enum E { Unit, Data(S, [i64],), Empty() }").unwrap();
        let layout = parse(&tokens).unwrap().unwrap();
        let find = |name: &str| tokens.iter().position(|t| *t == Token::Ident(name.into())).unwrap();
        let field = layout.field_type(find("xs")).unwrap();
        assert_eq!(&tokens[field.start..field.end], &[Token::LBracket, Token::Ident("i64".into()), Token::RBracket]);
        let data = find("Data");
        let first = layout.payload_type(data + 2).unwrap();
        let second = layout.payload_type(first.end + 1).unwrap();
        assert_eq!(&tokens[first.start..first.end], &[Token::Ident("S".into())]);
        assert_eq!(&tokens[second.start..second.end], &[Token::LBracket, Token::Ident("i64".into()), Token::RBracket]);
        assert_eq!(layout.variant_end(data), Some(second.end + 2));
        assert_eq!(layout.variant_end(find("Unit")), Some(find("Unit") + 1));
        assert_eq!(layout.variant_end(find("Empty")), Some(find("Empty") + 3));
    }

    #[test]
    fn ran_declines_incomplete_structure_for_bootstrap_diagnostics() {
        for source in ["fn main() {", "fn main(p: [bool]) {}", "fn main() -> {}", "fn main() {} }",
            "struct Bad { x i64 }", "enum Bad { X(i64 bool) }"] {
            let (tokens, _) = lexer::lex_with_spans(source).unwrap();
            assert!(parse(&tokens).unwrap().is_none(), "{source}");
        }
    }

    #[test]
    fn declarations_and_blocks_keep_ir_and_diagnostic_parity() {
        for source in [
            SOURCE,
            include_str!("../examples/ffi_strlen.rn"),
            include_str!("../examples/backend_language_features.rn"),
            include_str!("../examples/control_flow.rn"),
            include_str!("../examples/manual_memory.rn"),
            include_str!("../examples/concurrency.rn"),
            "fn main() { print(later([40, 2])); } fn later(a: [i64],) -> i64 { return a[0] + a[1]; }",
            "fn main() { let mut x = 0; { defer { print(x); } if (true) { x = 7; } } }",
            "fn main() { print(1);", "fn main() {} }", "fn broken(x: Missing) {} fn main() {}",
            "fn bad(a: [bool]) {} fn main() {}", "fn bad(a: i64, a: i64) {} fn main() {}",
            "fn bad() -> [i64] { return [1]; } fn main() {}", "fn main() -> i64 {}",
            "enum Kind { Val(i64) } fn bad(x: Kind) {} fn main() {}",
            "struct Bad { x: i64, x: i64 } fn main() {}",
            "struct Bad { x: Unknown } fn main() {}",
            "enum Bad { X(i64,), X } fn main() {}",
            "struct S { x: i64 } enum Bad { X(S) } fn main() {}",
            "enum E { Unit, Tag(i64, [i64],), Empty() } fn main() {}",
            "fn main() { let mut = 0; }", "fn main() { if (true) { let x = 2 } }",
        ] {
            assert_eq!(compile_with_frontend(source, Frontend::RanParser), compile(source), "{source}");
        }
    }
}
