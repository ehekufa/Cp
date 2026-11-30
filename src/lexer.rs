#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Span {
    pub(super) line: usize,
    pub(super) col: usize,
}

#[derive(Clone, Debug, PartialEq)]
pub(super) enum Token {
    Ident(String), Number(i64), Float(f64), String(String),
    LParen, RParen, LBrace, RBrace, LBracket, RBracket, Semicolon, Comma, Colon, ColonColon, Dot, Equal, EqualEqual, FatArrow, Bang, BangEqual, Less, LessEqual, Greater, GreaterEqual, AndAnd, OrOr, Pipe, Plus, Minus, Star, Slash, Eof,
}

#[allow(dead_code)]
pub(super) fn lex(src: &str) -> Result<Vec<Token>, String> {
    lex_with_spans(src).map(|(tokens, _)| tokens)
}

pub(super) fn lex_with_spans(src: &str) -> Result<(Vec<Token>, Vec<Span>), String> {
    let chars: Vec<char> = src.chars().collect();
    let mut i = 0usize;
    let mut line = 1usize;
    let mut col = 1usize;
    let mut out = Vec::new();
    let mut spans = Vec::new();

    let advance = |idx: &mut usize, ln: &mut usize, cl: &mut usize| {
        if chars[*idx] == '\n' {
            *ln += 1;
            *cl = 1;
        } else {
            *cl += 1;
        }
        *idx += 1;
    };

    while i < chars.len() {
        let c = chars[i];
        if c.is_whitespace() {
            advance(&mut i, &mut line, &mut col);
            continue;
        }
        if c == '/' && chars.get(i + 1) == Some(&'/') {
            while i < chars.len() && chars[i] != '\n' {
                advance(&mut i, &mut line, &mut col);
            }
            continue;
        }
        let span = Span { line, col };
        if c.is_ascii_alphabetic() || c.is_alphabetic() || c == '_' {
            let start = i;
            advance(&mut i, &mut line, &mut col);
            while i < chars.len() && (chars[i].is_alphanumeric() || chars[i] == '_') {
                advance(&mut i, &mut line, &mut col);
            }
            out.push(Token::Ident(chars[start..i].iter().collect()));
            spans.push(span);
            continue;
        }
        if c.is_ascii_digit() {
            let start = i;
            if c == '0' && matches!(chars.get(i + 1), Some(&'x') | Some(&'X')) {
                advance(&mut i, &mut line, &mut col);
                advance(&mut i, &mut line, &mut col);
                while i < chars.len() && chars[i].is_ascii_hexdigit() {
                    advance(&mut i, &mut line, &mut col);
                }
                out.push(number_literal(NumberKind::Hex, &chars[start..i], span)?);
                spans.push(span);
            } else {
                advance(&mut i, &mut line, &mut col);
                while i < chars.len() && chars[i].is_ascii_digit() {
                    advance(&mut i, &mut line, &mut col);
                }
                let mut is_float = false;
                if chars.get(i) == Some(&'.') && chars.get(i + 1).is_some_and(|digit| digit.is_ascii_digit()) {
                    is_float = true;
                    advance(&mut i, &mut line, &mut col);
                    while i < chars.len() && chars[i].is_ascii_digit() {
                        advance(&mut i, &mut line, &mut col);
                    }
                }
                if matches!(chars.get(i), Some('e' | 'E')) {
                    is_float = true;
                    advance(&mut i, &mut line, &mut col);
                    if matches!(chars.get(i), Some('+' | '-')) {
                        advance(&mut i, &mut line, &mut col);
                    }
                    while i < chars.len() && chars[i].is_ascii_digit() {
                        advance(&mut i, &mut line, &mut col);
                    }
                }
                out.push(number_literal(if is_float { NumberKind::Float } else { NumberKind::Decimal }, &chars[start..i], span)?);
                spans.push(span);
            }
            continue;
        }
        if c == '"' {
            let start = i;
            advance(&mut i, &mut line, &mut col);
            while i < chars.len() {
                let ch = chars[i];
                advance(&mut i, &mut line, &mut col);
                if ch == '"' { break; }
                if ch == '\\' && i < chars.len() { advance(&mut i, &mut line, &mut col); }
            }
            out.push(string_literal(&chars[start..i], span)?);
            spans.push(span);
            continue;
        }
        let (token, width) = punctuation(c, chars.get(i + 1).copied())
            .ok_or_else(|| unexpected(c, span))?;
        for _ in 0..width { advance(&mut i, &mut line, &mut col); }
        out.push(token);
        spans.push(span);
    }
    out.push(Token::Eof);
    spans.push(Span { line, col });
    Ok((out, spans))
}

pub(super) fn unexpected(c: char, span: Span) -> String {
    format!("строка {}, столбец {}: неожиданный символ: {c}", span.line, span.col)
}

#[derive(Clone, Copy)]
pub(super) enum NumberKind { Decimal, Hex, Float }

