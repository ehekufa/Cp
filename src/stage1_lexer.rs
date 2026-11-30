//! Adapter between the Ran scanner and the bootstrap compiler's token types.
use super::{compile, lexer, runtime};
use lexer::{NumberKind, Span, Token};
use std::sync::OnceLock;

const SOURCE: &str = include_str!("../compiler/lexer.rn");
const MAX_SCALARS: usize = 262_144;
const RECORD_WIDTH: usize = 5;

pub(super) fn lex_with_spans(src: &str) -> Result<(Vec<Token>, Vec<Span>), String> {
    let chars: Vec<_> = src.chars().take(MAX_SCALARS + 1).collect();
    if chars.len() > MAX_SCALARS {
        return Err(format!("--ran-lexer: исходник после обработки импортов превышает {MAX_SCALARS} символов Unicode"));
    }
    static IR: OnceLock<Result<String, String>> = OnceLock::new();
    // Always use stage 0 for the embedded scanner itself; stage 1 can also check
    // its own source later as ordinary input, without recursively bootstrapping.
    let ir = IR.get_or_init(|| compile(SOURCE)).as_ref()
        .map_err(|error| format!("не удалось собрать лексер на Ran: {error}"))?;
    let input = chars.iter().copied().map(|c| {
        if c.is_ascii() { i64::from(u32::from(c)) }
        else if c.is_whitespace() { -2 }
        else if c.is_alphabetic() { -3 }
        else if c.is_alphanumeric() { -4 }
        else { -5 }
    }).chain([-1, -1]).collect();
    let records = runtime::run_bootstrap_ir(ir, input, RECORD_WIDTH * (chars.len() + 1), &[])
        .map_err(|error| format!("лексер на Ran: {error}"))?;

    let bad_record = || "лексер на Ran: неверная запись токена".to_owned();
    let mut tokens = Vec::new();
    let mut spans = Vec::new();
    let mut previous_end = 0;
    for record in records.chunks_exact(RECORD_WIDTH) {
        let index = |i: usize| usize::try_from(record[i]).map_err(|_| bad_record());
        let start = index(1)?;
        let end = index(2)?;
        let span = Span { line: index(3)?, col: index(4)? };
        let lexeme = chars.get(start..end).ok_or_else(bad_record)?;
        if start < previous_end || span.line == 0 || span.col == 0 { return Err(bad_record()); }
        let token = match record[0] {
            0 if start == chars.len() && lexeme.is_empty() => Token::Eof,
            1 if !lexeme.is_empty() => Token::Ident(lexeme.iter().collect()),
            2 if !lexeme.is_empty() => lexer::number_literal(NumberKind::Decimal, lexeme, span)?,
            3 if lexeme.len() >= 2 => lexer::number_literal(NumberKind::Hex, lexeme, span)?,
            4 if !lexeme.is_empty() => lexer::number_literal(NumberKind::Float, lexeme, span)?,
            5 if lexeme.first() == Some(&'"') => lexer::string_literal(lexeme, span)?,
            6 if !lexeme.is_empty() => lexer::punctuation(lexeme[0], lexeme.get(1).copied())
                .filter(|(_, width)| *width == lexeme.len())
                .map(|(token, _)| token).ok_or_else(bad_record)?,
            7 if lexeme.len() == 1 => return Err(lexer::unexpected(lexeme[0], span)),
            _ => return Err(bad_record()),
        };
        let eof = token == Token::Eof;
        tokens.push(token);
        spans.push(span);
        if eof { return Ok((tokens, spans)); }
        previous_end = end;
    }
    Err(bad_record())
}

#[cfg(test)]
mod tests {
    use super::*;
    use super::super::{compile_with_frontend, Frontend};

    fn assert_parity(source: &str) {
        assert_eq!(lex_with_spans(source), lexer::lex_with_spans(source), "{source:?}");
    }

    #[test]
    fn matches_bootstrap_tokens_spans_and_diagnostics() {
        for source in [
            "", "// EOF", "\n\t// коммент\r\n_имя²\u{a0}α7",
            "( ) { } [ ] ; , : :: . = == => ! != < <= > >= && || | + - * /",
            "0 42 0x2a 0X7f 001 1.5 2e+3 2.3E-1 31. .5 0x1.2 1e2e3",
            r#""\n\t\r\"\\" "Привет🦀" """#,
            "\"first\r\nsecond\" tail", "\"first\n\\z", "\"first\\", "\"unterminated",
            "0x", "0xG", "0x8000000000000000", "9223372036854775808", "1e400",
            "1e", "1e-", "1.0E+ x", "1e- @", "\nимя &", "🦀", "\0",
            SOURCE,
        ] {
            assert_parity(source);
        }
    }

    #[test]
    fn matches_on_mixed_short_inputs() {
        let alphabet = ['x', '7', '0', 'E', '.', '+', '/', '\\', '"', '\n', ' ', '<', '>', 'α', '²', '🦀'];
        let mut seed = 7u32;
        for len in (0..24).cycle().take(192) {
            let source: String = (0..len).map(|_| {
                seed = seed.wrapping_mul(1664525).wrapping_add(1013904223);
                alphabet[(seed >> 24) as usize % alphabet.len()]
            }).collect();
            assert_parity(&source);
        }
    }

    #[test]
    fn feeds_the_real_parser_including_its_own_source() {
        for source in [
            SOURCE,
            include_str!("../examples/backend_conformance.rn"),
            include_str!("../examples/backend_language_features.rn"),
            include_str!("../examples/ffi_strlen.rn"),
        ] {
            assert_eq!(compile_with_frontend(source, Frontend::RanLexer).unwrap(), compile(source).unwrap());
        }
        let invalid = "fn main() {\n    print(неизвестно);\n}";
        assert_eq!(compile_with_frontend(invalid, Frontend::RanLexer), compile(invalid));
    }

    #[test]
    fn enforces_the_stage1_limit_without_falling_back() {
        assert!(lex_with_spans(&"ж".repeat(MAX_SCALARS + 1)).unwrap_err().contains("--ran-lexer"));
    }
}
