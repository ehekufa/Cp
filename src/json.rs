//! Small, dependency-free JSON helpers used by the Ran interpreter standard library.

#[derive(Debug, Clone, PartialEq)]
enum Kind {
    String(String),
    Number(String),
    Bool(bool),
    Null,
    Container,
}

#[derive(Debug)]
struct Value {
    start: usize,
    end: usize,
    kind: Kind,
}

struct Parser<'a> {
    source: &'a str,
    bytes: &'a [u8],
    cursor: usize,
    depth: usize,
}

impl<'a> Parser<'a> {
    fn new(source: &'a str) -> Self {
        Self { source, bytes: source.as_bytes(), cursor: 0, depth: 0 }
    }

    fn error(&self, message: &str) -> String {
        format!("JSON: {message} у байта {}", self.cursor)
    }

    fn whitespace(&mut self) {
        while self.cursor < self.bytes.len() && matches!(self.bytes[self.cursor], b' ' | b'\n' | b'\r' | b'\t') {
            self.cursor += 1;
        }
    }

    fn expect(&mut self, byte: u8, what: &str) -> Result<(), String> {
        self.whitespace();
        if self.bytes.get(self.cursor) == Some(&byte) {
            self.cursor += 1;
            Ok(())
        } else {
            Err(self.error(&format!("ожидался {what}")))
        }
    }

    fn string(&mut self) -> Result<String, String> {
        self.expect(b'"', "строковый литерал")?;
        let mut result = String::new();
        loop {
            let Some(&byte) = self.bytes.get(self.cursor) else { return Err(self.error("незакрытая строка")); };
            self.cursor += 1;
            match byte {
                b'"' => return Ok(result),
                0x00..=0x1f => return Err(self.error("неэкранированный управляющий символ в строке")),
                b'\\' => {
                    let Some(&escape) = self.bytes.get(self.cursor) else { return Err(self.error("незаконченная escape-последовательность")); };
                    self.cursor += 1;
                    match escape {
                        b'"' => result.push('"'), b'\\' => result.push('\\'), b'/' => result.push('/'),
                        b'b' => result.push('\u{0008}'), b'f' => result.push('\u{000c}'), b'n' => result.push('\n'),
                        b'r' => result.push('\r'), b't' => result.push('\t'),
                        b'u' => {
                            let first = self.hex_quad()?;
                            let scalar = if (0xd800..=0xdbff).contains(&first) {
                                if self.bytes.get(self.cursor..self.cursor + 2) != Some(b"\\u") {
                                    return Err(self.error("старший UTF-16 surrogate без пары"));
                                }
                                self.cursor += 2;
                                let second = self.hex_quad()?;
                                if !(0xdc00..=0xdfff).contains(&second) { return Err(self.error("неверная пара UTF-16 surrogate")); }
                                0x10000 + (((first as u32 - 0xd800) << 10) | (second as u32 - 0xdc00))
                            } else if (0xdc00..=0xdfff).contains(&first) {
                                return Err(self.error("одиночный младший UTF-16 surrogate"));
                            } else { first as u32 };
                            result.push(char::from_u32(scalar).ok_or_else(|| self.error("неверный Unicode scalar"))?);
                        }
                        _ => return Err(self.error("неизвестная escape-последовательность")),
                    }
                }
                byte if byte < 0x80 => result.push(byte as char),
                _ => {
                    self.cursor -= 1;
                    let rest = &self.source[self.cursor..];
                    let ch = rest.chars().next().ok_or_else(|| self.error("некорректный UTF-8"))?;
                    result.push(ch);
                    self.cursor += ch.len_utf8();
                }
            }
        }
    }

    fn hex_quad(&mut self) -> Result<u16, String> {
        let end = self.cursor.checked_add(4).ok_or_else(|| self.error("слишком длинная строка"))?;
        let digits = self.bytes.get(self.cursor..end).ok_or_else(|| self.error("неполный Unicode escape"))?;
        let mut value = 0u16;
        for &digit in digits {
            value = value.checked_mul(16).unwrap() + match digit {
                b'0'..=b'9' => (digit - b'0') as u16,
                b'a'..=b'f' => (digit - b'a' + 10) as u16,
                b'A'..=b'F' => (digit - b'A' + 10) as u16,
                _ => return Err(self.error("неверный Unicode escape")),
            };
        }
        self.cursor = end;
        Ok(value)
    }

