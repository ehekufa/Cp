#[derive(Clone, Debug, PartialEq)]
pub(super) enum Token {
    Ident(String), Number(i64), String(String),
    LParen, RParen, LBrace, RBrace, Semicolon, Comma, Colon, Equal, EqualEqual, Bang, BangEqual, Less, LessEqual, Greater, GreaterEqual, AndAnd, OrOr, Plus, Minus, Star, Slash, Eof,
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
            let start = i; i += 1;
            while i < chars.len() && chars[i].is_ascii_digit() { i += 1; }
            let value: String = chars[start..i].iter().collect();
            out.push(Token::Number(value.parse().map_err(|_| format!("число вне диапазона: {value}"))?)); continue;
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
            ';' => Token::Semicolon, ',' => Token::Comma, ':' => Token::Colon,
            '=' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::EqualEqual },
            '=' => Token::Equal,
            '!' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::BangEqual },
            '!' => Token::Bang,
            '<' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::LessEqual },
            '<' => Token::Less,
            '>' if chars.get(i + 1) == Some(&'=') => { i += 1; Token::GreaterEqual },
            '>' => Token::Greater,
            '&' if chars.get(i + 1) == Some(&'&') => { i += 1; Token::AndAnd },
            '|' if chars.get(i + 1) == Some(&'|') => { i += 1; Token::OrOr },
            '+' => Token::Plus, '-' => Token::Minus, '*' => Token::Star, '/' => Token::Slash,
            _ => return Err(format!("неожиданный символ: {c}")),
        };
        out.push(token); i += 1;
    }
    out.push(Token::Eof);
    Ok(out)
}

