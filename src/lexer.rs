#[derive(Clone, Debug, PartialEq)]
pub(super) enum Token {
    Ident(String), Number(i64), Float(f64), String(String),
    LParen, RParen, LBrace, RBrace, LBracket, RBracket, Semicolon, Comma, Colon, ColonColon, Dot, Equal, EqualEqual, FatArrow, Bang, BangEqual, Less, LessEqual, Greater, GreaterEqual, AndAnd, OrOr, Pipe, Plus, Minus, Star, Slash, Eof,
}

pub(super) fn lex(src: &str) -> Result<Vec<Token>, String> {
    let chars: Vec<char> = src.chars().collect();
    let mut i = 0;
    let mut out = Vec::new();
    while i < chars.len() {
        let c = chars[i];
        if c.is_whitespace() { i += 1; continue; }
        if c == '/' && chars.get(i + 1) == Some(&'/') {
            while i < chars.len() && chars[i] != '\n' { i += 1; }
            continue;
        }
        if c.is_ascii_alphabetic() || c.is_alphabetic() || c == '_' {
            let start = i; i += 1;
            while i < chars.len() && (chars[i].is_alphanumeric() || chars[i] == '_') { i += 1; }
            out.push(Token::Ident(chars[start..i].iter().collect())); continue;
        }
        if c.is_ascii_digit() {
            let start = i;
            if c == '0' && matches!(chars.get(i + 1), Some(&'x') | Some(&'X')) {
                i += 2;
                let digits = i;
                while i < chars.len() && chars[i].is_ascii_hexdigit() { i += 1; }
                if i == digits { return Err("после 0x ожидались шестнадцатеричные цифры".into()); }
                let value: String = chars[digits..i].iter().collect();
                let number = i64::from_str_radix(&value, 16).map_err(|_| format!("шестнадцатеричное число вне диапазона i64: 0x{value}"))?;
                out.push(Token::Number(number));
            } else {
                i += 1;
                while i < chars.len() && chars[i].is_ascii_digit() { i += 1; }
                let mut is_float = false;
                if chars.get(i) == Some(&'.') && chars.get(i + 1).is_some_and(|digit| digit.is_ascii_digit()) {
                    is_float = true;
                    i += 1;
                    while i < chars.len() && chars[i].is_ascii_digit() { i += 1; }
                }
                if matches!(chars.get(i), Some('e' | 'E')) {
                    is_float = true;
                    i += 1;
                    if matches!(chars.get(i), Some('+' | '-')) { i += 1; }
                    let exponent_start = i;
                    while i < chars.len() && chars[i].is_ascii_digit() { i += 1; }
                    if i == exponent_start { return Err("в экспоненте ожидалась цифра".into()); }
                }
                let value: String = chars[start..i].iter().collect();
                if is_float {
                    let number = value.parse::<f64>().map_err(|_| format!("неверное число с плавающей точкой: {value}"))?;
                    if !number.is_finite() { return Err(format!("число f64 вне конечного диапазона: {value}")); }
                    out.push(Token::Float(number));
                } else {
                    out.push(Token::Number(value.parse().map_err(|_| format!("число вне диапазона: {value}"))?));
                }
            }
            continue;
        }
        if c == '"' {
            i += 1; let mut value = String::new(); let mut closed = false;
            while i < chars.len() {
                match chars[i] {
                    '"' => { i += 1; closed = true; break; }
                    '\\' => {
                        i += 1;
                        if i >= chars.len() { break; }
                        value.push(match chars[i] {
                            'n' => '\n', 't' => '\t', 'r' => '\r', '"' => '"', '\\' => '\\',
                            other => return Err(format!("неизвестная escape-последовательность \\{other}")),
                        });
                        i += 1;
                    }
                    ch => { value.push(ch); i += 1; }
                }
            }
            if !closed { return Err("незакрытая строка".into()); }
            out.push(Token::String(value)); continue;
        }
        let token = match c {
            '(' => Token::LParen, ')' => Token::RParen, '{' => Token::LBrace, '}' => Token::RBrace,
            '[' => Token::LBracket, ']' => Token::RBracket,
            ';' => Token::Semicolon, ',' => Token::Comma,
            ':' if chars.get(i + 1) == Some(&':') => { i += 1; Token::ColonColon },
            ':' => Token::Colon, '.' => Token::Dot,
            '=' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::EqualEqual },
            '=' if chars.get(i + 1) == Some(&'>') => { i += 1; Token::FatArrow },
            '=' => Token::Equal,
            '!' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::BangEqual },
            '!' => Token::Bang,
            '<' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::LessEqual },
            '<' => Token::Less,
            '>' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::GreaterEqual },
            '>' => Token::Greater,
            '&' if chars.get(i + 1) == Some(&'&') => { i += 1; Token::AndAnd },
            '|' if chars.get(i + 1) == Some(&'|') => { i += 1; Token::OrOr },
            '|' => Token::Pipe,
            '+' => Token::Plus, '-' => Token::Minus, '*' => Token::Star, '/' => Token::Slash,
            _ => return Err(format!("неожиданный символ: {c}")),
        };
        out.push(token); i += 1;
    }
    out.push(Token::Eof);
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::{lex, Token};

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
}