    fn value(&mut self) -> Result<Value, String> {
        self.whitespace();
        if self.depth >= 128 { return Err(self.error("вложенность превышает 128 уровней")); }
        let start = self.cursor;
        self.depth += 1;
        let result = match self.bytes.get(self.cursor).copied() {
            Some(b'"') => Kind::String(self.string()?),
            Some(b'{') => {
                self.cursor += 1;
                self.whitespace();
                if self.bytes.get(self.cursor) != Some(&b'}') {
                    loop {
                        self.whitespace();
                        self.string()?;
                        self.expect(b':', "':'")?;
                        self.value()?;
                        self.whitespace();
                        match self.bytes.get(self.cursor).copied() {
                            Some(b',') => self.cursor += 1,
                            Some(b'}') => break,
                            _ => return Err(self.error("ожидалась ',' или '}'")),
                        }
                    }
                }
                self.expect(b'}', "'}'")?;
                Kind::Container
            }
            Some(b'[') => {
                self.cursor += 1;
                self.whitespace();
                if self.bytes.get(self.cursor) != Some(&b']') {
                    loop {
                        self.value()?;
                        self.whitespace();
                        match self.bytes.get(self.cursor).copied() {
                            Some(b',') => self.cursor += 1,
                            Some(b']') => break,
                            _ => return Err(self.error("ожидалась ',' или ']'")),
                        }
                    }
                }
                self.expect(b']', "']'")?;
                Kind::Container
            }
            Some(b't') if self.literal(b"true") => Kind::Bool(true),
            Some(b'f') if self.literal(b"false") => Kind::Bool(false),
            Some(b'n') if self.literal(b"null") => Kind::Null,
            Some(b'-' | b'0'..=b'9') => Kind::Number(self.number()?.to_owned()),
            _ => return Err(self.error("ожидалось значение")),
        };
        self.depth -= 1;
        Ok(Value { start, end: self.cursor, kind: result })
    }

    fn literal(&mut self, expected: &[u8]) -> bool {
        if self.bytes.get(self.cursor..self.cursor + expected.len()) == Some(expected) {
            self.cursor += expected.len(); true
        } else { false }
    }

    fn number(&mut self) -> Result<&'a str, String> {
        let start = self.cursor;
        if self.bytes.get(self.cursor).copied() == Some(b'-') { self.cursor += 1; }
        match self.bytes.get(self.cursor).copied() {
            Some(b'0') => self.cursor += 1,
            Some(b'1'..=b'9') => {
                self.cursor += 1;
                while self.bytes.get(self.cursor).is_some_and(|byte| byte.is_ascii_digit()) { self.cursor += 1; }
            }
            _ => return Err(self.error("неверное JSON-число")),
        }
        if self.bytes.get(self.cursor).copied() == Some(b'.') {
            self.cursor += 1;
            let fraction_start = self.cursor;
            while self.bytes.get(self.cursor).is_some_and(|byte| byte.is_ascii_digit()) { self.cursor += 1; }
            if self.cursor == fraction_start { return Err(self.error("после десятичной точки ожидалась цифра")); }
        }
        if matches!(self.bytes.get(self.cursor).copied(), Some(b'e' | b'E')) {
            self.cursor += 1;
            if matches!(self.bytes.get(self.cursor).copied(), Some(b'+' | b'-')) { self.cursor += 1; }
            let exponent_start = self.cursor;
            while self.bytes.get(self.cursor).is_some_and(|byte| byte.is_ascii_digit()) { self.cursor += 1; }
            if self.cursor == exponent_start { return Err(self.error("в экспоненте ожидалась цифра")); }
        }
        Ok(&self.source[start..self.cursor])
    }
}