pub(super) fn number_literal(kind: NumberKind, chars: &[char], span: Span) -> Result<Token, String> {
    let at = |message: &str| format!("строка {}, столбец {}: {message}", span.line, span.col);
    match kind {
        NumberKind::Hex => {
            let value: String = chars[2..].iter().collect();
            if value.is_empty() { return Err(at("после 0x ожидались шестнадцатеричные цифры")); }
            i64::from_str_radix(&value, 16).map(Token::Number)
                .map_err(|_| at(&format!("шестнадцатеричное число вне диапазона i64: 0x{value}")))
        }
        NumberKind::Float => {
            if matches!(chars.last(), Some('e' | 'E' | '+' | '-')) {
                return Err(at("в экспоненте ожидалась цифра"));
            }
            let value: String = chars.iter().collect();
            let number = value.parse::<f64>()
                .map_err(|_| at(&format!("неверное число с плавающей точкой: {value}")))?;
            if !number.is_finite() { return Err(at(&format!("число f64 вне конечного диапазона: {value}"))); }
            Ok(Token::Float(number))
        }
        NumberKind::Decimal => {
            let value: String = chars.iter().collect();
            value.parse::<i64>().map(Token::Number)
                .map_err(|_| at(&format!("число вне диапазона: {value}")))
        }
    }
}

pub(super) fn string_literal(chars: &[char], span: Span) -> Result<Token, String> {
    let mut rest = chars[1..].iter().copied();
    let mut value = String::new();
    let mut line = span.line;
    let mut col = span.col + 1;
    while let Some(ch) = rest.next() {
        match ch {
            '"' => return Ok(Token::String(value)),
            '\\' => {
                let Some(escaped) = rest.next() else { break; };
                value.push(match escaped {
                    'n' => '\n', 't' => '\t', 'r' => '\r', '"' => '"', '\\' => '\\',
                    other => return Err(format!("строка {line}, столбец {col}: неизвестная escape-последовательность \\{other}")),
                });
                col += 2;
            }
            '\n' => { value.push(ch); line += 1; col = 1; }
            _ => { value.push(ch); col += 1; }
        }
    }
    Err(format!("строка {}, столбец {}: незакрытая строка", span.line, span.col))
}

pub(super) fn punctuation(c: char, next: Option<char>) -> Option<(Token, usize)> {
    let two = match (c, next) {
        (':', Some(':')) => Some(Token::ColonColon),
        ('=', Some('=')) => Some(Token::EqualEqual),
        ('=', Some('>')) => Some(Token::FatArrow),
        ('!', Some('=')) => Some(Token::BangEqual),
        ('<', Some('=')) => Some(Token::LessEqual),
        ('>', Some('=')) => Some(Token::GreaterEqual),
        ('&', Some('&')) => Some(Token::AndAnd),
        ('|', Some('|')) => Some(Token::OrOr),
        _ => None,
    };
    if let Some(token) = two { return Some((token, 2)); }
    let one = match c {
        '(' => Token::LParen, ')' => Token::RParen, '{' => Token::LBrace, '}' => Token::RBrace,
        '[' => Token::LBracket, ']' => Token::RBracket,
        ';' => Token::Semicolon, ',' => Token::Comma, ':' => Token::Colon, '.' => Token::Dot,
        '=' => Token::Equal, '!' => Token::Bang, '<' => Token::Less, '>' => Token::Greater,
        '|' => Token::Pipe, '+' => Token::Plus, '-' => Token::Minus, '*' => Token::Star, '/' => Token::Slash,
        _ => return None,
    };
    Some((one, 1))
}

#[cfg(test)]
mod tests {
    use super::{lex, lex_with_spans, Span, Token};

    #[test]
    fn lexes_decimal_and_hexadecimal_integers() {
        assert_eq!(lex("0 42 0x2a 0X7fff").unwrap(), vec![
            Token::Number(0), Token::Number(42), Token::Number(42), Token::Number(32767), Token::Eof,
        ]);
    }

    #[test]
    fn lexes_f64_decimal_and_exponent_literals() {
        assert_eq!(lex("0.125 1e2 2.5E-1").unwrap(), vec![
            Token::Float(0.125), Token::Float(100.0), Token::Float(0.25), Token::Eof,
        ]);
        assert!(lex("1e+").unwrap_err().contains("в экспоненте"));
    }

    #[test]
    fn rejects_malformed_or_out_of_range_hexadecimal_integers() {
        assert!(lex("0x").unwrap_err().contains("ожидались шестнадцатеричные цифры"));
        assert!(lex("0x10000000000000000").unwrap_err().contains("вне диапазона i64"));
    }

    #[test]
    fn lexes_enum_and_match_tokens() {
        assert_eq!(lex("Dir::North | Dir::South => 1").unwrap(), vec![
            Token::Ident("Dir".into()), Token::ColonColon, Token::Ident("North".into()),
            Token::Pipe,
            Token::Ident("Dir".into()), Token::ColonColon, Token::Ident("South".into()),
            Token::FatArrow, Token::Number(1), Token::Eof,
        ]);
    }

    #[test]
    fn tracks_source_line_and_column_spans() {
        let (_, spans) = lex_with_spans("fn main() {\n    let x = 1;\n}").unwrap();
        assert_eq!(spans[0], Span { line: 1, col: 1 }); // fn
        assert_eq!(spans[1], Span { line: 1, col: 4 }); // main
        assert_eq!(spans[5], Span { line: 2, col: 5 }); // let
        assert_eq!(spans[6], Span { line: 2, col: 9 }); // x
        let err = lex("fn main() {\n    let x = @;\n}").unwrap_err();
        assert!(err.contains("строка 2, столбец 13"), "{err}");
    }
}
