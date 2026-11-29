use std::{collections::{HashMap, HashSet}, fs, path::{Path, PathBuf}};

#[path = "lexer.rs"]
mod lexer;
use lexer::{lex, Token};
#[path = "runtime.rs"]
mod runtime;
pub use runtime::{run_source, run_source_with_event};


#[derive(Clone, Copy, Debug, PartialEq)]
enum Ty { Int, Bool, Str, IntArray }
fn encode_ty(ty: Ty) -> &'static str { match ty { Ty::Int => "i64", Ty::Bool => "bool", Ty::Str => "str", Ty::IntArray => "i64[]" } }
fn parse_ty_tokens(tokens: &[Token], cursor: &mut usize) -> Option<Ty> {
    if let Some(Token::Ident(name)) = tokens.get(*cursor) {
        *cursor += 1;
        return match name.as_str() { "i64" | "int" => Some(Ty::Int), "bool" => Some(Ty::Bool), "str" => Some(Ty::Str), _ => None };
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
enum Expr { Int(i64), Bool(bool), Str(String), Array(Vec<Expr>), Var(String), Index(String, Box<Expr>), Call(String, Vec<Expr>), Button(String, String), JoystickX(String), JoystickY(String), JoystickActive(String), Unsafe(Box<Expr>), Unary(&'static str, Box<Expr>), Binary(Box<Expr>, String, Box<Expr>) }
struct Parser { tokens: Vec<Token>, pos: usize, vars: HashMap<String, Ty>, mutable_vars: std::collections::HashSet<String>, ffi_functions: HashMap<String, FfiFunction>, function_names: HashSet<String>, function_params: HashMap<String, Vec<(String, Ty)>>, unsafe_depth: usize, ir: String, task_count: usize, in_task: bool, saw_return: bool, expression_depth: usize, game_count: usize, label_count: usize, pixel_rect_count: usize, box3d_count: usize }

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
        let mut index = self.pos;
        while index + 2 < self.tokens.len() {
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
                if name != "main" { self.function_names.insert(name.clone()); self.function_params.insert(name, params); }
                index = cursor + 1;
            } else { index += 1; }
        }
        let mut saw_main = false;
        while *self.peek() != Token::Eof {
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
                let opcode = match ty { Ty::Int => "GLOBAL_I", Ty::Bool => "GLOBAL_B", Ty::Str => "GLOBAL_S", Ty::IntArray => "GLOBAL_A" };
                self.vars.insert(name.clone(), ty);
                if is_mutable { self.mutable_vars.insert(name.clone()); }
                self.ir.push_str(&format!("{opcode}\t{name}\t{}\n", self.ir_expr(&expr)));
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
                    match self.ident("тип параметра i64, bool или str")?.as_str() { "i64" | "int" => Ty::Int, "bool" => Ty::Bool, "str" => Ty::Str, other => return Err(format!("неподдерживаемый тип параметра {other}")) }
                };
                if params.iter().any(|(existing, _)| existing == &param) { return Err(format!("параметр {param} объявлен повторно")); }
                params.push((param, ty));
                if !self.eat(Token::Comma) { break; }
            }
            self.expect(Token::RParen, ")")?;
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
                let parsed = params.iter().map(|(param, ty)| format!("{param}:{}", encode_ty(*ty))).collect::<Vec<_>>().join(",");
                self.ir.push_str(&format!("FUNC_BEGIN\t{name}\t{parsed}\n"));
            }
            let saved_vars = self.vars.clone();
            let saved_mutable = self.mutable_vars.clone();
            for (param, ty) in &params {
                if self.vars.contains_key(param) { return Err(format!("параметр {param} конфликтует с глобальной переменной")); }
                self.vars.insert(param.clone(), *ty);
            }
            while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
            self.expect(Token::RBrace, "}")?;
            self.vars = saved_vars;
            self.mutable_vars = saved_mutable;
            if name == "main" {
                self.ir.push_str("MAIN_END\n");
            } else {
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
                let encoded = args.iter().map(|argument| self.ir_expr(argument)).collect::<Vec<_>>().join("\t");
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
                    encoded.push(self.ir_expr(arg));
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
                let encoded: Vec<String> = args[..3].iter().map(|arg| self.ir_expr(arg)).collect();
                self.ir.push_str(&format!("UI_JOYSTICK\t{}\t{}\t{}\t{}\n", encoded[0], encoded[1], encoded[2], hex(purpose.as_bytes())));
            }
            "scene3d" | "box3d" => {
                if self.in_task { return Err(format!("{keyword} нельзя вызывать внутри spawn")); }
                let is_scene = keyword == "scene3d";
                let arg_count = if is_scene { 3 } else { 7 };
                self.expect(Token::LParen, "(")?;
                let mut args = Vec::with_capacity(arg_count);
                for index in 0..arg_count {
                    if index > 0 { self.expect(Token::Comma, ",")?; }
                    let arg = self.expr(0)?;
                    if self.ty(&arg)? != Ty::Int { return Err(format!("{keyword} принимает только целые значения")); }
                    args.push(self.ir_expr(&arg));
                }
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if is_scene { self.ir.push_str(&format!("UI_SCENE3D\t{}\n", args.join("\t"))); }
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
                    args.push(self.ir_expr(&arg));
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
                let opcode = match ty { Ty::Int => "LET_I", Ty::Bool => "LET_B", Ty::Str => "LET_S", Ty::IntArray => "LET_A" };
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
                let opcode = match self.ty(&expr)? { Ty::Int => "PRINT_I", Ty::Bool => "PRINT_B", Ty::Str => "PRINT_S", Ty::IntArray => return Err("печать массивов C+ пока не поддерживается".into()) };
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
                if self.eat(Token::LBracket) {
                    if self.vars[&keyword] != Ty::IntArray { return Err(format!("{keyword} не является массивом")); }
                    let index = self.expr(0)?;
                    self.expect(Token::RBracket, "]")?;
                    if self.ty(&index)? != Ty::Int { return Err("индекс массива должен быть целым числом".into()); }
                    self.expect(Token::Equal, "=")?;
                    let value = self.expr(0)?;
                    self.expect(Token::Semicolon, ";")?;
                    if self.ty(&value)? != Ty::Int { return Err("массивы C+ содержат только целые числа".into()); }
                    self.ir.push_str(&format!("ARRAY_SET\t{keyword}\t{}\t{}\n", self.ir_expr(&index), self.ir_expr(&value)));
                    return Ok(());
                }
                self.expect(Token::Equal, "=")?;
                let expr = self.expr(0)?;
                self.expect(Token::Semicolon, ";")?;
                let actual = self.ty(&expr)?;
                let expected = self.vars[&keyword];
                if actual != expected { return Err(format!("нельзя присвоить {actual:?} переменной {keyword} типа {expected:?}")); }
                let opcode = match expected { Ty::Int => "SET_I", Ty::Bool => "SET_B", Ty::Str => "SET_S", Ty::IntArray => "SET_A" };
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
                    if name == "joystick_x" || name == "joystick_y" || name == "joystick_active" {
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
            Expr::Array(values) => {
                for value in values { if self.ty(value)? != Ty::Int { return Err("массивы C+ пока содержат только целые числа".into()); } }
                Ok(Ty::IntArray)
            }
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
                    "==" | "!=" if left_type == right_type && left_type != Ty::IntArray => Ok(Ty::Bool),
                    "==" | "!=" => Err(format!("оператор {op} сравнивает значения одного типа")),
                    "<" | "<=" | ">" | ">=" if left_type == Ty::Int && right_type == Ty::Int => Ok(Ty::Bool),
                    "<" | "<=" | ">" | ">=" => Err(format!("оператор {op} требует целые числа")),
                    "+" if left_type == Ty::Str && right_type == Ty::Str => Ok(Ty::Str),
                    "+" | "-" | "*" | "/" if left_type == Ty::Int && right_type == Ty::Int => Ok(Ty::Int),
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
    fn postfix(expr: &Expr, out: &mut Vec<String>) {
        match expr {
            Expr::Int(value) => out.push(format!("N{value}")),
            Expr::Array(values) => {
                for value in values { Self::postfix(value, out); }
                out.push(format!("A{}", values.len()));
            }
            Expr::Index(name, index) => { Self::postfix(index, out); out.push(format!("IX{name}")); }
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
        Expr::Index(_, index) => contains_variable(index),
        Expr::Array(values) => values.iter().any(contains_variable),
        Expr::Unary(_, value) => contains_variable(value),
        Expr::Call(_, args) => args.iter().any(contains_variable),
        Expr::Button(_, _) | Expr::JoystickX(_) | Expr::JoystickY(_) | Expr::JoystickActive(_) => false,
        Expr::Unsafe(value) => contains_variable(value),
        Expr::Binary(left, _, right) => contains_variable(left) || contains_variable(right),
        Expr::Int(_) | Expr::Bool(_) | Expr::Str(_) => false,
    }
}
fn contains_ffi_call(expr: &Expr) -> bool {
    match expr {
        Expr::Call(_, _) => true,
        Expr::Button(_, _) | Expr::JoystickX(_) | Expr::JoystickY(_) | Expr::JoystickActive(_) => false,
        Expr::Unary(_, value) | Expr::Unsafe(value) => contains_ffi_call(value),
        Expr::Binary(left, _, right) => contains_ffi_call(left) || contains_ffi_call(right),
        Expr::Array(values) => values.iter().any(contains_ffi_call),
        Expr::Index(_, index) => contains_ffi_call(index),
        Expr::Int(_) | Expr::Bool(_) | Expr::Str(_) | Expr::Var(_) => false,
    }
}
fn contains_button(expr: &Expr) -> bool {
    match expr {
        Expr::Button(_, _) | Expr::JoystickX(_) | Expr::JoystickY(_) | Expr::JoystickActive(_) => true,
        Expr::Call(_, args) => args.iter().any(contains_button),
        Expr::Unary(_, value) | Expr::Unsafe(value) => contains_button(value),
        Expr::Binary(left, _, right) => contains_button(left) || contains_button(right),
        Expr::Array(values) => values.iter().any(contains_button),
        Expr::Index(_, index) => contains_button(index),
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
    Parser { tokens, pos: 0, vars: HashMap::new(), mutable_vars: std::collections::HashSet::new(), ffi_functions: HashMap::new(), function_names: HashSet::new(), function_params: HashMap::new(), unsafe_depth: 0, ir: "CPLUS_IR_V1\n".into(), task_count: 0, in_task: false, saw_return: false, expression_depth: 0, game_count: 0, label_count: 0, pixel_rect_count: 0, box3d_count: 0 }.parse()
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
                let imported_path = if import.starts_with("include/") { project_root.join(relative) }
                    else { canonical.parent().unwrap_or(project_root).join(relative) };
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
        assert!(output.contains("\u{1e}JOYSTICK\t160\t720\t112\t6d6f7665\n"));
        assert!(output.contains("\u{1e}JOYSTICK\t840\t720\t112\t61696d\n"));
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