fn root_object(document: &str, key: &str) -> Result<Option<Value>, String> {
    let mut parser = Parser::new(document);
    parser.whitespace();
    if parser.bytes.get(parser.cursor) != Some(&b'{') { return Err(parser.error("корнем должен быть объект")); }
    parser.cursor += 1;
    let mut found = None;
    parser.whitespace();
    if parser.bytes.get(parser.cursor) != Some(&b'}') {
        loop {
            parser.whitespace();
            let property = parser.string()?;
            parser.expect(b':', "':'")?;
            let value = parser.value()?;
            if property == key { found = Some(value); }
            parser.whitespace();
            match parser.bytes.get(parser.cursor).copied() {
                Some(b',') => parser.cursor += 1,
                Some(b'}') => break,
                _ => return Err(parser.error("ожидалась ',' или '}'")),
            }
        }
    }
    parser.expect(b'}', "'}'")?;
    parser.whitespace();
    if parser.cursor != parser.bytes.len() { return Err(parser.error("лишние данные после JSON-объекта")); }
    Ok(found)
}

pub(super) fn get_raw(document: &str, key: &str) -> Result<Option<String>, String> {
    let value = root_object(document, key)?;
    Ok(value.map(|value| document[value.start..value.end].to_owned()))
}

pub(super) fn get_string(document: &str, key: &str) -> Result<Option<String>, String> {
    match root_object(document, key)? {
        Some(Value { kind: Kind::String(value), .. }) => Ok(Some(value)),
        Some(_) => Err(format!("JSON: поле `{key}` не является строкой")),
        None => Ok(None),
    }
}

pub(super) fn get_i64(document: &str, key: &str) -> Result<Option<i64>, String> {
    match root_object(document, key)? {
        Some(Value { kind: Kind::Number(value), .. }) if !value.chars().any(|ch| matches!(ch, '.' | 'e' | 'E')) => {
            value.parse::<i64>().map(Some).map_err(|_| format!("JSON: поле `{key}` вне диапазона i64"))
        }
        Some(Value { kind: Kind::Number(_), .. }) => Err(format!("JSON: поле `{key}` не является целым числом")),
        Some(_) => Err(format!("JSON: поле `{key}` не является числом")),
        None => Ok(None),
    }
}

pub(super) fn get_bool(document: &str, key: &str) -> Result<Option<bool>, String> {
    match root_object(document, key)? {
        Some(Value { kind: Kind::Bool(value), .. }) => Ok(Some(value)),
        Some(_) => Err(format!("JSON: поле `{key}` не является bool")),
        None => Ok(None),
    }
}

pub(super) fn has(document: &str, key: &str) -> Result<bool, String> {
    Ok(root_object(document, key)?.is_some())
}

pub(super) fn quote(value: &str) -> String {
    let mut result = String::with_capacity(value.len() + 2);
    result.push('"');
    for ch in value.chars() {
        match ch {
            '"' => result.push_str("\\\""),
            '\\' => result.push_str("\\\\"),
            '\u{0008}' => result.push_str("\\b"),
            '\u{000c}' => result.push_str("\\f"),
            '\n' => result.push_str("\\n"),
            '\r' => result.push_str("\\r"),
            '\t' => result.push_str("\\t"),
            ch if ch <= '\u{001f}' => result.push_str(&format!("\\u{:04x}", ch as u32)),
            ch => result.push(ch),
        }
    }
    result.push('"');
    result
}

#[cfg(test)]
mod tests {
    use super::{get_bool, get_i64, get_raw, get_string, has, quote};

    #[test]
    fn reads_escaped_values_and_nested_raw_json() {
        let document = r#"{"name":"Ada\nLovelace","stats":{"score":42},"active":true}"#;
        assert_eq!(get_string(document, "name").unwrap().as_deref(), Some("Ada\nLovelace"));
        assert_eq!(get_raw(document, "stats").unwrap().as_deref(), Some(r#"{"score":42}"#));
        assert_eq!(get_i64(r#"{"score":42}"#, "score").unwrap(), Some(42));
        assert_eq!(get_bool(document, "active").unwrap(), Some(true));
        assert!(has(document, "stats").unwrap());
        assert!(!has(document, "missing").unwrap());
    }

    #[test]
    fn rejects_malformed_json_and_round_trips_quoted_strings() {
        assert!(has(r#"{"broken":]}"#, "broken").is_err());
        let encoded = quote("quote: \" slash: \\ newline:\n");
        assert_eq!(get_string(&format!("{{\"value\":{encoded}}}"), "value").unwrap().as_deref(), Some("quote: \" slash: \\ newline:\n"));
    }
}
