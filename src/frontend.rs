use std::{collections::{HashMap, HashSet}, fs, path::{Path, PathBuf}};

#[path = "lexer.rs"]
mod lexer;
use lexer::{lex, Token};
#[path = "runtime.rs"]
mod runtime;
#[path = "json.rs"]
mod json;
pub use runtime::{run_source, run_source_with_event};


#[derive(Clone, Copy, Debug, PartialEq)]
enum Ty { Int, F64, Bool, Str, IntArray, Struct(usize) }

fn builtin_signature(name: &str) -> Option<(&'static str, Vec<Ty>, Ty)> {
    use Ty::{Bool, F64, Int, Str};
    let signature = match name {
        "read_file" => ("fs", vec![Str], Str),
        "write_file" => ("fs", vec![Str, Str], Bool),
        "file_exists" => ("fs", vec![Str], Bool),
        "json_get_raw" | "json_get_string" => ("json", vec![Str, Str], Str),
        "json_get_i64" => ("json", vec![Str, Str], Int),
        "json_get_bool" | "json_has" => ("json", vec![Str, Str], Bool),
        "json_quote" => ("json", vec![Str], Str),
        "json_number" => ("json", vec![Int], Str),
        "json_boolean" => ("json", vec![Bool], Str),
        "sin" | "cos" | "sqrt" | "abs_f64" => ("math", vec![F64], F64),
        "atan2" => ("math", vec![F64, F64], F64),
        "rand" => ("math", vec![], F64),
        "now_ms" => ("time", vec![], Int),
        "elapsed_ms" => ("time", vec![Int], Int),
        "delta_seconds" => ("time", vec![Int], F64),
        _ => return None,
    };
    Some(signature)
}
fn encode_ty(ty: Ty) -> &'static str { match ty { Ty::Int => "i64", Ty::F64 => "f64", Ty::Bool => "bool", Ty::Str => "str", Ty::IntArray => "i64[]", Ty::Struct(_) => "struct" } }
fn parse_ty_tokens(tokens: &[Token], cursor: &mut usize) -> Option<Ty> {
    if let Some(Token::Ident(name)) = tokens.get(*cursor) {
        *cursor += 1;
        return match name.as_str() { "i64" | "int" => Some(Ty::Int), "f64" => Some(Ty::F64), "bool" => Some(Ty::Bool), "str" => Some(Ty::Str), _ => None };
    }
    if tokens.get(*cursor) == Some(&Token::LBracket) && tokens.get(*cursor + 1) == Some(&Token::Ident("i64".into())) && tokens.get(*cursor + 2) == Some(&Token::RBracket) {
        *cursor += 3; return Some(Ty::IntArray);
    }
    None
}
#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) enum FfiParam { I64, CStr }
#[derive(Clone, Debug)]
pub(super) struct FfiFunction { pub(super) params: Vec<FfiParam>, pub(super) library: Option<String> }
#[derive(Clone, Debug)]
enum Expr { Int(i64), Float(f64), Bool(bool), Str(String), Array(Vec<Expr>), StructInit(String, Vec<(String, Expr)>), Field(String, String), AllocArray(Box<Expr>), ArrayLength(Box<Expr>), Var(String), Index(String, Box<Expr>), Call(String, Vec<Expr>), Button(String, String), JoystickX(String), JoystickY(String), JoystickActive(String), Unsafe(Box<Expr>), Unary(&'static str, Box<Expr>), Binary(Box<Expr>, String, Box<Expr>) }
#[derive(Clone)]
struct LoopContext { continue_label: usize, break_label: usize, scope_depth: usize }
struct Parser { tokens: Vec<Token>, pos: usize, std_modules: HashSet<String>, loop_stack: Vec<LoopContext>, scope_depth: usize, vars: HashMap<String, Ty>, mutable_vars: std::collections::HashSet<String>, ffi_functions: HashMap<String, FfiFunction>, function_names: HashSet<String>, function_params: HashMap<String, Vec<(String, Ty)>>, function_returns: HashMap<String, Option<Ty>>, struct_names: HashMap<String, usize>, struct_defs: Vec<(String, Vec<(String, Ty)>)>, current_function: Option<String>, function_return_count: usize, temp_count: usize, unsafe_depth: usize, ir: String, task_count: usize, in_task: bool, saw_return: bool, expression_depth: usize, game_count: usize, label_count: usize, pixel_rect_count: usize, box3d_count: usize }

impl Parser {
    fn peek(&self) -> &Token { &self.tokens[self.pos] }
    fn take(&mut self) -> Token { let token = self.tokens[self.pos].clone(); self.pos += 1; token }
    fn eat(&mut self, expected: Token) -> bool {
        if *self.peek() == expected { self.pos += 1; true } else { false }
    }
    fn expect(&mut self, expected: Token, what: &str) -> Result<(), String> {
        if self.eat(expected) { Ok(()) } else {
            let start = self.pos.saturating_sub(4);
            let end = (self.pos + 5).min(self.tokens.len());
            let context = self.tokens[start..end].iter().map(|token| format!("{token:?}")).collect::<Vec<_>>().join(" ");
            Err(format!("ожидалось {what}, получено {:?} у токена {} ({context})", self.peek(), self.pos))
        }
    }
    fn ident(&mut self, what: &str) -> Result<String, String> {
        match self.take() { Token::Ident(name) => Ok(name), token => Err(format!("ожидалось {what}, получено {token:?}")) }
    }
    fn parse_type(&mut self, what: &str) -> Result<Ty, String> {
        if self.eat(Token::LBracket) {
            if self.ident("i64 в типе [i64]")? != "i64" { return Err("поддерживается только массивный тип [i64]".into()); }
            self.expect(Token::RBracket, "]")?;
            return Ok(Ty::IntArray);
        }
        let name = self.ident(what)?;
        match name.as_str() {
            "i64" | "int" => Ok(Ty::Int),
            "f64" => Ok(Ty::F64),
            "bool" => Ok(Ty::Bool),
            "str" => Ok(Ty::Str),
            _ => self.struct_names.get(&name).copied().map(Ty::Struct).ok_or_else(|| format!("неизвестный тип {name}")),
        }
    }

    fn parse_struct_decl(&mut self) -> Result<(), String> {
        self.expect(Token::Ident("struct".into()), "struct")?;
        let name = self.ident("имя struct")?;
        if self.struct_names.contains_key(&name) { return Err(format!("struct {name} объявлен повторно")); }
        self.expect(Token::LBrace, "{")?;
        let mut fields = Vec::new();
        while *self.peek() != Token::RBrace {
            if fields.len() >= 64 { return Err("struct C+ не может содержать больше 64 полей".into()); }
            let field = self.ident("имя поля struct")?;
            if fields.iter().any(|(existing, _)| existing == &field) { return Err(format!("поле {field} повторно объявлено в struct {name}")); }
            self.expect(Token::Colon, ":")?;
            let ty = self.parse_type("тип поля struct")?;
            if matches!(ty, Ty::Struct(_)) { return Err("вложенные struct пока не поддерживаются".into()); }
            fields.push((field, ty));
            if !self.eat(Token::Comma) { break; }
        }
        self.expect(Token::RBrace, "}")?;
        self.expect(Token::Semicolon, ";")?;
        if fields.is_empty() { return Err(format!("struct {name} должен содержать хотя бы одно поле")); }
        let id = self.struct_defs.len();
        self.struct_names.insert(name.clone(), id);
        self.struct_defs.push((name, fields));
        Ok(())
    }

    fn bind_struct_initializer(&mut self, name: &str, mutable: bool, expr: &Expr, global: bool) -> Result<(), String> {
        let (struct_name, values) = match expr { Expr::StructInit(struct_name, values) => (struct_name, values), _ => return Err("struct ожидает литерал вида Player { field: value }".into()) };
        let id = *self.struct_names.get(struct_name).ok_or_else(|| format!("неизвестный struct {struct_name}"))?;
        let fields = self.struct_defs[id].1.clone();
        self.vars.insert(name.to_owned(), Ty::Struct(id));
        if mutable { self.mutable_vars.insert(name.to_owned()); }
        for (field, ty) in fields {
            let value = values.iter().find(|(field_name, _)| field_name == &field).map(|(_, value)| value)
                .ok_or_else(|| format!("не задано поле {struct_name}.{field}"))?;
            let field_var = format!("{name}__{field}");
            if self.vars.contains_key(&field_var) { return Err(format!("внутреннее поле {field_var} конфликтует с переменной C+")); }
            self.vars.insert(field_var.clone(), ty);
            if mutable { self.mutable_vars.insert(field_var.clone()); }
            let opcode = match (global, ty) {
                (true, Ty::Int) => "GLOBAL_I", (true, Ty::F64) => "GLOBAL_F", (true, Ty::Bool) => "GLOBAL_B", (true, Ty::Str) => "GLOBAL_S", (true, Ty::IntArray) => "GLOBAL_A",
                (false, Ty::Int) => "LET_I", (false, Ty::F64) => "LET_F", (false, Ty::Bool) => "LET_B", (false, Ty::Str) => "LET_S", (false, Ty::IntArray) => "LET_A",
                (_, Ty::Struct(_)) => return Err("вложенные struct пока не поддерживаются".into()),
            };
            let encoded = self.lower_expr(value)?;
            self.ir.push_str(&format!("{opcode}\t{field_var}\t{encoded}\n"));
        }
        Ok(())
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
        let mut index = self.pos;
        while index + 2 < self.tokens.len() {
            if self.tokens[index] == Token::Ident("unsafe".into())
                && self.tokens.get(index + 1) == Some(&Token::Ident("extern".into())) {
                index += 2;
                while index < self.tokens.len() && self.tokens[index] != Token::LBrace { index += 1; }
                while index < self.tokens.len() && self.tokens[index] != Token::RBrace { index += 1; }
                index += 1;
                continue;
            }
            if self.tokens[index] != Token::Ident("fn".into()) { index += 1; continue; }
            let name = match &self.tokens[index + 1] { Token::Ident(name) => name.clone(), _ => { index += 1; continue; } };
            if self.tokens[index + 2] != Token::LParen { index += 1; continue; }
            let mut cursor = index + 3;
            let mut params = Vec::new();
            let mut valid = true;
            while cursor < self.tokens.len() && self.tokens[cursor] != Token::RParen {
                let param = match &self.tokens[cursor] { Token::Ident(param) => param.clone(), _ => { valid = false; break; } };
                cursor += 1;
                if self.tokens.get(cursor) != Some(&Token::Colon) { valid = false; break; }
                cursor += 1;
                let Some(ty) = parse_ty_tokens(&self.tokens, &mut cursor) else { valid = false; break; };
                params.push((param, ty));
                if self.tokens.get(cursor) == Some(&Token::Comma) { cursor += 1; }
                else if self.tokens.get(cursor) != Some(&Token::RParen) { valid = false; break; }
            }
            if valid && self.tokens.get(cursor) == Some(&Token::RParen) {
                cursor += 1;
                let return_type = if self.tokens.get(cursor) == Some(&Token::Minus) && self.tokens.get(cursor + 1) == Some(&Token::Greater) {
                    cursor += 2;
                    parse_ty_tokens(&self.tokens, &mut cursor)
                } else { None };
                if name != "main" {
                    self.function_names.insert(name.clone());
                    self.function_params.insert(name.clone(), params);
                    self.function_returns.insert(name.clone(), return_type);
                }
                index = cursor;
            } else { index += 1; }
        }
        let mut saw_main = false;
        while *self.peek() != Token::Eof {
            if matches!(self.peek(), Token::Ident(word) if word == "unsafe")
                && self.tokens.get(self.pos + 1) == Some(&Token::Ident("extern".into())) {
                self.parse_ffi_block()?;
                continue;
            }
            if matches!(self.peek(), Token::Ident(word) if word == "struct") {
                self.parse_struct_decl()?;
                continue;
            }
            if matches!(self.peek(), Token::Ident(word) if word == "let") {
                self.take();
                let is_mutable = matches!(self.peek(), Token::Ident(word) if word == "mut");
                if is_mutable { self.take(); }
                let name = self.ident("имя глобальной переменной")?;
                if self.vars.contains_key(&name) { return Err(format!("глобальная переменная {name} объявлена повторно")); }
                self.expect(Token::Equal, "=")?;
                let expr = self.expr(0)?;
                self.expect(Token::Semicolon, ";")?;
                let ty = self.ty(&expr)?;
                if matches!(ty, Ty::Struct(_)) {
                    self.bind_struct_initializer(&name, is_mutable, &expr, true)?;
                } else {
                    let opcode = match ty { Ty::Int => "GLOBAL_I", Ty::F64 => "GLOBAL_F", Ty::Bool => "GLOBAL_B", Ty::Str => "GLOBAL_S", Ty::IntArray => "GLOBAL_A", Ty::Struct(_) => unreachable!() };
                    self.vars.insert(name.clone(), ty);
                    if is_mutable { self.mutable_vars.insert(name.clone()); }
                    let encoded = self.lower_expr(&expr)?;
                    self.ir.push_str(&format!("{opcode}\t{name}\t{encoded}\n"));
                }
                continue;
            }
            if self.ident("объявление fn")? != "fn" { return Err("на верхнем уровне ожидается fn или let".into()); }
            let name = self.ident("имя функции")?;
            self.expect(Token::LParen, "(")?;
            let mut params: Vec<(String, Ty)> = Vec::new();
            while *self.peek() != Token::RParen {
                if params.len() >= 64 { return Err("функция C+ не может иметь больше 64 параметров".into()); }
                let param = self.ident("имя параметра")?;
                self.expect(Token::Colon, ":")?;
                let ty = if self.eat(Token::LBracket) {
                    if self.ident("i64 в типе [i64]")? != "i64" { return Err("поддерживается только массивный параметр [i64]".into()); }
                    self.expect(Token::RBracket, "]")?;
                    Ty::IntArray
                } else {
                    match self.ident("тип параметра i64, f64, bool или str")?.as_str() { "i64" | "int" => Ty::Int, "f64" => Ty::F64, "bool" => Ty::Bool, "str" => Ty::Str, other => return Err(format!("неподдерживаемый тип параметра {other}")) }
                };
                if params.iter().any(|(existing, _)| existing == &param) { return Err(format!("параметр {param} объявлен повторно")); }
                params.push((param, ty));
                if !self.eat(Token::Comma) { break; }
            }
            self.expect(Token::RParen, ")")?;
            let return_type = if self.eat(Token::Minus) {
                self.expect(Token::Greater, ">")?;
                let ty = self.parse_type("тип возврата функции")?;
                if !matches!(ty, Ty::Int | Ty::F64 | Ty::Bool | Ty::Str) { return Err("функции пока возвращают только i64, f64, bool или str".into()); }
                Some(ty)
            } else { None };
            if name == "main" && return_type.is_some() { return Err("fn main пока не может возвращать значение".into()); }
            self.expect(Token::LBrace, "{")?;
            if name == "main" {
                if !params.is_empty() { return Err("fn main не принимает параметры".into()); }
                if saw_main { return Err("fn main объявлена повторно".into()); }
                saw_main = true;
                self.ir.push_str("MAIN_BEGIN\n");
            } else {
                if !self.function_names.contains(&name) { return Err(format!("неизвестная функция {name}")); }
                let declared = self.function_params.get(&name).cloned().unwrap_or_default();
                if params != declared { return Err(format!("сигнатура функции {name} не совпадает с объявлением")); }
                if self.function_returns.get(&name).copied().flatten() != return_type { return Err(format!("тип возврата функции {name} не совпадает с объявлением")); }
                self.current_function = Some(name.clone());
                self.function_return_count = 0;
                let parsed = params.iter().map(|(param, ty)| format!("{param}:{}", encode_ty(*ty))).collect::<Vec<_>>().join(",");
                self.ir.push_str(&format!("FUNC_BEGIN\t{name}\t{parsed}\n"));
            }
            let saved_vars = self.vars.clone();
            let saved_mutable = self.mutable_vars.clone();
            for (param, ty) in &params {
                if self.vars.contains_key(param) { return Err(format!("параметр {param} конфликтует с глобальной переменной")); }
                self.vars.insert(param.clone(), *ty);
                if *ty == Ty::IntArray { self.mutable_vars.insert(param.clone()); }
            }
            while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
            self.expect(Token::RBrace, "}")?;
            self.vars = saved_vars;
            self.mutable_vars = saved_mutable;
            if name == "main" {
                self.ir.push_str("MAIN_END\n");
            } else {
                if return_type.is_some() && self.function_return_count == 0 { return Err(format!("функция {name} должна содержать return со значением")); }
                self.current_function = None;
                self.ir.push_str(if return_type.is_some() { "MISSING_RETURN\n" } else { "RETURN\n" });
                self.ir.push_str(&format!("FUNC_END\t{name}\n"));
            }
        }
        if !saw_main { return Err("программа должна содержать fn main()".into()); }
        if self.task_count > 0 && self.saw_return { return Err("return вместе со spawn пока не поддерживается".into()); }
        Ok(self.ir)
    }
    fn statement(&mut self) -> Result<(), String> {
        let keyword = self.ident("let, print, if, while, game, spawn или return")?;
        match keyword.as_str() {
            _ if self.function_names.contains(&keyword) => {
                if self.in_task { return Err("вызов функций из spawn пока не поддерживается".into()); }
                self.expect(Token::LParen, "(")?;
                let mut args = Vec::new();
                if *self.peek() != Token::RParen {
                    loop {
                        args.push(self.expr(0)?);
                        if !self.eat(Token::Comma) { break; }
                    }
                }
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                let params = self.function_params.get(&keyword).cloned().unwrap_or_default();
                if args.len() != params.len() { return Err(format!("{keyword} ожидает {} аргументов, получено {}", params.len(), args.len())); }
                for (argument, (param, expected)) in args.iter().zip(&params) {
                    let actual = self.ty(argument)?;
                    if actual != *expected { return Err(format!("аргумент {param} функции {keyword}: ожидался {}, получен {}", encode_ty(*expected), encode_ty(actual))); }
                }
                let mut encoded_args = Vec::with_capacity(args.len());
                for argument in &args { encoded_args.push(self.lower_expr(argument)?); }
                let encoded = encoded_args.join("\t");
                if encoded.is_empty() { self.ir.push_str(&format!("CALL\t{keyword}\n")); }
                else { self.ir.push_str(&format!("CALL\t{keyword}\t{encoded}\n")); }
            }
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
            "tree_set_pos" | "tree_set_size" | "tree_set_tiers" | "tree_set_style"
            | "tree_set_lights" | "tree_draw" | "snow_config" | "snow_draw" => {
                if self.in_task { return Err(format!("{keyword} нельзя вызывать внутри spawn")); }
                if !self.vars.contains_key("__new_year_library") { return Err(format!("{keyword} требует import \"include/new_year.hp\"")); }
                self.expect(Token::LParen, "(")?;
                let mut args = Vec::new();
                if *self.peek() != Token::RParen {
                    loop {
                        args.push(self.expr(0)?);
                        if !self.eat(Token::Comma) { break; }
                    }
                }
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                let expected_count = match keyword.as_str() {
                    "tree_set_pos" | "tree_set_size" | "snow_config" => 2,
                    "tree_set_tiers" | "tree_draw" | "snow_draw" => if keyword.ends_with("_draw") { 0 } else { 1 },
                    "tree_set_style" | "tree_set_lights" => 2,
                    _ => unreachable!(),
                };
                if args.len() != expected_count { return Err(format!("{keyword} ожидает {expected_count} аргумент(а/ов), получено {}", args.len())); }
                let mut encoded = Vec::with_capacity(args.len());
                for (index, arg) in args.iter().enumerate() {
                    match keyword.as_str() {
                        "tree_set_style" if index < 2 => {
                            if self.ty(arg)? != Ty::Bool { return Err("tree_set_style ожидает два bool".into()); }
                        }
                        "tree_set_lights" if index == 1 => {
                            if !matches!(arg, Expr::Str(mode) if mode == "static" || mode == "blink") {
                                return Err("tree_set_lights: режим должен быть строкой \"static\" или \"blink\"".into());
                            }
                        }
                        _ if self.ty(arg)? != Ty::Int => return Err(format!("аргумент {} функции {keyword} должен быть целым числом", index + 1)),
                        _ => {}
                    }
                    encoded.push(self.lower_expr(arg)?);
                }
                let opcode = match keyword.as_str() {
                    "tree_set_pos" => "NEW_YEAR_POS", "tree_set_size" => "NEW_YEAR_SIZE",
                    "tree_set_tiers" => "NEW_YEAR_TIERS", "tree_set_style" => "NEW_YEAR_STYLE",
                    "tree_set_lights" => "NEW_YEAR_LIGHTS", "tree_draw" => "NEW_YEAR_TREE_DRAW",
                    "snow_config" => "NEW_YEAR_SNOW_CONFIG", "snow_draw" => "NEW_YEAR_SNOW_DRAW",
                    _ => unreachable!(),
                };
                if encoded.is_empty() { self.ir.push_str(&format!("{opcode}\n")); }
                else { self.ir.push_str(&format!("{opcode}\t{}\n", encoded.join("\t"))); }
            }
            "joystick" | "Joystick" => {
                if self.in_task { return Err("Joystick нельзя вызывать внутри spawn".into()); }
                self.expect(Token::LParen, "(")?;
                let mut args = Vec::with_capacity(4);
                for index in 0..4 {
                    if index > 0 { self.expect(Token::Comma, ",")?; }
                    args.push(self.expr(0)?);
                }
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if self.ty(&args[0])? != Ty::Int || self.ty(&args[1])? != Ty::Int || self.ty(&args[2])? != Ty::Int {
                    return Err("Joystick ожидает целые X, Y и Size, затем строковый purpose/id".into());
                }
                let purpose = match &args[3] { Expr::Str(value) => value, _ => return Err("четвёртый аргумент Joystick должен быть строковым purpose/id".into()) };
                if purpose.is_empty() || purpose.len() > 64 { return Err("purpose/id Joystick должен содержать 1–64 байта".into()); }
                let mut encoded = Vec::with_capacity(3);
                for arg in &args[..3] { encoded.push(self.lower_expr(arg)?); }
                self.ir.push_str(&format!("UI_JOYSTICK\t{}\t{}\t{}\t{}\n", encoded[0], encoded[1], encoded[2], hex(purpose.as_bytes())));
            }
            "scene3d" | "box3d" | "camera3d" => {
                if self.in_task { return Err(format!("{keyword} нельзя вызывать внутри spawn")); }
                let is_scene = keyword == "scene3d";
                let is_camera = keyword == "camera3d";
                let arg_count = if is_scene { 3 } else if is_camera { 4 } else { 7 };
                self.expect(Token::LParen, "(")?;
                let mut args = Vec::with_capacity(arg_count);
                for index in 0..arg_count {
                    if index > 0 { self.expect(Token::Comma, ",")?; }
                    let arg = self.expr(0)?;
                    if self.ty(&arg)? != Ty::Int { return Err(format!("{keyword} принимает только целые значения")); }
                    args.push(self.lower_expr(&arg)?);
                }
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if is_scene { self.ir.push_str(&format!("UI_SCENE3D\t{}\n", args.join("\t"))); }
                else if is_camera { self.ir.push_str(&format!("UI_CAMERA3D\t{}\n", args.join("\t"))); }
                else {
                    self.box3d_count = self.box3d_count.checked_add(1).ok_or_else(|| "слишком много 3D-объектов".to_owned())?;
                    if self.box3d_count > 1024 { return Err("программа может объявить не больше 1024 box3d".into()); }
                    self.ir.push_str(&format!("UI_BOX3D\t{}\n", args.join("\t")));
                }
            }
            "pixel" | "pixel_rect" => {
                if self.in_task { return Err(format!("{keyword} нельзя вызывать внутри spawn")); }
                let is_pixel = keyword == "pixel";
                let arg_count = if is_pixel { 3 } else { 5 };
                self.expect(Token::LParen, "(")?;
                let mut args = Vec::with_capacity(arg_count);
                for index in 0..arg_count {
                    if index > 0 { self.expect(Token::Comma, ",")?; }
                    let arg = self.expr(0)?;
                    if self.ty(&arg)? != Ty::Int { return Err(format!("{keyword} ожидает целые координаты, размеры и RGB-цвет")); }
                    args.push(self.lower_expr(&arg)?);
                }
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                self.pixel_rect_count = self.pixel_rect_count.checked_add(1).ok_or_else(|| "слишком много пиксельных команд".to_owned())?;
                if self.pixel_rect_count > 8192 { return Err("одна программа может нарисовать не больше 8192 pixel/pixel_rect команд".into()); }
                if is_pixel { self.ir.push_str(&format!("UI_PIXEL_RECT\t{}\t{}\tN1\tN1\t{}\n", args[0], args[1], args[2])); }
                else { self.ir.push_str(&format!("UI_PIXEL_RECT\t{}\n", args.join("\t"))); }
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
                    bounds.push(self.lower_expr(&bound)?);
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
                let condition_ir = self.lower_expr(&condition)?;
                self.ir.push_str(&format!("JUMP_IF_FALSE\t{condition_ir}\tL{otherwise}\nSCOPE_BEGIN\n"));
                self.scope_depth += 1;
                self.expect(Token::LBrace, "{")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                self.expect(Token::RBrace, "}")?;
                self.scope_depth -= 1;
                self.vars = outer_vars.clone();
                self.mutable_vars = outer_mutable_vars.clone();
                self.ir.push_str(&format!("SCOPE_END\nJUMP\tL{end}\nLABEL\tL{otherwise}\n"));
                if matches!(self.peek(), Token::Ident(name) if name == "else") {
                    self.take();
                    self.expect(Token::LBrace, "{")?;
                    self.ir.push_str("SCOPE_BEGIN\n");
                    self.scope_depth += 1;
                    while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                    self.expect(Token::RBrace, "}")?;
                    self.scope_depth -= 1;
                    self.ir.push_str("SCOPE_END\n");
                }
                self.vars = outer_vars;
                self.mutable_vars = outer_mutable_vars;
                self.ir.push_str(&format!("LABEL\tL{end}\n"));
            }
            "break" | "continue" => {
                self.expect(Token::Semicolon, ";")?;
                let context = self.loop_stack.last().cloned().ok_or_else(|| format!("{keyword} допустим только внутри цикла"))?;
                let scopes_to_close = self.scope_depth.saturating_sub(context.scope_depth);
                for _ in 0..scopes_to_close { self.ir.push_str("SCOPE_END\n"); }
                let target = if keyword == "break" { context.break_label } else { context.continue_label };
                self.ir.push_str(&format!("JUMP\tL{target}\n"));
            }
            "for" => {
                if self.in_task { return Err("for внутри spawn пока не поддерживается".into()); }
                self.expect(Token::LParen, "(")?;
                if self.ident("let в инициализаторе for")? != "let" { return Err("инициализатор for должен иметь вид let mut i = 0".into()); }
                if self.ident("mut")? != "mut" { return Err("переменная-счётчик for должна быть mut".into()); }
                let name = self.ident("переменная-счётчик for")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                if self.vars.contains_key(&name) { return Err(format!("переменная {name} уже объявлена в этой области")); }
                self.expect(Token::Equal, "=")?;
                let initial = self.expr(0)?;
                if self.ty(&initial)? != Ty::Int { return Err("инициализатор for должен иметь тип i64".into()); }
                self.expect(Token::Semicolon, ";")?;
                self.vars.insert(name.clone(), Ty::Int);
                self.mutable_vars.insert(name.clone());
                let condition = self.expr(0)?;
                if self.ty(&condition)? != Ty::Bool { return Err("условие for должно иметь тип bool".into()); }
                self.expect(Token::Semicolon, ";")?;
                let update_name = self.ident("переменная в обновлении for")?;
                if update_name != name { return Err("в обновлении for можно изменять только переменную-счётчик".into()); }
                self.expect(Token::Equal, "=")?;
                let update = self.expr(0)?;
                if self.ty(&update)? != Ty::Int { return Err("обновление счётчика for должно иметь тип i64".into()); }
                self.expect(Token::RParen, ")")?;
                let start = self.label_count;
                let increment = start + 1;
                let end = start + 2;
                self.label_count += 3;
                self.ir.push_str("SCOPE_BEGIN\n");
                self.scope_depth += 1;
                let initial = self.lower_expr(&initial)?;
                self.ir.push_str(&format!("LET_I\t{name}\t{initial}\nLABEL\tL{start}\n"));
                let condition = self.lower_expr(&condition)?;
                self.ir.push_str(&format!("JUMP_IF_FALSE\t{condition}\tL{end}\nSCOPE_BEGIN\n"));
                let loop_scope_depth = self.scope_depth;
                self.scope_depth += 1;
                self.loop_stack.push(LoopContext { continue_label: increment, break_label: end, scope_depth: loop_scope_depth });
                self.expect(Token::LBrace, "{")?;
                let loop_vars = self.vars.clone();
                let loop_mutable_vars = self.mutable_vars.clone();
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                self.expect(Token::RBrace, "}")?;
                self.loop_stack.pop();
                self.scope_depth -= 1;
                self.vars = loop_vars;
                self.mutable_vars = loop_mutable_vars;
                self.ir.push_str(&format!("SCOPE_END\nLABEL\tL{increment}\n"));
                let update = self.lower_expr(&update)?;
                self.ir.push_str(&format!("SET_I\t{name}\t{update}\nJUMP\tL{start}\nLABEL\tL{end}\nSCOPE_END\n"));
                self.scope_depth -= 1;
                self.vars = outer_vars;
                self.mutable_vars = outer_mutable_vars;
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
                self.ir.push_str(&format!("LABEL\tL{start}\n"));
                let condition_ir = self.lower_expr(&condition)?;
                self.ir.push_str(&format!("JUMP_IF_FALSE\t{condition_ir}\tL{end}\nSCOPE_BEGIN\n"));
                let loop_scope_depth = self.scope_depth;
                self.scope_depth += 1;
                self.loop_stack.push(LoopContext { continue_label: start, break_label: end, scope_depth: loop_scope_depth });
                self.expect(Token::LBrace, "{")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
                self.expect(Token::RBrace, "}")?;
                self.loop_stack.pop();
                self.scope_depth -= 1;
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
                if matches!(ty, Ty::Struct(_)) {
                    self.bind_struct_initializer(&name, is_mutable, &expr, false)?;
                } else {
                    let opcode = match ty { Ty::Int => "LET_I", Ty::F64 => "LET_F", Ty::Bool => "LET_B", Ty::Str => "LET_S", Ty::IntArray => "LET_A", Ty::Struct(_) => unreachable!() };
                    self.vars.insert(name.clone(), ty);
                    if is_mutable { self.mutable_vars.insert(name.clone()); }
                    let encoded = self.lower_expr(&expr)?;
                    self.ir.push_str(&format!("{opcode}\t{name}\t{encoded}\n"));
                }
            }
            "print" => {
                self.expect(Token::LParen, "(")?;
                let expr = self.expr(0)?;
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if self.in_task && contains_variable(&expr) {
                    return Err("spawn-блоки пока не захватывают переменные из внешнего кода".into());
                }
                let opcode = match self.ty(&expr)? { Ty::Int => "PRINT_I", Ty::F64 => "PRINT_F", Ty::Bool => "PRINT_B", Ty::Str => "PRINT_S", Ty::IntArray | Ty::Struct(_) => return Err("печать этого типа C+ пока не поддерживается".into()) };
                let encoded = self.lower_expr(&expr)?;
                self.ir.push_str(&format!("{opcode}\t{encoded}\n"));
            }
            "free" => {
                if self.in_task { return Err("free нельзя вызывать внутри spawn".into()); }
                self.expect(Token::LParen, "(")?;
                let value = self.expr(0)?;
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if self.ty(&value)? != Ty::IntArray { return Err("free ожидает массив, созданный через alloc_array".into()); }
                let encoded = self.lower_expr(&value)?;
                self.ir.push_str(&format!("FREE_ARRAY\t{encoded}\n"));
            }
            "return" => {
                if self.in_task { return Err("return внутри spawn-блока пока не поддерживается".into()); }
                self.saw_return = true;
                let expected = self.current_function.as_ref().and_then(|name| self.function_returns.get(name)).copied().flatten();
                if self.eat(Token::Semicolon) {
                    if expected.is_some() { return Err("функция с типом возврата должна использовать return value;".into()); }
                    self.ir.push_str("RETURN\n");
                } else {
                    if self.current_function.is_none() || expected.is_none() { return Err("return со значением допустим только в функции с -> type".into()); }
                    let value = self.expr(0)?;
                    self.expect(Token::Semicolon, ";")?;
                    let actual = self.ty(&value)?;
                    if Some(actual) != expected { return Err(format!("return функции ожидает {}, получен {:?}", encode_ty(expected.unwrap()), actual)); }
                    let encoded = self.lower_expr(&value)?;
                    let opcode = match actual { Ty::Int => "RETURN_I", Ty::F64 => "RETURN_F", Ty::Bool => "RETURN_B", Ty::Str => "RETURN_S", _ => return Err("функции пока возвращают только i64, f64, bool или str".into()) };
                    self.ir.push_str(&format!("{opcode}\t{encoded}\n"));
                    self.function_return_count += 1;
                }
            }
            _ if self.vars.contains_key(&keyword) => {
                if self.in_task { return Err("присваивание переменных внутри spawn пока не поддерживается".into()); }
                if !self.mutable_vars.contains(&keyword) { return Err(format!("нельзя изменять неизменяемую переменную {keyword}; объяви её через let mut")); }
                if self.eat(Token::Dot) {
                    let field = self.ident("имя поля struct")?;
                    let id = match self.vars.get(&keyword) { Some(Ty::Struct(id)) => *id, _ => return Err(format!("{keyword} не является struct")) };
                    let field_ty = self.struct_defs[id].1.iter().find(|(name, _)| name == &field).map(|(_, ty)| *ty)
                        .ok_or_else(|| format!("в struct {} нет поля {field}", self.struct_defs[id].0))?;
                    self.expect(Token::Equal, "=")?;
                    let value = self.expr(0)?;
                    self.expect(Token::Semicolon, ";")?;
                    if self.ty(&value)? != field_ty { return Err(format!("поле {keyword}.{field} получает значение неверного типа")); }
                    let opcode = match field_ty { Ty::Int => "SET_I", Ty::F64 => "SET_F", Ty::Bool => "SET_B", Ty::Str => "SET_S", Ty::IntArray => "SET_A", Ty::Struct(_) => return Err("вложенные struct пока не поддерживаются".into()) };
                    let encoded = self.lower_expr(&value)?;
                    self.ir.push_str(&format!("{opcode}\t{keyword}__{field}\t{encoded}\n"));
                    return Ok(());
                }
                if self.eat(Token::LBracket) {
                    if self.vars[&keyword] != Ty::IntArray { return Err(format!("{keyword} не является массивом")); }
                    let index = self.expr(0)?;
                    self.expect(Token::RBracket, "]")?;
                    if self.ty(&index)? != Ty::Int { return Err("индекс массива должен быть целым числом".into()); }
                    self.expect(Token::Equal, "=")?;
                    let value = self.expr(0)?;
                    self.expect(Token::Semicolon, ";")?;
                    if self.ty(&value)? != Ty::Int { return Err("массивы C+ содержат только целые числа".into()); }
                    let index_ir = self.lower_expr(&index)?;
                    let value_ir = self.lower_expr(&value)?;
                    self.ir.push_str(&format!("ARRAY_SET\t{keyword}\t{index_ir}\t{value_ir}\n"));
                    return Ok(());
                }
                self.expect(Token::Equal, "=")?;
                let expr = self.expr(0)?;
                self.expect(Token::Semicolon, ";")?;
                let actual = self.ty(&expr)?;
                let expected = self.vars[&keyword];
                if actual != expected { return Err(format!("нельзя присвоить {actual:?} переменной {keyword} типа {expected:?}")); }
                let opcode = match expected { Ty::Int => "SET_I", Ty::F64 => "SET_F", Ty::Bool => "SET_B", Ty::Str => "SET_S", Ty::IntArray => "SET_A", Ty::Struct(_) => return Err("присваивание struct целиком пока не поддерживается".into()) };
                let encoded = self.lower_expr(&expr)?;
                self.ir.push_str(&format!("{opcode}\t{keyword}\t{encoded}\n"));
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
            Token::Float(value) => Expr::Float(value),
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
            Token::LBracket => {
                let mut values = Vec::new();
                if *self.peek() != Token::RBracket {
                    loop {
                        values.push(self.expr(0)?);
                        if !self.eat(Token::Comma) { break; }
                    }
                }
                self.expect(Token::RBracket, "]")?;
                Expr::Array(values)
            }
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
                    if name == "alloc_array" {
                        if args.len() != 1 || self.ty(&args[0])? != Ty::Int { return Err("alloc_array ожидает одну длину типа i64".into()); }
                        Expr::AllocArray(Box::new(args.remove(0)))
                    } else if name == "array_len" {
                        if args.len() != 1 || self.ty(&args[0])? != Ty::IntArray { return Err("array_len ожидает один массив [i64]".into()); }
                        Expr::ArrayLength(Box::new(args.remove(0)))
                    } else if name == "joystick_x" || name == "joystick_y" || name == "joystick_active" {
                        if self.in_task { return Err(format!("{name} нельзя вызывать внутри spawn")); }
                        if args.len() != 1 { return Err(format!("{name} ожидает один строковый purpose/id")); }
                        let id = match args.pop().unwrap() { Expr::Str(value) => value, _ => return Err(format!("аргумент {name} должен быть строковым purpose/id")) };
                        if id.is_empty() || id.len() > 64 { return Err(format!("purpose/id {name} должен содержать 1–64 байта")); }
                        match name.as_str() {
                            "joystick_x" => Expr::JoystickX(id),
                            "joystick_y" => Expr::JoystickY(id),
                            _ => Expr::JoystickActive(id),
                        }
                    } else if name == "tick" {
                        if self.in_task { return Err("tick нельзя вызывать внутри spawn".into()); }
                        if !args.is_empty() { return Err("tick не принимает аргументы".into()); }
                        Expr::Button("__cplus_tick".into(), String::new())
                    } else if name == "button" {
                        if self.in_task { return Err("button нельзя вызывать внутри spawn".into()); }
                        if args.len() != 2 { return Err("button ожидает два строковых аргумента: id и подпись".into()); }
                        let mut args = args.into_iter();
                        let id = match args.next().unwrap() { Expr::Str(value) => value, _ => return Err("первый аргумент button должен быть строковым id".into()) };
                        let label = match args.next().unwrap() { Expr::Str(value) => value, _ => return Err("второй аргумент button должен быть строкой".into()) };
                        if id.is_empty() || id.len() > 128 || label.is_empty() || label.len() > 512 { return Err("id button: 1–128 байт, подпись: 1–512 байт".into()); }
                        if id.starts_with("__cplus_") { return Err("префикс id __cplus_ зарезервирован host-приложением".into()); }
                        Expr::Button(id, label)
                    } else { Expr::Call(name, args) }
                } else if self.eat(Token::LBracket) {
                    let index = self.expr(0)?;
                    self.expect(Token::RBracket, "]")?;
                    Expr::Index(name, Box::new(index))
                } else if self.eat(Token::Dot) {
                    let field = self.ident("имя поля struct")?;
                    Expr::Field(name, field)
                } else if self.struct_names.contains_key(&name) && self.eat(Token::LBrace) {
                    let mut fields = Vec::new();
                    if *self.peek() != Token::RBrace {
                        loop {
                            let field = self.ident("имя поля struct")?;
                            self.expect(Token::Colon, ":")?;
                            let value = self.expr(0)?;
                            fields.push((field, value));
                            if !self.eat(Token::Comma) { break; }
                        }
                    }
                    self.expect(Token::RBrace, "}")?;
                    Expr::StructInit(name, fields)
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
            Expr::Float(_) => Ok(Ty::F64),
            Expr::Array(values) => {
                for value in values { if self.ty(value)? != Ty::Int { return Err("массивы C+ пока содержат только целые числа".into()); } }
                Ok(Ty::IntArray)
            }
            Expr::StructInit(name, values) => {
                let id = *self.struct_names.get(name).ok_or_else(|| format!("неизвестный struct {name}"))?;
                let declared = &self.struct_defs[id].1;
                if values.len() != declared.len() { return Err(format!("{name} ожидает {} полей, получено {}", declared.len(), values.len())); }
                for (field, value) in values {
                    let expected = declared.iter().find(|(name, _)| name == field).map(|(_, ty)| *ty)
                        .ok_or_else(|| format!("в struct {name} нет поля {field}"))?;
                    if values.iter().filter(|(candidate, _)| candidate == field).count() != 1 { return Err(format!("поле {field} повторено в struct {name}")); }
                    if self.ty(value)? != expected { return Err(format!("поле {name}.{field} имеет неверный тип")); }
                }
                Ok(Ty::Struct(id))
            }
            Expr::Field(name, field) => {
                let id = match self.vars.get(name) { Some(Ty::Struct(id)) => *id, _ => return Err(format!("{name} не является struct")) };
                self.struct_defs[id].1.iter().find(|(field_name, _)| field_name == field).map(|(_, ty)| *ty)
                    .ok_or_else(|| format!("в struct {} нет поля {field}", self.struct_defs[id].0))
            }
            Expr::AllocArray(length) => { if self.ty(length)? == Ty::Int { Ok(Ty::IntArray) } else { Err("alloc_array принимает длину i64".into()) } }
            Expr::ArrayLength(array) => { if self.ty(array)? == Ty::IntArray { Ok(Ty::Int) } else { Err("array_len ожидает [i64]".into()) } }
            Expr::Index(name, index) => {
                if self.vars.get(name) != Some(&Ty::IntArray) { return Err(format!("{name} не является массивом чисел")); }
                if self.ty(index)? != Ty::Int { return Err("индекс массива должен быть целым числом".into()); }
                Ok(Ty::Int)
            }
            Expr::Bool(_) => Ok(Ty::Bool),
            Expr::Str(_) => Ok(Ty::Str),
            Expr::Var(name) => self.vars.get(name).copied().ok_or_else(|| format!("необъявленная переменная: {name}")),
            Expr::Button(_, _) | Expr::JoystickActive(_) => Ok(Ty::Bool),
            Expr::JoystickX(_) | Expr::JoystickY(_) => Ok(Ty::Int),
            Expr::Call(name, args) => {
                if let Some(params) = self.function_params.get(name) {
                    if args.len() != params.len() { return Err(format!("{name} ожидает {} аргументов, получено {}", params.len(), args.len())); }
                    for (argument, (param, expected)) in args.iter().zip(params) {
                        if self.ty(argument)? != *expected { return Err(format!("аргумент {param} функции {name}: ожидался {}, получен {:?}", encode_ty(*expected), self.ty(argument)?)); }
                    }
                    return self.function_returns.get(name).copied().flatten().ok_or_else(|| format!("void-функция {name} не возвращает значение"));
                }
                if let Some((module, expected, result)) = builtin_signature(name) {
                    if !self.std_modules.contains(module) { return Err(format!("{name} требует import \"{module}\";")); }
                    if args.len() != expected.len() { return Err(format!("{name} ожидает {} аргумент(а/ов), получено {}", expected.len(), args.len())); }
                    for (index, (argument, expected)) in args.iter().zip(expected.iter()).enumerate() {
                        let actual = self.ty(argument)?;
                        if actual != *expected { return Err(format!("аргумент {} функции {name}: ожидался {}, получен {}", index + 1, encode_ty(*expected), encode_ty(actual))); }
                    }
                    return Ok(result);
                }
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
                let actual = self.ty(value)?;
                if *op == "UNARY_NEG" && matches!(actual, Ty::Int | Ty::F64) { Ok(actual) }
                else if *op == "LOGICAL_NOT" && actual == Ty::Bool { Ok(Ty::Bool) }
                else { Err(format!("оператор {} не поддерживает тип {}", if *op == "UNARY_NEG" { "-" } else { "!" }, encode_ty(actual))) }
            }
            Expr::Binary(left, op, right) => {
                let left_type = self.ty(left)?;
                let right_type = self.ty(right)?;
                match op.as_str() {
                    "&&" | "||" if contains_ffi_call(left) || contains_ffi_call(right) => Err(format!("FFI-вызовы в логических выражениях пока запрещены до реализации short-circuit для {op}")),
                    "&&" | "||" if contains_button(left) || contains_button(right) => Err(format!("button нужно проверять отдельно в if для корректного события: {op}")),
                    "&&" | "||" if left_type == Ty::Bool && right_type == Ty::Bool => Ok(Ty::Bool),
                    "&&" | "||" => Err(format!("оператор {op} требует два значения bool")),
                    "==" | "!=" if left_type == right_type && left_type != Ty::IntArray && !matches!(left_type, Ty::Struct(_)) => Ok(Ty::Bool),
                    "==" | "!=" => Err(format!("оператор {op} сравнивает значения одного типа")),
                    "<" | "<=" | ">" | ">=" if left_type == right_type && matches!(left_type, Ty::Int | Ty::F64) => Ok(Ty::Bool),
                    "<" | "<=" | ">" | ">=" => Err(format!("оператор {op} требует два числа одного типа")),
                    "+" if left_type == Ty::Str && right_type == Ty::Str => Ok(Ty::Str),
                    "+" | "-" | "*" | "/" if left_type == right_type && matches!(left_type, Ty::Int | Ty::F64) => Ok(left_type),

                    _ => Err(format!("оператор {op} пока поддерживает только целые числа и конкатенацию строк через +")),
                }
            }
        }
    }
    fn ir_expr(&self, expr: &Expr) -> String {
        let mut tokens = Vec::new();
        Self::postfix(expr, &mut tokens);
        tokens.join(" ")
    }
    fn lower_expr(&mut self, expr: &Expr) -> Result<String, String> {
        match expr {
            Expr::Call(name, args) if self.function_names.contains(name) => {
                let return_type = self.function_returns.get(name).copied().flatten()
                    .ok_or_else(|| format!("void-функцию {name} нельзя использовать как выражение"))?;
                let mut encoded_args = Vec::with_capacity(args.len());
                for arg in args { encoded_args.push(self.lower_expr(arg)?); }
                let temp = format!("__cplus_call_{}", self.temp_count);
                self.temp_count += 1;
                if self.vars.contains_key(&temp) { return Err("конфликт временной переменной компилятора".into()); }
                self.vars.insert(temp.clone(), return_type);
                self.mutable_vars.insert(temp.clone());
                let (opcode, default) = match return_type {
                    Ty::Int => ("LET_I", "N0"), Ty::F64 => ("LET_F", "D0000000000000000"), Ty::Bool => ("LET_B", "Bfalse"), Ty::Str => ("LET_S", "S"),
                    _ => return Err("функции пока могут возвращать только i64, f64, bool или str".into()),
                };
                self.ir.push_str(&format!("{opcode}\t{temp}\t{default}\n"));
                let call_opcode = match return_type { Ty::Int => "CALL_RET_I", Ty::F64 => "CALL_RET_F", Ty::Bool => "CALL_RET_B", Ty::Str => "CALL_RET_S", _ => unreachable!() };
                self.ir.push_str(&format!("{call_opcode}\t{name}\t{temp}\t{}\n", encoded_args.join("\t")));
                Ok(format!("V{temp}"))
            }
            Expr::Call(name, args) => {
                let mut tokens = Vec::new();
                for arg in args { tokens.extend(self.lower_expr(arg)?.split_whitespace().map(str::to_owned)); }
                tokens.push(format!("C{name}:{}", args.len()));
                Ok(tokens.join(" "))
            }
            Expr::Binary(left, op, right) => Ok(format!("{} {} {op}", self.lower_expr(left)?, self.lower_expr(right)?)),
            Expr::Unary(op, value) => Ok(format!("{} {op}", self.lower_expr(value)?)),
            Expr::Array(values) => {
                let mut tokens = Vec::new();
                for value in values { tokens.extend(self.lower_expr(value)?.split_whitespace().map(str::to_owned)); }
                tokens.push(format!("A{}", values.len()));
                Ok(tokens.join(" "))
            }
            Expr::Index(name, index) => Ok(format!("{} IX{name}", self.lower_expr(index)?)),
            Expr::Field(name, field) => Ok(format!("V{}__{}", name, field)),
            Expr::AllocArray(length) => Ok(format!("{} ALLOC_ARRAY", self.lower_expr(length)?)),
            Expr::ArrayLength(array) => Ok(format!("{} ARRAY_LEN", self.lower_expr(array)?)),
            Expr::Unsafe(value) => self.lower_expr(value),
            Expr::StructInit(_, _) => Err("struct initializer должен использоваться при объявлении переменной".into()),
            _ => Ok(self.ir_expr(expr)),
        }
    }
    fn postfix(expr: &Expr, out: &mut Vec<String>) {
        match expr {
            Expr::Int(value) => out.push(format!("N{value}")),
            Expr::Float(value) => out.push(format!("D{:016x}", value.to_bits())),
            Expr::Array(values) => {
                for value in values { Self::postfix(value, out); }
                out.push(format!("A{}", values.len()));
            }
            Expr::Index(name, index) => { Self::postfix(index, out); out.push(format!("IX{name}")); }
            Expr::Field(name, field) => out.push(format!("V{name}__{field}")),
            Expr::AllocArray(length) => { Self::postfix(length, out); out.push("ALLOC_ARRAY".into()); }
            Expr::ArrayLength(array) => { Self::postfix(array, out); out.push("ARRAY_LEN".into()); }
            Expr::StructInit(_, _) => unreachable!("struct initializers are lowered by let"),
            Expr::Bool(value) => out.push(if *value { "Btrue".into() } else { "Bfalse".into() }),
            Expr::Str(value) => out.push(format!("S{}", hex(value.as_bytes()))),
            Expr::Var(name) => out.push(format!("V{name}")),
            Expr::Call(name, args) => {
                for argument in args { Self::postfix(argument, out); }
                out.push(format!("C{name}:{}", args.len()));
            }
            Expr::Button(id, label) => out.push(format!("Q{}:{}", hex(id.as_bytes()), hex(label.as_bytes()))),
            Expr::JoystickX(id) => out.push(format!("JX{}", hex(id.as_bytes()))),
            Expr::JoystickY(id) => out.push(format!("JY{}", hex(id.as_bytes()))),
            Expr::JoystickActive(id) => out.push(format!("JA{}", hex(id.as_bytes()))),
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
        Expr::Index(_, index) | Expr::AllocArray(index) | Expr::ArrayLength(index) => contains_variable(index),
        Expr::Field(_, _) => true,
        Expr::StructInit(_, fields) => fields.iter().any(|(_, value)| contains_variable(value)),
        Expr::Array(values) => values.iter().any(contains_variable),
        Expr::Unary(_, value) => contains_variable(value),
        Expr::Call(_, args) => args.iter().any(contains_variable),
        Expr::Button(_, _) | Expr::JoystickX(_) | Expr::JoystickY(_) | Expr::JoystickActive(_) => false,
        Expr::Unsafe(value) => contains_variable(value),
        Expr::Binary(left, _, right) => contains_variable(left) || contains_variable(right),
        Expr::Int(_) | Expr::Float(_) | Expr::Bool(_) | Expr::Str(_) => false,
    }
}
fn contains_ffi_call(expr: &Expr) -> bool {
    match expr {
        Expr::Call(_, _) => true,
        Expr::Button(_, _) | Expr::JoystickX(_) | Expr::JoystickY(_) | Expr::JoystickActive(_) => false,
        Expr::Unary(_, value) | Expr::Unsafe(value) => contains_ffi_call(value),
        Expr::Binary(left, _, right) => contains_ffi_call(left) || contains_ffi_call(right),
        Expr::Array(values) => values.iter().any(contains_ffi_call),
        Expr::Index(_, index) | Expr::AllocArray(index) | Expr::ArrayLength(index) => contains_ffi_call(index),
        Expr::StructInit(_, fields) => fields.iter().any(|(_, value)| contains_ffi_call(value)),
        Expr::Field(_, _) | Expr::Int(_) | Expr::Float(_) | Expr::Bool(_) | Expr::Str(_) | Expr::Var(_) => false,
    }
}
fn contains_button(expr: &Expr) -> bool {
    match expr {
        Expr::Button(_, _) | Expr::JoystickX(_) | Expr::JoystickY(_) | Expr::JoystickActive(_) => true,
        Expr::Call(_, args) => args.iter().any(contains_button),
        Expr::Unary(_, value) | Expr::Unsafe(value) => contains_button(value),
        Expr::Binary(left, _, right) => contains_button(left) || contains_button(right),
        Expr::Array(values) => values.iter().any(contains_button),
        Expr::Index(_, index) | Expr::AllocArray(index) | Expr::ArrayLength(index) => contains_button(index),
        Expr::StructInit(_, fields) => fields.iter().any(|(_, value)| contains_button(value)),
        Expr::Field(_, _) | Expr::Int(_) | Expr::Float(_) | Expr::Bool(_) | Expr::Str(_) | Expr::Var(_) => false,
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
    let mut standard_modules = HashSet::new();
    let mut source = String::with_capacity(src.len());
    for line in src.lines() {
        match parse_import_line(line)? {
            Some(module @ ("fs" | "json" | "math" | "time")) => { standard_modules.insert(module.to_owned()); }
            Some(module) => return Err(format!("неизвестный стандартный модуль {module}; файловые include нужно загружать как проектный файл")),
            None => { source.push_str(line); source.push('\n'); }
        }
    }
    let tokens = lex(&source)?;
    Parser { tokens, pos: 0, std_modules: standard_modules, loop_stack: Vec::new(), scope_depth: 0, vars: HashMap::new(),  mutable_vars: std::collections::HashSet::new(), ffi_functions: HashMap::new(), function_names: HashSet::new(), function_params: HashMap::new(), function_returns: HashMap::new(), struct_names: HashMap::new(), struct_defs: Vec::new(), current_function: None, function_return_count: 0, temp_count: 0, unsafe_depth: 0, ir: "CPLUS_IR_V1\n".into(), task_count: 0, in_task: false, saw_return: false, expression_depth: 0, game_count: 0, label_count: 0, pixel_rect_count: 0, box3d_count: 0 }.parse()
}

const MAX_PROJECT_SOURCE_BYTES: usize = 16 * 1024 * 1024;
const MAX_PROJECT_MODULES: usize = 64;

fn parse_import_line(line: &str) -> Result<Option<&str>, String> {
    let trimmed = line.trim();
    let (_keyword, rest) = if let Some(rest) = trimmed.strip_prefix("import") {
        ("import", rest)
    } else if let Some(rest) = trimmed.strip_prefix("imp") {
        ("imp", rest)
    } else { return Ok(None); };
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
            Some(import @ ("json" | "fs" | "math" | "time")) => {
                body.push_str("import \"");
                body.push_str(import);
                body.push_str("\";\n");
            }
            Some(import) => {
                let relative = Path::new(import);
                if import.contains('\\') || import.contains(':') || relative.is_absolute() || relative.components().any(|part| matches!(part, std::path::Component::ParentDir | std::path::Component::RootDir | std::path::Component::Prefix(_))) {
                    return Err(format!("путь import должен оставаться внутри проекта: {import}"));
                }
                let imported_path = match import {
                    "aabb" => project_root.join("include/aabb.hp"),
                    "box2d" => project_root.join("include/box2d.hp"),
                    "box3d" => project_root.join("include/box3d.hp"),
                    _ if import.starts_with("include/") => project_root.join(relative),
                    _ => canonical.parent().unwrap_or(project_root).join(relative),
                };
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
    let mut project_root = root_file.parent().ok_or_else(|| "не удалось определить корень проекта".to_owned())?.to_path_buf();
    for ancestor in root_file.ancestors().skip(1) {
        if ancestor.join("main.cp").is_file() && ancestor.join("include").is_dir() { project_root = ancestor.to_path_buf(); break; }
    }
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
    use super::{compile, load_project_source, run_source, run_source_with_event};
    use std::{fs, path::Path, time::{SystemTime, UNIX_EPOCH}};

    #[test]
    fn functions_return_values_and_mutate_shared_heap_arrays() {
        let source = r#"
            struct Player { hp: i64, alive: bool };
            fn plus_one(value: i64) -> i64 { return value + 1; }
            fn increment(values: [i64]) { values[0] = values[0] + 1; }
            fn main() {
                let mut player = Player { hp: plus_one(40), alive: true };
                print(player.hp);
                player.hp = plus_one(player.hp);
                print(player.hp);
                let mut values = alloc_array(2);
                values[0] = 7;
                increment(values);
                print(values[0]);
                print(array_len(values));
                free(values);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "41\n42\n8\n2\n");
    }

    #[test]
    fn manual_memory_example_runs() {
        assert_eq!(run_source(include_str!("../examples/manual_memory.cp")).unwrap(), "43\n7\n3\n");
    }

    #[test]
    fn json_and_filesystem_standard_modules_work() {
        let path = std::env::temp_dir().join(format!("cplus-json-fs-{}-{}.json", std::process::id(), SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_nanos()));
        let path = path.to_string_lossy().replace('\\', "/");
        let source = include_str!("../examples/json_fs.cp").replace("player-save.json", &path);
        assert_eq!(run_source(&source).unwrap(), "Ada\n42\ntrue\ntrue\n");
        fs::remove_file(path).unwrap();
    }

    #[test]
    fn standard_library_calls_require_their_module_import() {
        let error = run_source(r#"fn main() { let exists = file_exists("missing"); }"#).unwrap_err();
        assert!(error.contains("требует import \"fs\""), "{error}");
    }

    #[test]
    fn for_break_and_continue_keep_loop_scopes_balanced() {
        let source = r#"
            fn main() {
                let mut sum = 0;
                for (let mut i = 0; i < 10; i = i + 1) {
                    if (i == 2) { continue; }
                    if (i == 7) { break; }
                    sum = sum + i;
                }
                print(sum);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "19\n");
    }

    #[test]
    fn f64_math_and_time_modules_work_in_the_interpreter() {
        let output = run_source(include_str!("../examples/float_math.cp")).unwrap();
        let lines: Vec<&str> = output.lines().collect();
        assert_eq!(&lines[..3], &["3", "0", "1"]);
        assert!((lines[3].parse::<f64>().unwrap() - std::f64::consts::FRAC_PI_4).abs() < 1e-12);
        assert_eq!(&lines[4..], &["true", "true", "true"]);
    }

    #[test]
    fn aabb_examples_import_helpers_and_stop_at_walls() {
        let source_2d = load_project_source(Path::new("examples/aabb_2d.cp")).unwrap();
        let output_2d = run_source(&source_2d).unwrap();
        assert!(output_2d.starts_with("2\n4\nclear\n"));
        assert!(output_2d.contains("PIXEL_RECT\t2\t4\t2\t2\t00ff00"), "{output_2d:?}");

        let source_3d = load_project_source(Path::new("examples/aabb_3d.cp")).unwrap();
        let output_3d = run_source(&source_3d).unwrap();
        assert!(output_3d.starts_with("3\n6\n5\nfalse\n"));
        assert!(output_3d.contains("SCENE3D\t16\t16\t16"));
        assert!(output_3d.contains("BOX3D\t3\t6\t5\t2\t2\t2\t00ff00"));
    }

    #[test]
    fn physics_imports_expose_the_native_box_engines() {
        let box2d_source = load_project_source(Path::new("examples/box2d_physics.cp")).unwrap();
        let box2d_ir = compile(&box2d_source).unwrap();
        assert!(box2d_ir.contains("FFI_DECL\tcp_box2d_world_create\ti64,i64\t63706c75735f70687973696373\n"));
        assert!(box2d_ir.contains("CALL_RET_I\tbox2d_world_create"));

        let box3d_source = load_project_source(Path::new("examples/box3d_physics.cp")).unwrap();
        let box3d_ir = compile(&box3d_source).unwrap();
        assert!(box3d_ir.contains("FFI_DECL\tcp_box3d_world_create\ti64,i64,i64\t63706c75735f70687973696373\n"));
    }

    #[test]
    fn heap_arrays_detect_double_free_and_use_after_free() {
        let double_free = "fn main() { let mut values = alloc_array(1); free(values); free(values); }";
        assert!(run_source(double_free).unwrap_err().contains("двойное освобождение"));
        let use_after_free = "fn main() { let mut values = alloc_array(1); free(values); print(values[0]); }";
        assert!(run_source(use_after_free).unwrap_err().contains("освобождённому массиву"));
        let freeing_literal = "fn main() { free([1]); }";
        assert!(run_source(freeing_literal).unwrap_err().contains("только массив, созданный через alloc_array"));
        let negative_size = "fn main() { let values = alloc_array(-1); }";
        assert!(run_source(negative_size).unwrap_err().contains("длина должна быть в диапазоне"));
    }

    #[test]
    fn no_argument_functions_share_global_integer_arrays() {
        let source = r#"
            let mut snake_x = [20, 19, 18];
            fn init_game() { snake_x[0] = 21; }
            fn update() { snake_x[0] = snake_x[0] + 1; print(snake_x[0]); }
            fn main() { init_game(); update(); print(snake_x[2]); }
        "#;
        assert_eq!(run_source(source).unwrap(), "22\n18\n");
    }

    #[test]
    fn integer_parameters_bind_arguments_and_restore_shadowed_values() {
        let source = r#"
            fn bump(amount: i64) { print(amount + 1); }
            fn main() { let value = 7; bump(value); print(value); }
        "#;
        assert_eq!(run_source(source).unwrap(), "8\n7\n");
    }

    #[test]
    fn array_arguments_are_copied_into_typed_function_parameters() {
        let source = r#"
            fn show(values: [i64]) { print(values[0]); print(values[1]); }
            fn main() {
                let mut points = [10, 20];
                show(points);
                points[0] = 99;
                print(points[0]);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "10\n20\n99\n");
    }

    #[test]
    fn function_parameters_reject_mismatched_array_and_scalar_types() {
        let wrong_array = "fn show(values: [i64]) { print(values[0]); } fn main() { show(1); }";
        assert!(compile(wrong_array).unwrap_err().contains("ожидался i64[]"));
        let wrong_scalar = "fn show(value: i64) { print(value); } fn main() { show([1, 2]); }";
        assert!(compile(wrong_scalar).unwrap_err().contains("получен i64[]"));
    }

    #[test]
    fn joystick_command_accepts_position_size_and_purpose() {
        let output = run_source(r#"fn main() { Joystick(120, 240, 96, "move"); }"#).unwrap();
        assert!(output.contains("\u{1e}JOYSTICK\t120\t240\t96\t6d6f7665\n"));
        assert!(super::runtime::run_source_with_event(r#"fn main() { Joystick(120, 240, 12, "move"); }"#, None).unwrap_err().contains("Size — 24..512 dp"));
    }

    #[test]
    fn capsule_shooter_example_compiles_and_emits_two_joysticks() {
        let output = run_source(include_str!("../examples/capsule_shooter.cp")).unwrap();
        assert!(output.contains("\u{1e}SCENE3D\t18\t2\t12\n"));
        assert!(output.contains("\u{1e}JOYSTICK\t160\t600\t112\t6d6f7665\n"));
        assert!(output.contains("\u{1e}JOYSTICK\t840\t600\t112\t61696d\n"));
    }

    #[test]
    fn scene3d_and_box3d_emit_validated_volume_commands() {
        let source = "fn main() { scene3d(4, 4, 4); box3d(1, 2, 3, 1, 1, 1, 0xffcc00); }";
        let output = run_source(source).unwrap();
        assert!(output.contains("\u{1e}SCENE3D\t4\t4\t4\n"));
        assert!(output.contains("\u{1e}BOX3D\t1\t2\t3\t1\t1\t1\tffcc00\n"));
        let outside = "fn main() { scene3d(2, 2, 2); box3d(1, 1, 1, 2, 1, 1, 0xffffff); }";
        assert!(run_source(outside).unwrap_err().contains("целиком находиться внутри"));
        let no_scene = "fn main() { box3d(0, 0, 0, 1, 1, 1, 0xffffff); }";
        assert!(run_source(no_scene).unwrap_err().contains("предварительного scene3d"));
    }

    #[test]
    fn camera3d_emits_a_bounded_first_person_view() {
        let output = run_source("fn main() { scene3d(8, 4, 8); camera3d(3, 2, 5, 90); }").unwrap();
        assert!(output.contains("\x1eCAMERA3D\t3\t2\t5\t90\n"));
        let outside = run_source("fn main() { scene3d(4, 4, 4); camera3d(5, 2, 2, 0); }").unwrap_err();
        assert!(outside.contains("позиция должна находиться внутри сцены"));
    }

    #[test]
    fn mini_fps_example_runs_with_scene_camera_and_controls() {
        let output = run_source(include_str!("../examples/capsule_shooter.cp")).unwrap();
        assert!(output.contains("\x1eSCENE3D\t16\t5\t16\n"));
        assert!(output.contains("\x1eCAMERA3D\t3\t2\t3\t0\n"));
        assert!(output.contains("\x1eJOYSTICK\t150\t790\t112\t6d6f7665\n"));
        assert!(output.contains("\x1eBUTTON\t6a756d70\t4a554d50\n"));
        assert!(output.contains("\x1eBUTTON\t66697265\t46495245\n"));
    }

    #[test]
    fn tick_is_a_hidden_host_event_and_snake_3d_emits_a_scene() {
        let source = "fn main() { if (tick()) { print(1); } scene3d(3, 4, 5); box3d(0, 0, 0, 1, 1, 1, 0xff00ff); }";
        let initial = run_source_with_event(source, None).unwrap();
        assert!(!initial.contains("__cplus_tick"));
        assert!(initial.contains("\x1eSCENE3D\t3\t4\t5\n"));
        let stepped = run_source_with_event(source, Some("__cplus_tick")).unwrap();
        assert!(stepped.contains("1\n"));
    }

    #[test]
    fn pixel_rect_emits_a_bounded_native_draw_command() {
        let source = "fn main() { pixel_rect(8, 12, 4, 6, 0xff22aa); }";
        let output = run_source(source).unwrap();
        assert!(output.contains("\u{1e}PIXEL_RECT\t8\t12\t4\t6\tff22aa\n"));
        let one_pixel = run_source("fn main() { pixel(1, 2, 0); }").unwrap();
        assert!(one_pixel.contains("\u{1e}PIXEL_RECT\t1\t2\t1\t1\t000000\n"));
        let invalid = "fn main() { pixel_rect(0, 0, 2, 2, 0x1000000); }";
        assert!(run_source(invalid).unwrap_err().contains("цвет pixel_rect"));
        let oversized = "fn main() { pixel_rect(0, 0, 4096, 4096, 0); }";
        assert!(run_source(oversized).unwrap_err().contains("пиксельный холст превышает"));
        let wrong_type = "fn main() { pixel_rect(0, 0, 2, 2, true); }";
        assert!(compile(wrong_type).unwrap_err().contains("целые координаты"));
    }

    #[test]
    fn hexadecimal_literals_work_in_array_initializers_and_coordinate_arithmetic() {
        let source = r#"
            let mut points = [0x10, 0X20];
            fn main() {
                points[0] = points[0] + 0x10;
                print(points[0]);
                print(points[1] + 0x0a);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "32\n42\n");
    }

    #[test]
    fn new_year_intrinsics_require_the_library_import() {
        let source = "fn main() { tree_draw(); }";
        assert!(compile(source).unwrap_err().contains("требует import \"include/new_year.hp\""));
    }

    #[test]
    fn new_year_demo_emits_native_tree_and_snow_protocol_commands() {
        let source = load_project_source(Path::new("test/new_year_demo.cp")).unwrap();
        let output = run_source(&source).unwrap();
        assert!(output.contains("\u{1e}TREE_POS\t90\t100\n"));
        assert!(output.contains("\u{1e}TREE_SIZE\t220\t360\n"));
        assert!(output.contains("\u{1e}TREE_TIERS\t4\n"));
        assert!(output.contains("\u{1e}TREE_STYLE\ttrue\ttrue\n"));
        assert!(output.contains("\u{1e}TREE_LIGHTS\t24\tblink\n"));
        assert!(output.contains("\u{1e}TREE_DRAW\n"));
        assert!(output.contains("\u{1e}SNOW_CONFIG\t72\t90\n"));
        assert!(output.contains("\u{1e}SNOW_DRAW\n"));
    }

    #[test]
    fn array_access_checks_bounds_and_mutability() {
        let out_of_bounds = "let mut values = [1, 2]; fn main() { print(values[2]); }";
        assert!(run_source(out_of_bounds).unwrap_err().contains("вне массива values"));

        let immutable = "let values = [1, 2]; fn main() { values[0] = 3; }";
        assert!(compile(immutable).unwrap_err().contains("нельзя изменять неизменяемую переменную values"));
    }

    #[test]
    fn return_exits_only_the_current_function_and_unwinds_local_scopes() {
        let source = r#"
            fn maybe(value: i64) {
                if (value > 0) {
                    let local = 99;
                    print(local);
                    return;
                }
                print(0);
            }
            fn main() {
                let value = 7;
                maybe(1);
                print(value);
                maybe(0);
                print(42);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "99\n7\n0\n42\n");
    }

    #[test]
    fn multiple_calls_to_branching_function_get_independent_labels() {
        let source = r#"
            fn show(value: i64) {
                if (value > 0) { print(value); } else { print(0); }
            }
            fn main() { show(1); show(2); }
        "#;
        assert_eq!(run_source(source).unwrap(), "1\n2\n");
    }

    #[test]
    fn expands_nested_project_imports_and_rejects_cycles() {
        let unique = SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_nanos();
        let root = std::env::temp_dir().join(format!("cplus-import-test-{}-{unique}", std::process::id()));
        fs::create_dir_all(root.join("include")).unwrap();
        fs::write(root.join("main.cp"), "imp \"include/api.hp\";\nfn main() { print(42); }\n").unwrap();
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
