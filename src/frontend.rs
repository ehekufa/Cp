use std::{collections::{HashMap, HashSet}, fs, path::{Path, PathBuf}};

#[path = "lexer.rs"]
mod lexer;
use lexer::{lex, Token};
#[path = "runtime.rs"]
mod runtime;
pub use runtime::{run_source, run_source_with_event};


#[derive(Clone, Copy, Debug, PartialEq)]
enum Ty { Int, Bool, Str }
#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) enum FfiParam { I64, CStr }
#[derive(Clone, Debug)]
pub(super) struct FfiFunction { pub(super) params: Vec<FfiParam>, pub(super) library: Option<String> }
#[derive(Clone, Debug)]
enum Expr { Int(i64), Bool(bool), Str(String), Var(String), Call(String, Vec<Expr>), Button(String, String), Unsafe(Box<Expr>), Unary(&'static str, Box<Expr>), Binary(Box<Expr>, String, Box<Expr>) }
struct Parser { tokens: Vec<Token>, pos: usize, vars: HashMap<String, Ty>, mutable_vars: std::collections::HashSet<String>, ffi_functions: HashMap<String, FfiFunction>, unsafe_depth: usize, ir: String, task_count: usize, in_task: bool, saw_return: bool, expression_depth: usize, game_count: usize, label_count: usize }

impl Parser {
    fn peek(&self) -> &Token { &self.tokens[self.pos] }
    fn take(&mut self) -> Token { let token = self.tokens[self.pos].clone(); self.pos += 1; token }
    fn eat(&mut self, expected: Token) -> bool {
        if *self.peek() == expected { self.pos += 1; true } else { false }
    }
    fn expect(&mut self, expected: Token, what: &str) -> Result<(), String> {
        if self.eat(expected) { Ok(()) } else { Err(format!("ожидалось {what}, получено {:?}", self.peek())) }
    }
    fn ident(&mut self, what: &str) -> Result<String, String> {
        match self.take() { Token::Ident(name) => Ok(name), token => Err(format!("ожидалось {what}, получено {token:?}")) }
    }
    fn parse_ffi_block(&mut self) -> Result<(), String> {
        if usize::BITS != 64 { return Err("текущий C+ FFI поддерживает только 64-битную C ABI".into()); }
        if self.ident("unsafe")? != "unsafe" { return Err("объявление внешних функций должно быть помечено unsafe".into()); }
        if self.ident("extern")? != "extern" { return Err("ожидалось extern \"C\"".into()); }
        match self.take() { Token::String(abi) if abi == "C" => {}, token => return Err(format!("пока поддерживается только ABI C, получено {token:?}")) }
        let library = if matches!(self.peek(), Token::Ident(word) if word == "from") {
            self.take();
            match self.take() {
                Token::String(path) if !path.is_empty() => Some(path),
                token => return Err(format!("после from ожидался путь к библиотеке, получено {token:?}")),
            }
        } else { None };
        self.expect(Token::LBrace, "{")?;
        while *self.peek() != Token::RBrace && *self.peek() != Token::Eof {
            if self.ident("fn")? != "fn" { return Err("в extern-блоке ожидается объявление fn".into()); }
            let name = self.ident("имя внешней функции")?;
            if self.ffi_functions.contains_key(&name) { return Err(format!("внешняя функция {name} объявлена повторно")); }
            self.expect(Token::LParen, "(")?;
            let mut params = Vec::new();
            while *self.peek() != Token::RParen {
                if params.len() >= 6 { return Err("FFI пока поддерживает не больше шести аргументов".into()); }
                let _parameter_name = self.ident("имя параметра")?;
                self.expect(Token::Colon, ":")?;
                let parameter = match self.take() {
                    Token::Ident(ty) if ty == "i64" => FfiParam::I64,
                    Token::Star => {
                        if self.ident("const")? != "const" || self.ident("u8")? != "u8" { return Err("для FFI пока поддерживается только указатель *const u8".into()); }
                        FfiParam::CStr
                    }
                    token => return Err(format!("неподдерживаемый тип аргумента FFI: {token:?}")),
                };
                params.push(parameter);
                if !self.eat(Token::Comma) { break; }
            }
            self.expect(Token::RParen, ")")?;
            self.expect(Token::Minus, "-")?;
            self.expect(Token::Greater, ">")?;
            if self.ident("тип возврата i64")? != "i64" { return Err("FFI пока поддерживает только возврат i64".into()); }
            self.expect(Token::Semicolon, ";")?;
            let encoded = if params.is_empty() { "-".to_owned() } else {
                params.iter().map(|param| match param { FfiParam::I64 => "i64", FfiParam::CStr => "cstr" }).collect::<Vec<_>>().join(",")
            };
            let library_ir = library.as_deref().map(|path| hex(path.as_bytes())).unwrap_or_else(|| "-".to_owned());
            self.ir.push_str(&format!("FFI_DECL\t{name}\t{encoded}\t{library_ir}\n"));
            self.ffi_functions.insert(name, FfiFunction { params, library: library.clone() });
        }
        self.expect(Token::RBrace, "}")?;
        Ok(())
    }
    fn parse(mut self) -> Result<String, String> {
        while matches!(self.peek(), Token::Ident(word) if word == "unsafe") {
            self.parse_ffi_block()?;
        }
        if self.ident("fn")? != "fn" { return Err("программа должна начинаться с fn main()".into()); }
        if self.ident("имя функции")? != "main" { return Err("пока поддерживается только fn main()".into()); }
        self.expect(Token::LParen, "(")?;
        self.expect(Token::RParen, ")")?;
        self.expect(Token::LBrace, "{")?;
        while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
        self.expect(Token::RBrace, "}")?;
        if *self.peek() != Token::Eof { return Err("лишний код после закрывающей скобки".into()); }
        if self.task_count > 0 && self.saw_return { return Err("return вместе со spawn пока не поддерживается".into()); }
        Ok(self.ir)
    }
    fn statement(&mut self) -> Result<(), String> {
        let keyword = self.ident("let, print, if, while, game, spawn или return")?;
        match keyword.as_str() {
            "label" => {
                if self.in_task { return Err("label нельзя вызывать внутри spawn".into()); }
                self.expect(Token::LParen, "(")?;
                let text = match self.take() { Token::String(value) => value, token => return Err(format!("label ожидает строку, получено {token:?}")) };
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                self.ir.push_str(&format!("UI_LABEL\t{}\n", hex(text.as_bytes())));
            }
            "snake" => {
                if self.in_task { return Err("snake нельзя вызывать внутри spawn".into()); }
                self.expect(Token::LParen, "(")?;
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                self.ir.push_str("UI_SNAKE\n");
            }
            "image" => {
                if self.in_task { return Err("image нельзя вызывать внутри spawn".into()); }
                self.expect(Token::LParen, "(")?;
                let path = match self.take() { Token::String(value) => value, token => return Err(format!("image ожидает путь к изображению, получено {token:?}")) };
                let mut bounds = Vec::with_capacity(4);
                for _ in 0..4 {
                    self.expect(Token::Comma, ",")?;
                    let bound = self.expr(0)?;
                    if self.ty(&bound)? != Ty::Int { return Err("координаты и размеры image должны быть целыми числами".into()); }
                    bounds.push(self.ir_expr(&bound));
                }
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if !valid_resource_path(&path, &["png", "jpg", "jpeg", "webp"]) { return Err(format!("image ожидает относительный .png/.jpg/.webp путь внутри проекта: {path}")); }
                self.ir.push_str(&format!("UI_IMAGE\t{}\t{}\t{}\t{}\t{}\n", hex(path.as_bytes()), bounds[0], bounds[1], bounds[2], bounds[3]));
            }
            "play_sound" | "play_music" => {
                if self.in_task { return Err(format!("{keyword} нельзя вызывать внутри spawn")); }
                self.expect(Token::LParen, "(")?;
                let path = match self.take() { Token::String(value) => value, token => return Err(format!("{keyword} ожидает путь к аудиофайлу, получено {token:?}")) };
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if !valid_resource_path(&path, &["wav", "ogg", "mp3", "m4a", "aac"]) { return Err(format!("{keyword} ожидает относительный .wav/.ogg/.mp3/.m4a/.aac путь внутри проекта: {path}")); }
                let opcode = if keyword == "play_sound" { "UI_SOUND" } else { "UI_MUSIC" };
                self.ir.push_str(&format!("{opcode}\t{}\n", hex(path.as_bytes())));
            }
            "stop_music" => {
                if self.in_task { return Err("stop_music нельзя вызывать внутри spawn".into()); }
                self.expect(Token::LParen, "(")?;
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                self.ir.push_str("UI_STOP_MUSIC\n");
            }
            "game" => {
                if self.in_task { return Err("game нельзя объявлять внутри spawn".into()); }
                self.expect(Token::LParen, "(")?;
                let title = match self.take() { Token::String(value) => value, token => return Err(format!("ожидалось название игры, получено {token:?}")) };
                self.expect(Token::Comma, ",")?;
                let path = match self.take() { Token::String(value) => value, token => return Err(format!("ожидался путь к .cp файлу, получено {token:?}")) };
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if title.trim().is_empty() { return Err("название игры не может быть пустым".into()); }
                if !valid_game_path(&path) { return Err(format!("путь игры должен быть относительным .cp файлом без ..: {path}")); }
                if self.game_count >= 32 { return Err("в main.cp допускается не больше 32 пунктов game".into()); }
                self.game_count += 1;
                self.ir.push_str(&format!("GAME\t{}\t{}\n", hex(title.as_bytes()), hex(path.as_bytes())));
            }
            "if" => {
                self.expect(Token::LParen, "(")?;
                let condition = self.expr(0)?;
                self.expect(Token::RParen, ")")?;
                if self.ty(&condition)? != Ty::Bool { return Err("условие if должно иметь тип bool".into()); }
                let otherwise = self.label_count;
                let end = otherwise + 1;
                self.label_count += 2;
                self.ir.push_str(&format!("JUMP_IF_FALSE\t{}\tL{otherwise}\nSCOPE_BEGIN\n", self.ir_expr(&condition)));
                self.expect(Token::LBrace, "{")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                self.expect(Token::RBrace, "}")?;
                self.vars = outer_vars.clone();
                self.mutable_vars = outer_mutable_vars.clone();
                self.ir.push_str(&format!("SCOPE_END\nJUMP\tL{end}\nLABEL\tL{otherwise}\n"));
                if matches!(self.peek(), Token::Ident(name) if name == "else") {
                    self.take();
                    self.expect(Token::LBrace, "{")?;
                    self.ir.push_str("SCOPE_BEGIN\n");
                    while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                    self.expect(Token::RBrace, "}")?;
                    self.ir.push_str("SCOPE_END\n");
                }
                self.vars = outer_vars;
                self.mutable_vars = outer_mutable_vars;
                self.ir.push_str(&format!("LABEL\tL{end}\n"));
            }
            "while" => {
                if self.in_task { return Err("while внутри spawn пока не поддерживается".into()); }
                self.expect(Token::LParen, "(")?;
                let condition = self.expr(0)?;
                self.expect(Token::RParen, ")")?;
                if self.ty(&condition)? != Ty::Bool { return Err("условие while должно иметь тип bool (например, i < 10)".into()); }
                let start = self.label_count;
                let end = start + 1;
                self.label_count += 2;
                self.ir.push_str(&format!("LABEL\tL{start}\nJUMP_IF_FALSE\t{}\tL{end}\nSCOPE_BEGIN\n", self.ir_expr(&condition)));
                self.expect(Token::LBrace, "{")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                self.expect(Token::RBrace, "}")?;
                self.vars = outer_vars;
                self.mutable_vars = outer_mutable_vars;
                self.ir.push_str(&format!("SCOPE_END\nJUMP\tL{start}\nLABEL\tL{end}\n"));
            }
            "spawn" => {
                if self.in_task { return Err("вложенный spawn пока не поддерживается".into()); }
                if self.task_count >= 64 { return Err("задач spawn не может быть больше 64".into()); }
                let id = self.task_count;
                self.task_count += 1;
                self.ir.push_str(&format!("TASK_BEGIN\t{id}\n"));
                self.expect(Token::LBrace, "{")?;
                self.in_task = true;
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                self.expect(Token::RBrace, "}")?;
                self.in_task = false;
                self.ir.push_str(&format!("TASK_END\t{id}\n"));
            }
            "let" => {
                if self.in_task { return Err("в spawn-блоке пока разрешены только print-выражения без захвата переменных".into()); }
                let is_mutable = matches!(self.peek(), Token::Ident(name) if name == "mut");
                if is_mutable { self.take(); }
                let name = self.ident("имя переменной")?;
                if self.vars.contains_key(&name) { return Err(format!("переменная {name} уже объявлена")); }
                self.expect(Token::Equal, "=")?;
                let expr = self.expr(0)?;
                self.expect(Token::Semicolon, ";")?;
                let ty = self.ty(&expr)?;
                let opcode = match ty { Ty::Int => "LET_I", Ty::Bool => "LET_B", Ty::Str => "LET_S" };
                self.vars.insert(name.clone(), ty);
                if is_mutable { self.mutable_vars.insert(name.clone()); }
                self.ir.push_str(&format!("{opcode}\t{name}\t{}\n", self.ir_expr(&expr)));
            }
            "print" => {
                self.expect(Token::LParen, "(")?;
                let expr = self.expr(0)?;
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if self.in_task && contains_variable(&expr) {
                    return Err("spawn-блоки пока не захватывают переменные из внешнего кода".into());
                }
                let opcode = match self.ty(&expr)? { Ty::Int => "PRINT_I", Ty::Bool => "PRINT_B", Ty::Str => "PRINT_S" };
                self.ir.push_str(&format!("{opcode}\t{}\n", self.ir_expr(&expr)));
            }
            "return" => {
                if self.in_task { return Err("return внутри spawn-блока пока не поддерживается".into()); }
                self.expect(Token::Semicolon, ";")?;
                self.saw_return = true;
                self.ir.push_str("RETURN\n");
            }
            _ if self.vars.contains_key(&keyword) => {
                if self.in_task { return Err("присваивание переменных внутри spawn пока не поддерживается".into()); }
                if !self.mutable_vars.contains(&keyword) { return Err(format!("нельзя изменять неизменяемую переменную {keyword}; объяви её через let mut")); }
                self.expect(Token::Equal, "=")?;
                let expr = self.expr(0)?;
                self.expect(Token::Semicolon, ";")?;
                let actual = self.ty(&expr)?;
                let expected = self.vars[&keyword];
                if actual != expected { return Err(format!("нельзя присвоить {actual:?} переменной {keyword} типа {expected:?}")); }
                let opcode = match expected { Ty::Int => "SET_I", Ty::Bool => "SET_B", Ty::Str => "SET_S" };
                self.ir.push_str(&format!("{opcode}\t{keyword}\t{}\n", self.ir_expr(&expr)));
            }
            _ => return Err(format!("неизвестная инструкция: {keyword}")),
        }
        Ok(())
    }
    fn expr(&mut self, min_prec: u8) -> Result<Expr, String> {
        if self.expression_depth >= 128 { return Err("вложенность выражений превышает 128 уровней".into()); }
        self.expression_depth += 1;
        let result = self.expr_inner(min_prec);
        self.expression_depth -= 1;
        result
    }
    fn expr_inner(&mut self, min_prec: u8) -> Result<Expr, String> {
        let mut left = match self.take() {
            Token::Number(value) => Expr::Int(value),
            Token::String(value) => Expr::Str(value),
            Token::Ident(name) if name == "unsafe" => {
                self.expect(Token::LBrace, "{")?;
                self.unsafe_depth += 1;
                let expression = self.expr(0);
                self.unsafe_depth -= 1;
                let expression = expression?;
                self.expect(Token::RBrace, "}")?;
                Expr::Unsafe(Box::new(expression))
            }
            Token::Ident(name) if name == "true" => Expr::Bool(true),
            Token::Ident(name) if name == "false" => Expr::Bool(false),
            Token::Ident(name) => {
                if self.eat(Token::LParen) {
                    if self.ffi_functions.contains_key(&name) && self.unsafe_depth == 0 {
                        return Err(format!("вызов внешней функции {name} требует блока unsafe {{ ... }}"));
                    }
                    let mut args = Vec::new();
                    if *self.peek() != Token::RParen {
                        loop {
                            args.push(self.expr(0)?);
                            if !self.eat(Token::Comma) { break; }
                        }
                    }
                    self.expect(Token::RParen, ")")?;
                    if name == "button" {
                        if self.in_task { return Err("button нельзя вызывать внутри spawn".into()); }
                        if args.len() != 2 { return Err("button ожидает два строковых аргумента: id и подпись".into()); }
                        let mut args = args.into_iter();
                        let id = match args.next().unwrap() { Expr::Str(value) => value, _ => return Err("первый аргумент button должен быть строковым id".into()) };
                        let label = match args.next().unwrap() { Expr::Str(value) => value, _ => return Err("второй аргумент button должен быть строкой".into()) };
                        if id.is_empty() || id.len() > 128 || label.is_empty() || label.len() > 512 { return Err("id button: 1–128 байт, подпись: 1–512 байт".into()); }
                        if id.starts_with("__cplus_") { return Err("префикс id __cplus_ зарезервирован host-приложением".into()); }
                        Expr::Button(id, label)
                    } else { Expr::Call(name, args) }
                } else { Expr::Var(name) }
            }
            Token::Minus => Expr::Unary("UNARY_NEG", Box::new(self.expr(6)?)),
            Token::Bang => Expr::Unary("LOGICAL_NOT", Box::new(self.expr(6)?)),
            Token::LParen => { let expr = self.expr(0)?; self.expect(Token::RParen, ")")?; expr },
            token => return Err(format!("ожидалось выражение, получено {token:?}")),
        };
        loop {
            let (op, precedence) = match self.peek() {
                Token::OrOr => ("||", 1), Token::AndAnd => ("&&", 2),
                Token::EqualEqual => ("==", 3), Token::BangEqual => ("!=", 3),
                Token::Less => ("<", 3), Token::LessEqual => ("<=", 3),
                Token::Greater => (">", 3), Token::GreaterEqual => (">=", 3),
                Token::Plus => ("+", 4), Token::Minus => ("-", 4),
                Token::Star => ("*", 5), Token::Slash => ("/", 5), _ => break,
            };
            if precedence < min_prec { break; }
            self.take();
            let right = self.expr(precedence + 1)?;
            left = Expr::Binary(Box::new(left), op.to_owned(), Box::new(right));
        }
        Ok(left)
    }
    fn ty(&self, expr: &Expr) -> Result<Ty, String> {
        match expr {
            Expr::Int(_) => Ok(Ty::Int),
            Expr::Bool(_) => Ok(Ty::Bool),
            Expr::Str(_) => Ok(Ty::Str),
            Expr::Var(name) => self.vars.get(name).copied().ok_or_else(|| format!("необъявленная переменная: {name}")),
            Expr::Button(_, _) => Ok(Ty::Bool),
            Expr::Call(name, args) => {
                let function = self.ffi_functions.get(name).ok_or_else(|| format!("необъявленная внешняя функция: {name}"))?;
                if args.len() != function.params.len() { return Err(format!("{name} ожидает {} аргументов, получено {}", function.params.len(), args.len())); }
                for (argument, expected) in args.iter().zip(&function.params) {
                    let expected_type = match expected { FfiParam::I64 => Ty::Int, FfiParam::CStr => Ty::Str };
                    if self.ty(argument)? != expected_type { return Err(format!("неверный тип аргумента при вызове {name}; ожидался {expected_type:?}")); }
                }
                Ok(Ty::Int)
            }
            Expr::Unsafe(value) => self.ty(value),
            Expr::Unary(op, value) => {
                let expected = if *op == "UNARY_NEG" { Ty::Int } else { Ty::Bool };
                if self.ty(value)? == expected { Ok(expected) }
                else { Err(format!("оператор {} требует тип {expected:?}", if *op == "UNARY_NEG" { "-" } else { "!" })) }
            }
            Expr::Binary(left, op, right) => {
                let left_type = self.ty(left)?;
                let right_type = self.ty(right)?;
                match op.as_str() {
                    "&&" | "||" if contains_ffi_call(left) || contains_ffi_call(right) => Err(format!("FFI-вызовы в логических выражениях пока запрещены до реализации short-circuit для {op}")),
                    "&&" | "||" if contains_button(left) || contains_button(right) => Err(format!("button нужно проверять отдельно в if для корректного события: {op}")),
                    "&&" | "||" if left_type == Ty::Bool && right_type == Ty::Bool => Ok(Ty::Bool),
                    "&&" | "||" => Err(format!("оператор {op} требует два значения bool")),
                    "==" | "!=" if left_type == right_type => Ok(Ty::Bool),
                    "==" | "!=" => Err(format!("оператор {op} сравнивает значения одного типа")),
                    "<" | "<=" | ">" | ">=" if left_type == Ty::Int && right_type == Ty::Int => Ok(Ty::Bool),
                    "<" | "<=" | ">" | ">=" => Err(format!("оператор {op} требует целые числа")),
                    "+" | "-" | "*" | "/" if left_type == Ty::Int && right_type == Ty::Int => Ok(Ty::Int),
                    _ => Err(format!("оператор {op} пока поддерживает только целые числа")),
                }
            }
        }
    }
    fn ir_expr(&self, expr: &Expr) -> String {
        let mut tokens = Vec::new();
        Self::postfix(expr, &mut tokens);
        tokens.join(" ")
    }
    fn postfix(expr: &Expr, out: &mut Vec<String>) {
        match expr {
            Expr::Int(value) => out.push(format!("N{value}")),
            Expr::Bool(value) => out.push(if *value { "Btrue".into() } else { "Bfalse".into() }),
            Expr::Str(value) => out.push(format!("S{}", hex(value.as_bytes()))),
            Expr::Var(name) => out.push(format!("V{name}")),
            Expr::Call(name, args) => {
                for argument in args { Self::postfix(argument, out); }
                out.push(format!("C{name}:{}", args.len()));
            }
            Expr::Button(id, label) => out.push(format!("Q{}:{}", hex(id.as_bytes()), hex(label.as_bytes()))),
            Expr::Unsafe(value) => Self::postfix(value, out),
            Expr::Unary(op, value) => { Self::postfix(value, out); out.push((*op).into()); }
            Expr::Binary(left, op, right) => {
                Self::postfix(left, out); Self::postfix(right, out); out.push(op.clone());
            }
        }
    }
}

fn valid_game_path(value: &str) -> bool {
    value.ends_with(".cp") && !value.starts_with('/') && !value.contains('\\') && !value.contains(':')
        && value.split('/').all(|part| !part.is_empty() && part != "." && part != "..")
}

fn valid_resource_path(value: &str, extensions: &[&str]) -> bool {
    let extension = value.rsplit('.').next().unwrap_or("").to_ascii_lowercase();
    !value.is_empty() && !value.starts_with('/') && !value.contains('\\') && !value.contains(':')
        && !value.chars().any(char::is_control)
        && value.split('/').all(|part| !part.is_empty() && part != "." && part != "..")
        && extensions.contains(&extension.as_str())
}

fn contains_variable(expr: &Expr) -> bool {
    match expr {
        Expr::Var(_) => true,
        Expr::Unary(_, value) => contains_variable(value),
        Expr::Call(_, args) => args.iter().any(contains_variable),
        Expr::Button(_, _) => false,
        Expr::Unsafe(value) => contains_variable(value),
        Expr::Binary(left, _, right) => contains_variable(left) || contains_variable(right),
        Expr::Int(_) | Expr::Bool(_) | Expr::Str(_) => false,
    }
}
fn contains_ffi_call(expr: &Expr) -> bool {
    match expr {
        Expr::Call(_, _) => true,
        Expr::Button(_, _) => false,
        Expr::Unary(_, value) | Expr::Unsafe(value) => contains_ffi_call(value),
        Expr::Binary(left, _, right) => contains_ffi_call(left) || contains_ffi_call(right),
        Expr::Int(_) | Expr::Bool(_) | Expr::Str(_) | Expr::Var(_) => false,
    }
}
fn contains_button(expr: &Expr) -> bool {
    match expr {
        Expr::Button(_, _) => true,
        Expr::Call(_, args) => args.iter().any(contains_button),
        Expr::Unary(_, value) | Expr::Unsafe(value) => contains_button(value),
        Expr::Binary(left, _, right) => contains_button(left) || contains_button(right),
        Expr::Int(_) | Expr::Bool(_) | Expr::Str(_) | Expr::Var(_) => false,
    }
}
fn hex(bytes: &[u8]) -> String {
    const DIGITS: &[u8; 16] = b"0123456789abcdef";
    let mut result = String::with_capacity(bytes.len() * 2);
    for &byte in bytes { result.push(DIGITS[(byte >> 4) as usize] as char); result.push(DIGITS[(byte & 15) as usize] as char); }
    result
}
pub(crate) fn compile(src: &str) -> Result<String, String> {
    if src.len() > 16 * 1024 * 1024 { return Err("исходный файл превышает ограничение 16 МиБ".into()); }
    let tokens = lex(src)?;
    Parser { tokens, pos: 0, vars: HashMap::new(), mutable_vars: std::collections::HashSet::new(), ffi_functions: HashMap::new(), unsafe_depth: 0, ir: "CPLUS_IR_V1\n".into(), task_count: 0, in_task: false, saw_return: false, expression_depth: 0, game_count: 0, label_count: 0 }.parse()
}

const MAX_PROJECT_SOURCE_BYTES: usize = 16 * 1024 * 1024;
const MAX_PROJECT_MODULES: usize = 64;

fn parse_import_line(line: &str) -> Result<Option<&str>, String> {
    let trimmed = line.trim();
    let Some(rest) = trimmed.strip_prefix("import") else { return Ok(None); };
    if !rest.chars().next().map(char::is_whitespace).unwrap_or(false) { return Ok(None); }
    let rest = rest.trim_start();
    if !rest.starts_with('"') { return Err("после import ожидался путь в кавычках".into()); }
    let rest = &rest[1..];
    let end = rest.find('"').ok_or_else(|| "незакрытая кавычка в import".to_owned())?;
    let path = &rest[..end];
    if path.is_empty() { return Err("путь import не может быть пустым".into()); }
    if rest[end + 1..].trim() != ";" { return Err("после пути import ожидалась точка с запятой".into()); }
    Ok(Some(path))
}

fn expand_project_file(
    file: &Path,
    project_root: &Path,
    is_root: bool,
    visiting: &mut Vec<PathBuf>,
    visited: &mut HashSet<PathBuf>,
    modules: &mut Vec<String>,
    total_bytes: &mut usize,
) -> Result<String, String> {
    let canonical = file.canonicalize().map_err(|error| format!("не удалось открыть импорт {}: {error}", file.display()))?;
    if !canonical.starts_with(project_root) {
        return Err(format!("импорт выходит за пределы проекта: {}", file.display()));
    }
    if visiting.contains(&canonical) {
        return Err(format!("цикл импортов обнаружен в {}", canonical.display()));
    }
    if !is_root && !matches!(canonical.extension().and_then(|ext| ext.to_str()), Some("cp" | "hp")) {
        return Err(format!("поддерживаются только импорты .cp и .hp: {}", canonical.display()));
    }
    if !is_root && visited.contains(&canonical) { return Ok(String::new()); }
    if visited.len() >= MAX_PROJECT_MODULES { return Err("проект превышает лимит 64 файлов".into()); }
    let file_size = fs::metadata(&canonical).map_err(|error| format!("{}: {error}", canonical.display()))?.len();
    if file_size > MAX_PROJECT_SOURCE_BYTES as u64 || (*total_bytes as u64).saturating_add(file_size) > MAX_PROJECT_SOURCE_BYTES as u64 {
        return Err("суммарный размер файлов проекта превышает 16 МиБ".into());
    }
    let source = fs::read_to_string(&canonical).map_err(|error| format!("{}: {error}", canonical.display()))?;
    *total_bytes = total_bytes.checked_add(source.len()).ok_or_else(|| "слишком большой проект".to_owned())?;
    visiting.push(canonical.clone());
    let mut body = String::new();
    for line in source.lines() {
        match parse_import_line(line)? {
            Some(import) => {
                let relative = Path::new(import);
                if import.contains('\\') || import.contains(':') || relative.is_absolute() || relative.components().any(|part| matches!(part, std::path::Component::ParentDir | std::path::Component::RootDir | std::path::Component::Prefix(_))) {
                    return Err(format!("путь import должен оставаться внутри проекта: {import}"));
                }
                let imported_path = canonical.parent().unwrap_or(project_root).join(relative);
                let imported_body = expand_project_file(&imported_path, project_root, false, visiting, visited, modules, total_bytes)?;
                if !imported_body.is_empty() { modules.push(imported_body); }
            }
            None => { body.push_str(line); body.push('\n'); }
        }
    }
    visiting.pop();
    visited.insert(canonical);
    Ok(body)
}

pub(crate) fn load_project_source(path: &Path) -> Result<String, String> {
    let root_file = path.canonicalize().map_err(|error| format!("{}: {error}", path.display()))?;
    let project_root = root_file.parent().ok_or_else(|| "не удалось определить корень проекта".to_owned())?.to_path_buf();
    let mut visiting = Vec::new();
    let mut visited = HashSet::new();
    let mut modules = Vec::new();
    let mut total_bytes = 0usize;
    let root_source = expand_project_file(&root_file, &project_root, true, &mut visiting, &mut visited, &mut modules, &mut total_bytes)?;
    modules.push(root_source);
    Ok(modules.join("\n"))
}

pub(crate) fn decode_hex(value: &str) -> Result<String, String> {
    if value.len() % 2 != 0 { return Err("неверная hex-строка в IR".into()); }
    let mut bytes = Vec::with_capacity(value.len() / 2);
    for pair in value.as_bytes().chunks_exact(2) {
        let pair = std::str::from_utf8(pair).map_err(|_| "неверная hex-строка в IR")?;
        bytes.push(u8::from_str_radix(pair, 16).map_err(|_| "неверная hex-строка в IR")?);
    }
    String::from_utf8(bytes).map_err(|_| "IR содержит некорректный UTF-8".into())
}

pub(crate) fn game_entries(ir: &str) -> Result<Vec<(String, String)>, String> {
    let mut entries = Vec::new();
    for line in ir.lines().skip(1) {
        if !line.starts_with("GAME\t") { continue; }
        let fields: Vec<&str> = line.split('\t').collect();
        if fields.len() == 3 && fields[0] == "GAME" {
            entries.push((decode_hex(fields[1])?, decode_hex(fields[2])?));
        } else {
            return Err("некорректное объявление game в IR".into());
        }
    }
    Ok(entries)
}

pub fn list_games(src: &str) -> Result<String, String> {
    let ir = compile(src)?;
    let mut result = String::new();
    for (title, path) in game_entries(&ir)? {
        result.push_str(&hex(title.as_bytes()));
        result.push('\t');
        result.push_str(&hex(path.as_bytes()));
        result.push('\n');
    }
    Ok(result)
}


#[cfg(test)]
mod project_import_tests {
    use super::{compile, load_project_source};
    use std::{fs, time::{SystemTime, UNIX_EPOCH}};

    #[test]
    fn expands_nested_project_imports_and_rejects_cycles() {
        let unique = SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_nanos();
        let root = std::env::temp_dir().join(format!("cplus-import-test-{}-{unique}", std::process::id()));
        fs::create_dir_all(root.join("include")).unwrap();
        fs::write(root.join("main.cp"), "import \"include/api.hp\";\nfn main() { print(42); }\n").unwrap();
        fs::write(root.join("include/api.hp"), "unsafe extern \"C\" { fn strlen(value: *const u8) -> i64; }\n").unwrap();
        let expanded = load_project_source(&root.join("main.cp")).unwrap();
        let ir = compile(&expanded).unwrap();
        assert!(ir.contains("FFI_DECL\tstrlen\t"));
        fs::write(root.join("include/api.hp"), "import \"loop.hp\";\n").unwrap();
        fs::write(root.join("include/loop.hp"), "import \"api.hp\";\n").unwrap();
        assert!(load_project_source(&root.join("main.cp")).unwrap_err().contains("цикл импортов"));
        fs::remove_dir_all(root).unwrap();
    }
}
