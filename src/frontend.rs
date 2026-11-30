use std::{collections::{HashMap, HashSet}, fs, path::{Path, PathBuf}};

#[path = "lexer.rs"]
mod lexer;
use lexer::{lex_with_spans, Span, Token};
#[path = "stage1_lexer.rs"]
mod stage1_lexer;
#[path = "stage1_parser.rs"]
mod stage1_parser;
use stage1_parser::{StatementForm, StatementTail};
#[path = "stage1_declarations.rs"]
mod stage1_declarations;
#[path = "runtime.rs"]
mod runtime;
#[path = "json.rs"]
mod json;
#[allow(unused_imports)]
pub use runtime::{run_source, run_source_checked, run_source_with_event};
#[allow(unused_imports)]
pub(crate) use runtime::run_compiled;


#[derive(Clone, Copy, Debug, PartialEq)]
enum Ty { Int, F64, Bool, Str, IntArray, Struct(usize), Enum(usize) }

fn builtin_signature(name: &str) -> Option<(&'static str, Vec<Ty>, Ty)> {
    use Ty::{Bool, F64, Int, IntArray, Str};
    let signature = match name {
        "read_file" => ("fs", vec![Str], Str),
        "argument_into" => ("process", vec![Int, IntArray], Int),
        "source_parent_length" => ("fs", vec![IntArray, Int], Int),
        "read_project_into" => ("fs", vec![IntArray, Int, IntArray, Int, IntArray, Int], Int),
        "read_source_into" => ("fs", vec![IntArray, Int, IntArray, Int], Int),
        "read_bytes_into" => ("fs", vec![Str, IntArray], Int),
        "write_bytes" => ("fs", vec![Str, IntArray, Int], Bool),
        "unicode_class" => ("text", vec![Int], Int),
        "text_byte_len" => ("text", vec![Str], Int),
        "text_copy_bytes" => ("text", vec![IntArray, Int, Str], Int),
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
fn encode_ty(ty: Ty) -> &'static str { match ty { Ty::Int => "i64", Ty::F64 => "f64", Ty::Bool => "bool", Ty::Str => "str", Ty::IntArray => "i64[]", Ty::Struct(_) => "struct", Ty::Enum(_) => "enum" } }
fn ir_param_ty(ty: Ty) -> &'static str { match ty { Ty::Int | Ty::Enum(_) => "i64", Ty::F64 => "f64", Ty::Bool => "bool", Ty::Str => "str", Ty::IntArray => "i64[]", Ty::Struct(_) => "struct" } }
fn default_ir_for_ty(ty: Ty) -> Result<&'static str, String> {
    match ty {
        Ty::Int | Ty::Enum(_) => Ok("N0"),
        Ty::F64 => Ok("D0000000000000000"),
        Ty::Bool => Ok("Bfalse"),
        Ty::Str => Ok("S"),
        Ty::IntArray => Ok("A0"),
        Ty::Struct(_) => Err("ожидался скалярный или массивный тип".into()),
    }
}
fn bind_opcode(ty: Ty, global: bool, assign_only: bool) -> Result<&'static str, String> {
    if assign_only {
        return match ty {
            Ty::Int | Ty::Enum(_) => Ok("SET_I"),
            Ty::F64 => Ok("SET_F"),
            Ty::Bool => Ok("SET_B"),
            Ty::Str => Ok("SET_S"),
            Ty::IntArray => Ok("SET_A"),
            Ty::Struct(_) => Err("ожидался скалярный или массивный тип".into()),
        };
    }
    match (global, ty) {
        (true, Ty::Int | Ty::Enum(_)) => Ok("GLOBAL_I"),
        (true, Ty::F64) => Ok("GLOBAL_F"),
        (true, Ty::Bool) => Ok("GLOBAL_B"),
        (true, Ty::Str) => Ok("GLOBAL_S"),
        (true, Ty::IntArray) => Ok("GLOBAL_A"),
        (false, Ty::Int | Ty::Enum(_)) => Ok("LET_I"),
        (false, Ty::F64) => Ok("LET_F"),
        (false, Ty::Bool) => Ok("LET_B"),
        (false, Ty::Str) => Ok("LET_S"),
        (false, Ty::IntArray) => Ok("LET_A"),
        (_, Ty::Struct(_)) => Err("ожидался скалярный или массивный тип".into()),
    }
}
fn prescan_type_name(name: &str, enum_names: &HashMap<String, usize>) -> Option<Ty> {
    match name {
        "i64" | "int" => Some(Ty::Int),
        "f64" => Some(Ty::F64),
        "bool" => Some(Ty::Bool),
        "str" => Some(Ty::Str),
        other => enum_names.get(other).copied().map(Ty::Enum),
    }
}
fn parse_ty_tokens(tokens: &[Token], cursor: &mut usize, enum_names: &HashMap<String, usize>) -> Option<Ty> {
    if let Some(Token::Ident(name)) = tokens.get(*cursor) {
        *cursor += 1;
        return prescan_type_name(name, enum_names);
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
struct EnumVariantDef { name: String, fields: Vec<Ty> }
#[derive(Clone, Debug)]
struct EnumDef { name: String, variants: Vec<EnumVariantDef>, has_payload: bool }
#[derive(Clone, Debug)]
enum MatchPattern {
    Wildcard,
    Int(i64),
    Bool(bool),
    Str(String),
    EnumVariant(String, String, Vec<String>),
}
#[derive(Clone, Debug)]
struct MatchExprArm { patterns: Vec<MatchPattern>, value: Expr }
#[derive(Clone)]
struct DeferEntry { start: usize, is_block: bool, vars: HashMap<String, Ty>, mutable_vars: HashSet<String> }
#[derive(Clone, Debug)]
enum Expr {
    Int(i64), Float(f64), Bool(bool), Str(String), Array(Vec<Expr>),
    StructInit(String, Vec<(String, Expr)>), Field(String, Vec<String>),
    EnumInit(String, String, Vec<Expr>), Match(Box<Expr>, Vec<MatchExprArm>),
    AllocArray(Box<Expr>), ArrayLength(Box<Expr>), Var(String), Index(String, Box<Expr>),
    Call(String, Vec<Expr>), Button(String, String), JoystickX(String), JoystickY(String), JoystickActive(String),
    Unsafe(Box<Expr>), Unary(&'static str, Box<Expr>), Binary(Box<Expr>, String, Box<Expr>),
}
#[derive(Clone)]
struct LoopContext { continue_label: usize, break_label: usize, scope_depth: usize }
fn binary_operator(token: &Token) -> Option<(&'static str, u8)> {
    Some(match token {
        Token::OrOr => ("||", 1), Token::AndAnd => ("&&", 2),
        Token::EqualEqual => ("==", 3), Token::BangEqual => ("!=", 3),
        Token::Less => ("<", 3), Token::LessEqual => ("<=", 3),
        Token::Greater => (">", 3), Token::GreaterEqual => (">=", 3),
        Token::Plus => ("+", 4), Token::Minus => ("-", 4),
        Token::Star => ("*", 5), Token::Slash => ("/", 5), _ => return None,
    })
}
struct MatchCoverage {
    has_wildcard: bool,
    seen_true: bool,
    seen_false: bool,
    seen_variants: HashSet<usize>,
    seen_ints: HashSet<i64>,
    seen_strs: HashSet<String>,
}
const EXPRESSION_DEPTH_LIMIT: usize = 128;
type FunctionHeader = (String, Vec<(String, Ty)>, Option<Ty>);

struct Parser {
    tokens: Vec<Token>, spans: Vec<Span>, source_lines: Vec<String>, pos: usize, std_modules: HashSet<String>, loop_stack: Vec<LoopContext>,
    scope_depth: usize, vars: HashMap<String, Ty>, mutable_vars: HashSet<String>,
    ffi_functions: HashMap<String, FfiFunction>, function_names: HashSet<String>,
    function_params: HashMap<String, Vec<(String, Ty)>>, function_returns: HashMap<String, Option<Ty>>,
    struct_names: HashMap<String, usize>, struct_defs: Vec<(String, Vec<(String, Ty)>)>,
    enum_names: HashMap<String, usize>, enum_defs: Vec<EnumDef>,
    defer_scopes: Vec<Vec<DeferEntry>>, defer_depth: usize, defer_loop_bases: Vec<usize>,
    allow_struct_literal: bool, ran_parser: bool,
    layout: Option<stage1_declarations::Layout>,
    current_function: Option<String>, function_return_count: usize, temp_count: usize,
    unsafe_depth: usize, ir: String, task_count: usize, in_task: bool, saw_return: bool,
    expression_depth: usize, statement_depth: usize, game_count: usize, label_count: usize, pixel_rect_count: usize, box3d_count: usize,
}

impl Parser {
    fn peek(&self) -> &Token { self.tokens.get(self.pos).unwrap_or(&Token::Eof) }
    fn take(&mut self) -> Token {
        let token = self.peek().clone();
        if token != Token::Eof { self.pos += 1; }
        token
    }
    fn eat(&mut self, expected: Token) -> bool {
        if *self.peek() == expected { self.pos += 1; true } else { false }
    }
    fn format_error(&self, message: String) -> String {
        if message.starts_with("строка ") || self.spans.is_empty() {
            return message;
        }
        let idx = if self.pos > 0 && self.pos <= self.spans.len()
            && matches!(self.tokens.get(self.pos - 1), Some(Token::Semicolon | Token::RBrace))
        {
            self.pos - 1
        } else {
            self.pos.min(self.spans.len() - 1)
        };
        let span = self.spans[idx];
        let mut formatted = format!("строка {}, столбец {}: {message}", span.line, span.col);
        if let Some(line_text) = self.source_lines.get(span.line.saturating_sub(1)) {
            let line_num = span.line.to_string();
            let pad = " ".repeat(line_num.len());
            let caret_pad = " ".repeat(span.col.saturating_sub(1));
            formatted.push_str(&format!("\n  {line_num} | {line_text}\n  {pad} | {caret_pad}^"));
        }
        formatted
    }
    fn expect(&mut self, expected: Token, what: &str) -> Result<(), String> {
        if self.eat(expected) { Ok(()) } else {
            Err(format!("ожидалось {what}, получено {:?}", self.peek()))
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
        self.resolve_type_name(&name)
    }

    fn resolve_type_name(&self, name: &str) -> Result<Ty, String> {
        match name {
            "i64" | "int" => Ok(Ty::Int),
            "f64" => Ok(Ty::F64),
            "bool" => Ok(Ty::Bool),
            "str" => Ok(Ty::Str),
            _ => {
                if let Some(&id) = self.struct_names.get(name) {
                    Ok(Ty::Struct(id))
                } else if let Some(&id) = self.enum_names.get(name) {
                    if self.enum_defs[id].variants.is_empty() {
                        return Err(format!("enum {name} должен быть объявлен до использования"));
                    }
                    Ok(Ty::Enum(id))
                } else {
                    Err(format!("неизвестный тип {name}"))
                }
            }
        }
    }

    fn struct_leaf_count(&self, id: usize, depth: usize) -> Result<usize, String> {
        if depth > 16 { return Err("вложенность struct превышает 16 уровней".into()); }
        let mut total = 0usize;
        for (_, ty) in &self.struct_defs[id].1 {
            let count = match *ty {
                Ty::Struct(child) => self.struct_leaf_count(child, depth + 1)?,
                Ty::Enum(eid) if self.enum_defs[eid].has_payload => {
                    1 + self.enum_defs[eid].variants.iter().map(|variant| variant.fields.len()).sum::<usize>()
                }
                _ => 1,
            };
            total = total.checked_add(count).ok_or_else(|| "слишком много полей во вложенном struct".to_owned())?;
            if total > 256 { return Err("вложенный struct Ran не может содержать больше 256 итоговых полей".into()); }
        }
        Ok(total)
    }

    fn parse_struct_decl(&mut self) -> Result<(), String> {
        self.expect(Token::Ident("struct".into()), "struct")?;
        let name = self.ident("имя struct")?;
        if self.struct_names.contains_key(&name) { return Err(format!("struct {name} объявлен повторно")); }
        if self.enum_names.contains_key(&name) { return Err(format!("имя типа {name} уже занято объявлением enum")); }
        self.expect(Token::LBrace, "{")?;
        let mut fields = Vec::new();
        while *self.peek() != Token::RBrace && *self.peek() != Token::Eof {
            if fields.len() >= 64 { return Err("struct Ran не может содержать больше 64 полей".into()); }
            let syntax = self.layout.as_ref().and_then(|layout| layout.field_type(self.pos));
            let field = self.ident("имя поля struct")?;
            if fields.iter().any(|(existing, _)| existing == &field) { return Err(format!("поле {field} повторно объявлено в struct {name}")); }
            let ty = if let Some(syntax) = &syntax {
                self.resolve_syntax_type(syntax)?
            } else {
                self.expect(Token::Colon, ":")?;
                self.parse_type("тип поля struct")?
            };
            fields.push((field, ty));
            if !self.eat(Token::Comma) { break; }
        }
        self.expect(Token::RBrace, "}")?;
        self.eat(Token::Semicolon);
        if fields.is_empty() { return Err(format!("struct {name} должен содержать хотя бы одно поле")); }
        let id = self.struct_defs.len();
        self.struct_names.insert(name.clone(), id);
        self.struct_defs.push((name, fields));
        self.struct_leaf_count(id, 0)?;
        Ok(())
    }

    fn parse_enum_decl(&mut self) -> Result<(), String> {
        self.expect(Token::Ident("enum".into()), "enum")?;
        let name = self.ident("имя enum")?;
        if self.struct_names.contains_key(&name) { return Err(format!("имя типа {name} уже занято объявлением struct")); }
        let id = if let Some(&existing_id) = self.enum_names.get(&name) {
            if !self.enum_defs[existing_id].variants.is_empty() {
                return Err(format!("enum {name} объявлен повторно"));
            }
            existing_id
        } else {
            let new_id = self.enum_defs.len();
            self.enum_names.insert(name.clone(), new_id);
            self.enum_defs.push(EnumDef { name: name.clone(), variants: Vec::new(), has_payload: false });
            new_id
        };
        self.expect(Token::LBrace, "{")?;
        let mut variants: Vec<EnumVariantDef> = Vec::new();
        let mut has_payload = false;
        while *self.peek() != Token::RBrace && *self.peek() != Token::Eof {
            if variants.len() >= 64 { return Err("enum Ran не может содержать больше 64 вариантов".into()); }
            let variant_end = self.layout.as_ref().and_then(|layout| layout.variant_end(self.pos));
            let variant = self.ident("имя варианта enum")?;
            if variants.iter().any(|existing| existing.name == variant) {
                return Err(format!("вариант {variant} повторно объявлен в enum {name}"));
            }
            let mut fields = Vec::new();
            if self.eat(Token::LParen) {
                while variant_end.map_or_else(|| *self.peek() != Token::RParen, |end| self.pos < end - 1) {
                    if fields.len() >= 8 { return Err("вариант enum Ran не может содержать больше 8 полей".into()); }
                    let syntax = self.layout.as_ref().and_then(|layout| layout.payload_type(self.pos));
                    let ty = if let Some(syntax) = &syntax { self.resolve_syntax_type(syntax)? }
                        else { self.parse_type("тип поля варианта enum")? };
                    match ty {
                        Ty::Int | Ty::F64 | Ty::Bool | Ty::Str | Ty::IntArray => {}
                        Ty::Enum(eid) if !self.enum_defs[eid].variants.is_empty() && !self.enum_defs[eid].has_payload => {}
                        _ => return Err("поля варианта enum пока поддерживают i64, f64, bool, str, [i64] и простые enum".into()),
                    }
                    fields.push(ty);
                    if !self.eat(Token::Comma) { break; }
                }
                self.expect(Token::RParen, ")")?;
                if !fields.is_empty() { has_payload = true; }
            }
            variants.push(EnumVariantDef { name: variant, fields });
            if !self.eat(Token::Comma) { break; }
        }
        self.expect(Token::RBrace, "}")?;
        self.eat(Token::Semicolon);
        if variants.is_empty() { return Err(format!("enum {name} должен содержать хотя бы один вариант")); }
        self.enum_defs[id] = EnumDef { name, variants, has_payload };
        Ok(())
    }

    fn bind_enum_value(&mut self, name: &str, mutable: bool, id: usize, expr: &Expr, global: bool, assign_only: bool) -> Result<(), String> {
        let def = self.enum_defs[id].clone();
        if def.variants.is_empty() {
            return Err(format!("enum {} должен быть объявлен до использования", def.name));
        }
        if !def.has_payload {
            let actual = self.ty(expr)?;
            if actual != Ty::Enum(id) {
                return Err(format!("ожидался enum {}, получен {}", def.name, encode_ty(actual)));
            }
            if !assign_only {
                self.vars.insert(name.to_owned(), Ty::Enum(id));
                if mutable { self.mutable_vars.insert(name.to_owned()); }
            }
            let opcode = bind_opcode(Ty::Int, global, assign_only)?;
            let encoded = self.lower_expr(expr)?;
            self.ir.push_str(&format!("{opcode}\t{name}\t{encoded}\n"));
            return Ok(());
        }
        if !assign_only {
            self.vars.insert(name.to_owned(), Ty::Enum(id));
            if mutable { self.mutable_vars.insert(name.to_owned()); }
        }
        let tag_var = format!("{name}__tag");
        match expr {
            Expr::EnumInit(enum_name, variant_name, args) => {
                if *enum_name != def.name {
                    return Err(format!("ожидался enum {}, получен {enum_name}", def.name));
                }
                let (variant_idx, variant_def) = def.variants.iter().enumerate()
                    .find(|(_, variant)| variant.name == *variant_name)
                    .ok_or_else(|| format!("в enum {} нет варианта {variant_name}", def.name))?;
                if args.len() != variant_def.fields.len() {
                    return Err(format!("{}::{variant_name} ожидает {} аргумент(а/ов), получено {}", def.name, variant_def.fields.len(), args.len()));
                }
                for (arg, &expected) in args.iter().zip(&variant_def.fields) {
                    let actual = self.ty(arg)?;
                    if actual != expected {
                        return Err(format!("аргумент {}::{variant_name} имеет неверный тип: ожидался {}, получен {}", def.name, encode_ty(expected), encode_ty(actual)));
                    }
                }
                if !assign_only {
                    if self.vars.contains_key(&tag_var) { return Err(format!("внутреннее поле {tag_var} конфликтует с переменной Ran")); }
                    self.vars.insert(tag_var.clone(), Ty::Int);
                    if mutable { self.mutable_vars.insert(tag_var.clone()); }
                }
                let tag_opcode = bind_opcode(Ty::Int, global, assign_only)?;
                self.ir.push_str(&format!("{tag_opcode}\t{tag_var}\tN{variant_idx}\n"));
                for (vi, vdef) in def.variants.iter().enumerate() {
                    for (fi, &fty) in vdef.fields.iter().enumerate() {
                        let slot_var = format!("{name}__v{vi}_{fi}");
                        if !assign_only {
                            if self.vars.contains_key(&slot_var) { return Err(format!("внутреннее поле {slot_var} конфликтует с переменной Ran")); }
                            self.vars.insert(slot_var.clone(), fty);
                            if mutable { self.mutable_vars.insert(slot_var.clone()); }
                        }
                        let slot_opcode = bind_opcode(fty, global, assign_only)?;
                        let encoded = if vi == variant_idx {
                            self.lower_expr(&args[fi])?
                        } else {
                            default_ir_for_ty(fty)?.to_owned()
                        };
                        self.ir.push_str(&format!("{slot_opcode}\t{slot_var}\t{encoded}\n"));
                    }
                }
                Ok(())
            }
            Expr::Var(_) | Expr::Field(_, _) => {
                let actual = self.ty(expr)?;
                if actual != Ty::Enum(id) {
                    return Err(format!("ожидался enum {}, получен {}", def.name, encode_ty(actual)));
                }
                let src_base = match expr {
                    Expr::Var(src) => src.clone(),
                    Expr::Field(root, path) => format!("{root}__{}", path.join("__")),
                    _ => unreachable!(),
                };
                if !assign_only {
                    if self.vars.contains_key(&tag_var) { return Err(format!("внутреннее поле {tag_var} конфликтует с переменной Ran")); }
                    self.vars.insert(tag_var.clone(), Ty::Int);
                    if mutable { self.mutable_vars.insert(tag_var.clone()); }
                }
                let tag_opcode = bind_opcode(Ty::Int, global, assign_only)?;
                self.ir.push_str(&format!("{tag_opcode}\t{tag_var}\tV{src_base}__tag\n"));
                for (vi, vdef) in def.variants.iter().enumerate() {
                    for (fi, &fty) in vdef.fields.iter().enumerate() {
                        let slot_var = format!("{name}__v{vi}_{fi}");
                        if !assign_only {
                            if self.vars.contains_key(&slot_var) { return Err(format!("внутреннее поле {slot_var} конфликтует с переменной Ran")); }
                            self.vars.insert(slot_var.clone(), fty);
                            if mutable { self.mutable_vars.insert(slot_var.clone()); }
                        }
                        let slot_opcode = bind_opcode(fty, global, assign_only)?;
                        self.ir.push_str(&format!("{slot_opcode}\t{slot_var}\tV{src_base}__v{vi}_{fi}\n"));
                    }
                }
                Ok(())
            }
            _ => Err(format!("enum {} с полями ожидает значение вида {}::Variant(...) или копию другого enum", def.name, def.name)),
        }
    }

    fn bind_struct_value(&mut self, name: &str, mutable: bool, id: usize, expr: &Expr, global: bool, assign_only: bool, depth: usize) -> Result<(), String> {
        if depth > 16 { return Err("вложенность struct превышает 16 уровней".into()); }
        let (struct_name, fields) = self.struct_defs[id].clone();
        if !assign_only {
            self.vars.insert(name.to_owned(), Ty::Struct(id));
            if mutable { self.mutable_vars.insert(name.to_owned()); }
        }
        match expr {
            Expr::StructInit(init_name, values) => {
                if *init_name != struct_name {
                    return Err(format!("ожидался struct {struct_name}, получен {init_name}"));
                }
                for (field, ty) in fields {
                    let value = values.iter().find(|(field_name, _)| field_name == &field).map(|(_, value)| value)
                        .ok_or_else(|| format!("не задано поле {struct_name}.{field}"))?;
                    let field_var = format!("{name}__{field}");
                    if !assign_only && self.vars.contains_key(&field_var) {
                        return Err(format!("внутреннее поле {field_var} конфликтует с переменной Ran"));
                    }
                    match ty {
                        Ty::Struct(child_id) => {
                            self.bind_struct_value(&field_var, mutable, child_id, value, global, assign_only, depth + 1)?;
                        }
                        Ty::Enum(enum_id) => {
                            self.bind_enum_value(&field_var, mutable, enum_id, value, global, assign_only)?;
                        }
                        _ => {
                            if !assign_only {
                                self.vars.insert(field_var.clone(), ty);
                                if mutable { self.mutable_vars.insert(field_var.clone()); }
                            }
                            let opcode = bind_opcode(ty, global, assign_only)?;
                            let encoded = self.lower_expr(value)?;
                            self.ir.push_str(&format!("{opcode}\t{field_var}\t{encoded}\n"));
                        }
                    }
                }
                Ok(())
            }
            Expr::Var(_) | Expr::Field(_, _) => {
                let actual = self.ty(expr)?;
                if actual != Ty::Struct(id) {
                    return Err(format!("ожидался struct {struct_name}, получен {}", encode_ty(actual)));
                }
                let src_base = match expr {
                    Expr::Var(src) => src.clone(),
                    Expr::Field(root, path) => format!("{root}__{}", path.join("__")),
                    _ => unreachable!(),
                };
                for (field, ty) in fields {
                    let field_var = format!("{name}__{field}");
                    let src_field_var = format!("{src_base}__{field}");
                    if !assign_only && self.vars.contains_key(&field_var) {
                        return Err(format!("внутреннее поле {field_var} конфликтует с переменной Ran"));
                    }
                    match ty {
                        Ty::Struct(child_id) => {
                            let src_expr = Expr::Var(src_field_var);
                            self.bind_struct_value(&field_var, mutable, child_id, &src_expr, global, assign_only, depth + 1)?;
                        }
                        Ty::Enum(enum_id) => {
                            let src_expr = Expr::Var(src_field_var);
                            self.bind_enum_value(&field_var, mutable, enum_id, &src_expr, global, assign_only)?;
                        }
                        _ => {
                            if !assign_only {
                                self.vars.insert(field_var.clone(), ty);
                                if mutable { self.mutable_vars.insert(field_var.clone()); }
                            }
                            let opcode = bind_opcode(ty, global, assign_only)?;
                            self.ir.push_str(&format!("{opcode}\t{field_var}\tV{src_field_var}\n"));
                        }
                    }
                }
                Ok(())
            }
            _ => Err(format!("struct {struct_name} ожидает литерал вида {struct_name} {{ ... }} или копию другого struct")),
        }
    }

    fn resolve_field_path(&self, root: &str, path: &[String], extra: Option<&HashMap<String, Ty>>) -> Result<Ty, String> {
        let mut current = extra.and_then(|map| map.get(root)).or_else(|| self.vars.get(root)).copied()
            .ok_or_else(|| format!("необъявленная переменная: {root}"))?;
        let mut prefix = root.to_owned();
        for field in path {
            let id = match current {
                Ty::Struct(id) => id,
                _ => return Err(format!("{prefix} не является struct")),
            };
            let field_ty = self.struct_defs[id].1.iter().find(|(field_name, _)| field_name == field).map(|(_, ty)| *ty)
                .ok_or_else(|| format!("в struct {} нет поля {field}", self.struct_defs[id].0))?;
            prefix.push('.');
            prefix.push_str(field);
            current = field_ty;
        }
        Ok(current)
    }

    fn parse_match_pattern(&mut self) -> Result<MatchPattern, String> {
        match self.take() {
            Token::Number(value) => Ok(MatchPattern::Int(value)),
            Token::Minus => match self.take() {
                Token::Number(value) => value.checked_neg().map(MatchPattern::Int)
                    .ok_or_else(|| "целочисленный шаблон match вне диапазона i64".into()),
                token => Err(format!("после - в шаблоне match ожидалось целое число, получено {token:?}")),
            },
            Token::String(value) => Ok(MatchPattern::Str(value)),
            Token::Ident(name) if name == "_" => Ok(MatchPattern::Wildcard),
            Token::Ident(name) if name == "true" => Ok(MatchPattern::Bool(true)),
            Token::Ident(name) if name == "false" => Ok(MatchPattern::Bool(false)),
            Token::Ident(enum_name) => {
                self.expect(Token::ColonColon, ":: в шаблоне enum")?;
                let variant = self.ident("имя варианта enum")?;
                let mut bindings = Vec::new();
                if self.eat(Token::LParen) {
                    if *self.peek() != Token::RParen {
                        loop {
                            let bind = self.ident("имя переменной шаблона или _")?;
                            bindings.push(bind);
                            if !self.eat(Token::Comma) { break; }
                        }
                    }
                    self.expect(Token::RParen, ")")?;
                }
                Ok(MatchPattern::EnumVariant(enum_name, variant, bindings))
            }
            token => Err(format!("некорректный шаблон match: {token:?}")),
        }
    }

    fn parse_match_pattern_list(&mut self) -> Result<Vec<MatchPattern>, String> {
        if self.ran_parser {
            if let Some((patterns, end)) = stage1_parser::try_patterns(self)? {
                self.pos = end;
                return Ok(patterns);
            }
        }
        let mut patterns = vec![self.parse_match_pattern()?];
        while self.eat(Token::Pipe) {
            patterns.push(self.parse_match_pattern()?);
        }
        Ok(patterns)
    }

    fn validate_match_arm_patterns(
        &self,
        scrut_ty: Ty,
        patterns: &[MatchPattern],
        coverage: &mut MatchCoverage,
        existing_vars: Option<&HashMap<String, Ty>>,
    ) -> Result<Vec<(String, usize, usize, Ty)>, String> {
        if patterns.is_empty() { return Err("ветка match должна содержать шаблон".into()); }
        let mut bindings_info: Vec<(String, usize, usize, Ty)> = Vec::new();
        let mut seen_bindings: HashSet<String> = HashSet::new();
        for pattern in patterns {
            match pattern {
                MatchPattern::Wildcard => {
                    if patterns.len() > 1 { return Err("шаблон _ нельзя объединять через | с другими шаблонами".into()); }
                    coverage.has_wildcard = true;
                }
                MatchPattern::Int(value) => {
                    if scrut_ty != Ty::Int { return Err(format!("целочисленный шаблон match не подходит для типа {}", encode_ty(scrut_ty))); }
                    if !coverage.seen_ints.insert(*value) { return Err(format!("дублирующийся шаблон {value} в match")); }
                }
                MatchPattern::Bool(value) => {
                    if scrut_ty != Ty::Bool { return Err(format!("булев шаблон match не подходит для типа {}", encode_ty(scrut_ty))); }
                    let slot = if *value { &mut coverage.seen_true } else { &mut coverage.seen_false };
                    if *slot { return Err(format!("дублирующийся шаблон {value} в match")); }
                    *slot = true;
                }
                MatchPattern::Str(value) => {
                    if scrut_ty != Ty::Str { return Err(format!("строковый шаблон match не подходит для типа {}", encode_ty(scrut_ty))); }
                    if !coverage.seen_strs.insert(value.clone()) { return Err(format!("дублирующийся строковый шаблон \"{value}\" в match")); }
                }
                MatchPattern::EnumVariant(enum_name, variant_name, bindings) => {
                    let eid = match scrut_ty {
                        Ty::Enum(eid) => eid,
                        _ => return Err(format!("шаблон {enum_name}::{variant_name} не подходит для типа {}", encode_ty(scrut_ty))),
                    };
                    let def = &self.enum_defs[eid];
                    if def.name != *enum_name {
                        return Err(format!("шаблон {enum_name}::{variant_name} не совпадает с enum {}", def.name));
                    }
                    let (vidx, vdef) = def.variants.iter().enumerate()
                        .find(|(_, variant)| variant.name == *variant_name)
                        .ok_or_else(|| format!("в enum {} нет варианта {variant_name}", def.name))?;
                    if !coverage.seen_variants.insert(vidx) {
                        return Err(format!("вариант {}::{variant_name} указан в match повторно", def.name));
                    }
                    if bindings.len() != vdef.fields.len() {
                        return Err(format!("шаблон {}::{variant_name} ожидает {} связываний, получено {}", def.name, vdef.fields.len(), bindings.len()));
                    }
                    if patterns.len() > 1 && bindings.iter().any(|name| name != "_") {
                        return Err("связывание полей enum в match нельзя объединять через |".into());
                    }
                    for (fi, (bind_name, &fty)) in bindings.iter().zip(&vdef.fields).enumerate() {
                        if bind_name == "_" { continue; }
                        if !seen_bindings.insert(bind_name.clone()) {
                            return Err(format!("переменная шаблона {bind_name} объявлена повторно"));
                        }
                        if self.vars.contains_key(bind_name) || existing_vars.map_or(false, |map| map.contains_key(bind_name)) {
                            return Err(format!("переменная шаблона {bind_name} конфликтует с уже объявленной переменной"));
                        }
                        bindings_info.push((bind_name.clone(), vidx, fi, fty));
                    }
                }
            }
        }
        Ok(bindings_info)
    }

    fn check_match_exhaustiveness(&self, scrut_ty: Ty, coverage: &MatchCoverage, require_non_enum_wildcard: bool) -> Result<(), String> {
        match scrut_ty {
            Ty::Enum(eid) => {
                let def = &self.enum_defs[eid];
                if !coverage.has_wildcard && coverage.seen_variants.len() < def.variants.len() {
                    return Err(format!("match по enum {} не покрывает все варианты; добавь недостающие ветки или _", def.name));
                }
                Ok(())
            }
            Ty::Bool => {
                if require_non_enum_wildcard && !coverage.has_wildcard && !(coverage.seen_true && coverage.seen_false) {
                    return Err("выражение match по bool должно покрывать true и false или содержать _".into());
                }
                Ok(())
            }
            Ty::Int | Ty::Str => {
                if require_non_enum_wildcard && !coverage.has_wildcard {
                    return Err("выражение match должно содержать ветку по умолчанию _ => ...".into());
                }
                Ok(())
            }
            _ => Err("match поддерживает только типы i64, bool, str и enum".into()),
        }
    }

    fn match_arm_condition(&self, scrut_ty: Ty, tag_var: &str, patterns: &[MatchPattern]) -> Option<String> {
        if patterns.iter().any(|pattern| matches!(pattern, MatchPattern::Wildcard)) {
            return None;
        }
        let mut checks = Vec::with_capacity(patterns.len());
        for pattern in patterns {
            let check = match pattern {
                MatchPattern::Int(value) => format!("{tag_var} N{value} =="),
                MatchPattern::Bool(value) => format!("{tag_var} {} ==", if *value { "Btrue" } else { "Bfalse" }),
                MatchPattern::Str(value) => format!("{tag_var} S{} ==", hex(value.as_bytes())),
                MatchPattern::EnumVariant(_, variant_name, _) => {
                    let Ty::Enum(eid) = scrut_ty else { unreachable!() };
                    let vidx = self.enum_defs[eid].variants.iter().position(|variant| variant.name == *variant_name).unwrap();
                    format!("{tag_var} N{vidx} ==")
                }
                MatchPattern::Wildcard => unreachable!(),
            };
            checks.push(check);
        }
        let mut combined = checks[0].clone();
        for check in &checks[1..] {
            combined = format!("{combined} {check} ||");
        }
        Some(combined)
    }

    fn lower_match_scrutinee(&mut self, scrutinee: &Expr, scrut_ty: Ty) -> Result<(String, Option<String>), String> {
        if let Ty::Enum(eid) = scrut_ty {
            if self.enum_defs[eid].has_payload {
                let base = match scrutinee {
                    Expr::Var(name) => name.clone(),
                    Expr::Field(root, path) => format!("{root}__{}", path.join("__")),
                    _ => {
                        let temp = format!("__ran_enum_{}", self.temp_count);
                        self.temp_count += 1;
                        self.bind_enum_value(&temp, false, eid, scrutinee, false, false)?;
                        temp
                    }
                };
                return Ok((format!("V{base}__tag"), Some(base)));
            }
        }
        let temp = format!("__ran_match_scrut_{}", self.temp_count);
        self.temp_count += 1;
        let opcode = bind_opcode(scrut_ty, false, false)?;
        let encoded = self.lower_expr(scrutinee)?;
        self.vars.insert(temp.clone(), scrut_ty);
        self.ir.push_str(&format!("{opcode}\t{temp}\t{encoded}\n"));
        Ok((format!("V{temp}"), None))
    }

    fn emit_defers(&mut self, defers: &[DeferEntry]) -> Result<(), String> {
        for entry in defers.iter().rev() {
            let saved_pos = self.pos;
            let saved_vars = self.vars.clone();
            let saved_mutable = self.mutable_vars.clone();
            self.ir.push_str("SCOPE_BEGIN\n");
            self.scope_depth += 1;
            self.defer_scopes.push(Vec::new());
            self.defer_depth += 1;
            self.defer_loop_bases.push(self.loop_stack.len());
            self.pos = entry.start;
            self.vars = entry.vars.clone();
            self.mutable_vars = entry.mutable_vars.clone();
            let result = if entry.is_block {
                self.expect(Token::LBrace, "{")
                    .and_then(|()| self.block_body())
            } else {
                self.statement()
            };
            let nested_defers = self.defer_scopes.pop().unwrap_or_default();
            self.defer_loop_bases.pop();
            self.defer_depth -= 1;
            self.pos = saved_pos;
            self.vars = saved_vars;
            self.mutable_vars = saved_mutable;
            result?;
            if !nested_defers.is_empty() {
                self.emit_defers(&nested_defers)?;
            }
            self.scope_depth -= 1;
            self.ir.push_str("SCOPE_END\n");
        }
        Ok(())
    }

    fn has_active_defers(&self) -> bool {
        self.defer_scopes.iter().any(|scope| !scope.is_empty())
    }

    fn emit_all_function_defers(&mut self) -> Result<(), String> {
        let scopes = self.defer_scopes.clone();
        for scope in scopes.iter().rev() {
            if !scope.is_empty() {
                self.emit_defers(scope)?;
            }
        }
        Ok(())
    }

    fn parse_ffi_block(&mut self) -> Result<(), String> {
        if usize::BITS != 64 { return Err("текущий Ran FFI поддерживает только 64-битную C ABI".into()); }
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
        self.parse_inner().map_err(|error| self.format_error(error))
    }
    fn predeclare(&mut self) {
        if let Some(layout) = &self.layout {
            for &position in &layout.enums {
                let Token::Ident(name) = &self.tokens[position] else { unreachable!("validated enum name") };
                if !self.enum_names.contains_key(name) {
                    self.enum_names.insert(name.clone(), self.enum_defs.len());
                    self.enum_defs.push(EnumDef { name: name.clone(), variants: Vec::new(), has_payload: false });
                }
            }
            for (&start, header) in &layout.headers {
                let Token::Ident(name) = &self.tokens[start + 1] else { unreachable!("validated function name") };
                if name == "main" { continue; }
                let params: Option<Vec<_>> = header.params.iter().map(|param| {
                    let Token::Ident(name) = &self.tokens[param.name] else { return None; };
                    let ty = self.prescan_type(&param.ty)?;
                    Some((name.clone(), ty))
                }).collect();
                if let Some(params) = params {
                    let result = header.result.as_ref().and_then(|ty| self.prescan_type(ty));
                    self.function_names.insert(name.clone());
                    self.function_params.insert(name.clone(), params);
                    self.function_returns.insert(name.clone(), result);
                }
            }
            return;
        }
        let mut scan = self.pos;
        let mut brace_depth = 0usize;
        while scan + 2 < self.tokens.len() {
            match &self.tokens[scan] {
                Token::LBrace => { brace_depth += 1; scan += 1; }
                Token::RBrace => { brace_depth = brace_depth.saturating_sub(1); scan += 1; }
                Token::Ident(word) if brace_depth == 0 && word == "enum" => {
                    if let Some(Token::Ident(enum_name)) = self.tokens.get(scan + 1) {
                        if self.tokens.get(scan + 2) == Some(&Token::LBrace) && !self.enum_names.contains_key(enum_name) {
                            let id = self.enum_defs.len();
                            self.enum_names.insert(enum_name.clone(), id);
                            self.enum_defs.push(EnumDef { name: enum_name.clone(), variants: Vec::new(), has_payload: false });
                        }
                    }
                    scan += 1;
                }
                _ => { scan += 1; }
            }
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
                let Some(ty) = parse_ty_tokens(&self.tokens, &mut cursor, &self.enum_names) else { valid = false; break; };
                params.push((param, ty));
                if self.tokens.get(cursor) == Some(&Token::Comma) { cursor += 1; }
                else if self.tokens.get(cursor) != Some(&Token::RParen) { valid = false; break; }
            }
            if valid && self.tokens.get(cursor) == Some(&Token::RParen) {
                cursor += 1;
                let return_type = if self.tokens.get(cursor) == Some(&Token::Minus) && self.tokens.get(cursor + 1) == Some(&Token::Greater) {
                    cursor += 2;
                    parse_ty_tokens(&self.tokens, &mut cursor, &self.enum_names)
                } else { None };
                if name != "main" {
                    self.function_names.insert(name.clone());
                    self.function_params.insert(name.clone(), params);
                    self.function_returns.insert(name.clone(), return_type);
                }
                index = cursor;
            } else { index += 1; }
        }
    }

    fn prescan_type(&self, syntax: &stage1_declarations::TypeSyntax) -> Option<Ty> {
        match &self.tokens[syntax.start] {
            Token::LBracket => Some(Ty::IntArray),
            Token::Ident(name) => prescan_type_name(name, &self.enum_names),
            _ => None,
        }
    }

    fn resolve_syntax_type(&mut self, syntax: &stage1_declarations::TypeSyntax) -> Result<Ty, String> {
        self.pos = syntax.end;
        match &self.tokens[syntax.start] {
            Token::LBracket => Ok(Ty::IntArray),
            Token::Ident(name) => self.resolve_type_name(name),
            _ => unreachable!("validated type syntax"),
        }
    }

    fn check_parameter(&self, params: &[(String, Ty)], param: &str, ty: Ty) -> Result<(), String> {
        match ty {
            Ty::Int | Ty::F64 | Ty::Bool | Ty::Str | Ty::IntArray => {}
            Ty::Enum(eid) if !self.enum_defs[eid].has_payload => {}
            Ty::Enum(eid) => return Err(format!("enum {} с полями пока нельзя передавать параметром функции", self.enum_defs[eid].name)),
            Ty::Struct(_) => return Err("неподдерживаемый тип параметра struct".into()),
        }
        if params.iter().any(|(existing, _)| existing == param) { return Err(format!("параметр {param} объявлен повторно")); }
        Ok(())
    }

    fn check_return_type(&self, ty: Ty) -> Result<(), String> {
        match ty {
            Ty::Int | Ty::F64 | Ty::Bool | Ty::Str => {}
            Ty::Enum(eid) if !self.enum_defs[eid].has_payload => {}
            Ty::Enum(eid) => return Err(format!("enum {} с полями пока нельзя возвращать из функции", self.enum_defs[eid].name)),
            _ => return Err("функции пока возвращают только i64, f64, bool, str или простой enum".into()),
        }
        Ok(())
    }

    fn function_header(&mut self) -> Result<FunctionHeader, String> {
        if let Some(header) = self.layout.as_ref().and_then(|layout| layout.headers.get(&self.pos)).cloned() {
            self.pos += 1;
            let name = self.ident("имя функции")?;
            let mut params = Vec::new();
            for syntax in &header.params {
                self.pos = syntax.name;
                if params.len() >= 64 { return Err("функция Ran не может иметь больше 64 параметров".into()); }
                let param = self.ident("имя параметра")?;
                let ty = self.resolve_syntax_type(&syntax.ty)?;
                self.check_parameter(&params, &param, ty)?;
                params.push((param, ty));
            }
            let result = if let Some(syntax) = &header.result {
                let ty = self.resolve_syntax_type(syntax)?;
                self.check_return_type(ty)?;
                Some(ty)
            } else { None };
            self.pos = header.body;
            return Ok((name, params, result));
        }
        if self.ident("объявление fn")? != "fn" { return Err("на верхнем уровне ожидается fn, let, struct или enum".into()); }
        let name = self.ident("имя функции")?;
        self.expect(Token::LParen, "(")?;
        let mut params: Vec<(String, Ty)> = Vec::new();
        while *self.peek() != Token::RParen {
            if params.len() >= 64 { return Err("функция Ran не может иметь больше 64 параметров".into()); }
            let param = self.ident("имя параметра")?;
            self.expect(Token::Colon, ":")?;
            let ty = self.parse_type("тип параметра i64, f64, bool, str, [i64] или enum")?;
            self.check_parameter(&params, &param, ty)?;
            params.push((param, ty));
            if !self.eat(Token::Comma) { break; }
        }
        self.expect(Token::RParen, ")")?;
        let return_type = if self.eat(Token::Minus) {
            self.expect(Token::Greater, ">")?;
            let ty = self.parse_type("тип возврата функции")?;
            self.check_return_type(ty)?;
            Some(ty)
        } else { None };
        Ok((name, params, return_type))
    }

    // Called immediately after the opening brace. In stage 1, Ran owns the
    // block boundary; statement lowering and scope handling remain shared.
    fn block_body(&mut self) -> Result<(), String> {
        let end = self.layout.as_ref().and_then(|layout| layout.block_end(self.pos - 1));
        if let Some(end) = end {
            while self.pos < end { self.statement()?; }
            if self.pos != end { return Err("инструкция вышла за границу блока".into()); }
        } else {
            while *self.peek() != Token::RBrace && *self.peek() != Token::Eof { self.statement()?; }
        }
        self.expect(Token::RBrace, "}")
    }

    fn binding_prefix(&mut self, what: &str) -> Result<(String, bool), String> {
        if let Some(name) = self.layout.as_ref().and_then(|layout| layout.binding_name(self.pos - 1)) {
            let mutable = name != self.pos;
            self.pos = name;
            return Ok((self.ident(what)?, mutable));
        }
        let mutable = matches!(self.peek(), Token::Ident(name) if name == "mut");
        if mutable { self.take(); }
        Ok((self.ident(what)?, mutable))
    }

    fn experimental_tail(&self, form: StatementForm) -> Result<Option<StatementTail>, String> {
        if self.ran_parser { stage1_parser::try_statement(self, form) } else { Ok(None) }
    }

    fn read_binding(&mut self, global: bool) -> Result<(String, bool, Expr), String> {
        let what = if global { "имя глобальной переменной" } else { "имя переменной" };
        let parsed = self.experimental_tail(StatementForm::Binding)?;
        let (name, mutable) = if let Some((name, mutable)) = parsed.as_ref().and_then(|tail| tail.binding) {
            self.pos = name;
            (self.ident(what)?, mutable)
        } else {
            self.binding_prefix(what)?
        };
        if self.vars.contains_key(&name) {
            return Err(if global { format!("глобальная переменная {name} объявлена повторно") }
                else { format!("переменная {name} уже объявлена") });
        }
        let expr = if let Some(tail) = parsed {
            self.pos = tail.end;
            tail.value.expect("binding record has an expression")
        } else {
            self.expect(Token::Equal, "=")?;
            let expr = self.expr(0)?;
            self.expect(Token::Semicolon, ";")?;
            expr
        };
        Ok((name, mutable, expr))
    }

    fn read_statement_expr(&mut self, form: StatementForm) -> Result<Expr, String> {
        if let Some(tail) = self.experimental_tail(form)? {
            self.pos = tail.end;
            return Ok(tail.value.expect("statement record has an expression"));
        }
        let parenthesized = matches!(form, StatementForm::Condition | StatementForm::DelimitedCall);
        if parenthesized { self.expect(Token::LParen, "(")?; }
        if form == StatementForm::Assignment { self.expect(Token::Equal, "=")?; }
        let value = self.expr(0)?;
        if parenthesized { self.expect(Token::RParen, ")")?; }
        if form != StatementForm::Condition { self.expect(Token::Semicolon, ";")?; }
        Ok(value)
    }

    fn read_return_value(&mut self) -> Result<Option<Expr>, String> {
        if let Some(tail) = self.experimental_tail(StatementForm::Return)? {
            self.pos = tail.end;
            return Ok(tail.value);
        }
        if self.eat(Token::Semicolon) { return Ok(None); }
        let value = self.expr(0)?;
        self.expect(Token::Semicolon, ";")?;
        Ok(Some(value))
    }

    fn parse_inner(&mut self) -> Result<String, String> {
        while matches!(self.peek(), Token::Ident(word) if word == "unsafe") {
            self.parse_ffi_block()?;
        }
        self.predeclare();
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
            if matches!(self.peek(), Token::Ident(word) if word == "enum") {
                self.parse_enum_decl()?;
                continue;
            }
            if matches!(self.peek(), Token::Ident(word) if word == "let") {
                self.take();
                let (name, is_mutable, expr) = self.read_binding(true)?;
                let ty = self.ty(&expr)?;
                match ty {
                    Ty::Struct(id) => self.bind_struct_value(&name, is_mutable, id, &expr, true, false, 0)?,
                    Ty::Enum(id) => self.bind_enum_value(&name, is_mutable, id, &expr, true, false)?,
                    _ => {
                        let opcode = bind_opcode(ty, true, false)?;
                        self.vars.insert(name.clone(), ty);
                        if is_mutable { self.mutable_vars.insert(name.clone()); }
                        let encoded = self.lower_expr(&expr)?;
                        self.ir.push_str(&format!("{opcode}\t{name}\t{encoded}\n"));
                    }
                }
                continue;
            }
            let (name, params, return_type) = self.function_header()?;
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
                let parsed = if params.is_empty() {
                    "-".to_owned()
                } else {
                    params.iter().map(|(param, ty)| format!("{param}:{}", ir_param_ty(*ty))).collect::<Vec<_>>().join(",")
                };
                self.ir.push_str(&format!("FUNC_BEGIN\t{name}\t{parsed}\n"));
            }
            let saved_vars = self.vars.clone();
            let saved_mutable = self.mutable_vars.clone();
            self.scope_depth = 0;
            self.defer_scopes = vec![Vec::new()];
            for (param, ty) in &params {
                if self.vars.contains_key(param) { return Err(format!("параметр {param} конфликтует с глобальной переменной")); }
                self.vars.insert(param.clone(), *ty);
                if *ty == Ty::IntArray { self.mutable_vars.insert(param.clone()); }
            }
            self.block_body()?;
            let root_defers = self.defer_scopes.pop().unwrap_or_default();
            if name == "main" {
                if !root_defers.is_empty() { self.emit_defers(&root_defers)?; }
                self.vars = saved_vars;
                self.mutable_vars = saved_mutable;
                self.ir.push_str("MAIN_END\n");
            } else {
                if return_type.is_none() && !root_defers.is_empty() { self.emit_defers(&root_defers)?; }
                self.vars = saved_vars;
                self.mutable_vars = saved_mutable;
                if return_type.is_some() && self.function_return_count == 0 { return Err(format!("функция {name} должна содержать return со значением")); }
                self.current_function = None;
                self.ir.push_str(if return_type.is_some() { "MISSING_RETURN\n" } else { "RETURN\n" });
                self.ir.push_str(&format!("FUNC_END\t{name}\n"));
            }
        }
        if !saw_main { return Err("программа должна содержать fn main()".into()); }
        if self.task_count > 0 && self.saw_return { return Err("return вместе со spawn пока не поддерживается".into()); }
        Ok(self.ir.clone())
    }
    fn read_call_args(&mut self) -> Result<Vec<Expr>, String> {
        if self.ran_parser {
            if let Some((args, end)) = stage1_parser::try_call(self)? {
                self.pos = end;
                return Ok(args);
            }
        }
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
        Ok(args)
    }

    fn read_for_expr(&mut self, syntax: Option<(&stage1_parser::ForHeader, &stage1_parser::ForExpression)>) -> Result<Expr, String> {
        if let Some((header, expr)) = syntax {
            if let Some((value, end)) = header.decode(self, expr)? {
                self.pos = end;
                return Ok(value);
            }
        }
        self.expr(0)
    }

    fn statement(&mut self) -> Result<(), String> {
        const MAX_STATEMENT_DEPTH: usize = 128;
        if self.statement_depth >= MAX_STATEMENT_DEPTH {
            return Err(format!("вложенность инструкций превышает {MAX_STATEMENT_DEPTH} уровней"));
        }
        self.statement_depth += 1;
        let result = self.statement_inner();
        self.statement_depth -= 1;
        result
    }

    fn statement_inner(&mut self) -> Result<(), String> {
        if self.eat(Token::LBrace) {
            if self.in_task { return Err("вложенный блок внутри spawn пока не поддерживается".into()); }
            self.ir.push_str("SCOPE_BEGIN\n");
            self.scope_depth += 1;
            self.defer_scopes.push(Vec::new());
            let outer_vars = self.vars.clone();
            let outer_mutable = self.mutable_vars.clone();
            self.block_body()?;
            let defers = self.defer_scopes.pop().unwrap_or_default();
            if !defers.is_empty() { self.emit_defers(&defers)?; }
            self.scope_depth -= 1;
            self.vars = outer_vars;
            self.mutable_vars = outer_mutable;
            self.ir.push_str("SCOPE_END\n");
            return Ok(());
        }
        let keyword = self.ident("let, print, if, while, match, defer, game, spawn или return")?;
        match keyword.as_str() {
            _ if self.function_names.contains(&keyword) => {
                if self.in_task { return Err("вызов функций из spawn пока не поддерживается".into()); }
                let args = self.read_call_args()?;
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
                if !self.vars.contains_key("__new_year_library") { return Err(format!("{keyword} требует import \"include/new_year.rh\"")); }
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
                let path = match self.take() { Token::String(value) => value, token => return Err(format!("ожидался путь к .rn файлу, получено {token:?}")) };
                self.expect(Token::RParen, ")")?;
                self.expect(Token::Semicolon, ";")?;
                if title.trim().is_empty() { return Err("название игры не может быть пустым".into()); }
                if !valid_game_path(&path) { return Err(format!("путь игры должен быть относительным .rn файлом без ..: {path}")); }
                if self.game_count >= 32 { return Err("в main.rn допускается не больше 32 пунктов game".into()); }
                self.game_count += 1;
                self.ir.push_str(&format!("GAME\t{}\t{}\n", hex(title.as_bytes()), hex(path.as_bytes())));
            }
            "defer" => {
                if self.in_task { return Err("defer нельзя использовать внутри spawn".into()); }
                if self.defer_depth >= 16 { return Err("вложенность defer превышает 16 уровней".into()); }
                let start = self.pos;
                let is_block = *self.peek() == Token::LBrace;
                let entry_vars = self.vars.clone();
                let entry_mutable = self.mutable_vars.clone();
                let saved_ir_len = self.ir.len();
                let saved_temp_count = self.temp_count;
                let saved_label_count = self.label_count;
                let saved_box3d_count = self.box3d_count;
                let saved_pixel_rect_count = self.pixel_rect_count;
                let saved_game_count = self.game_count;
                let saved_task_count = self.task_count;
                let saved_saw_return = self.saw_return;
                let saved_function_return_count = self.function_return_count;
                let saved_scope_depth = self.scope_depth;
                self.scope_depth += 1;
                self.defer_scopes.push(Vec::new());
                self.defer_depth += 1;
                self.defer_loop_bases.push(self.loop_stack.len());
                let validation = if is_block {
                    self.expect(Token::LBrace, "{")
                        .and_then(|()| self.block_body())
                } else {
                    self.statement()
                };
                self.defer_scopes.pop();
                self.defer_loop_bases.pop();
                self.defer_depth -= 1;
                self.ir.truncate(saved_ir_len);
                self.temp_count = saved_temp_count;
                self.label_count = saved_label_count;
                self.box3d_count = saved_box3d_count;
                self.pixel_rect_count = saved_pixel_rect_count;
                self.game_count = saved_game_count;
                self.task_count = saved_task_count;
                self.saw_return = saved_saw_return;
                self.function_return_count = saved_function_return_count;
                self.scope_depth = saved_scope_depth;
                self.vars = entry_vars.clone();
                self.mutable_vars = entry_mutable.clone();
                validation?;
                if is_block { self.eat(Token::Semicolon); }
                if let Some(scope) = self.defer_scopes.last_mut() {
                    scope.push(DeferEntry { start, is_block, vars: entry_vars, mutable_vars: entry_mutable });
                }
            }
            "match" => {
                if self.in_task { return Err("match внутри spawn пока не поддерживается".into()); }
                let prev_allow = self.allow_struct_literal;
                let scrutinee = if self.eat(Token::LParen) {
                    self.allow_struct_literal = true;
                    let value = self.expr(0);
                    self.allow_struct_literal = prev_allow;
                    let value = value?;
                    self.expect(Token::RParen, ")")?;
                    value
                } else {
                    self.allow_struct_literal = false;
                    let value = self.expr(0);
                    self.allow_struct_literal = prev_allow;
                    value?
                };
                let scrut_ty = self.ty(&scrutinee)?;
                if !matches!(scrut_ty, Ty::Int | Ty::Bool | Ty::Str | Ty::Enum(_)) {
                    return Err("match поддерживает только типы i64, bool, str и enum".into());
                }
                self.expect(Token::LBrace, "{")?;
                let (tag_var, payload_base) = self.lower_match_scrutinee(&scrutinee, scrut_ty)?;
                let end_label = self.label_count;
                self.label_count += 1;
                let mut coverage = MatchCoverage {
                    has_wildcard: false, seen_true: false, seen_false: false,
                    seen_variants: HashSet::new(), seen_ints: HashSet::new(), seen_strs: HashSet::new(),
                };
                let mut arm_count = 0usize;
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof {
                    arm_count += 1;
                    let patterns = self.parse_match_pattern_list()?;
                    let bindings_info = self.validate_match_arm_patterns(scrut_ty, &patterns, &mut coverage, None)?;
                    self.expect(Token::FatArrow, "=>")?;
                    let next_label = self.label_count;
                    self.label_count += 1;
                    if let Some(cond) = self.match_arm_condition(scrut_ty, &tag_var, &patterns) {
                        self.ir.push_str(&format!("JUMP_IF_FALSE\t{cond}\tL{next_label}\n"));
                    }
                    self.ir.push_str("SCOPE_BEGIN\n");
                    self.scope_depth += 1;
                    self.defer_scopes.push(Vec::new());
                    let outer_vars = self.vars.clone();
                    let outer_mutable = self.mutable_vars.clone();
                    if let Some(ref base) = payload_base {
                        for (bind_name, vidx, fi, fty) in &bindings_info {
                            let opcode = bind_opcode(*fty, false, false)?;
                            self.vars.insert(bind_name.clone(), *fty);
                            self.ir.push_str(&format!("{opcode}\t{bind_name}\tV{base}__v{vidx}_{fi}\n"));
                        }
                    }
                    if self.eat(Token::LBrace) {
                        self.block_body()?;
                    } else {
                        self.statement()?;
                    }
                    self.eat(Token::Comma);
                    let arm_defers = self.defer_scopes.pop().unwrap_or_default();
                    if !arm_defers.is_empty() { self.emit_defers(&arm_defers)?; }
                    self.scope_depth -= 1;
                    self.vars = outer_vars;
                    self.mutable_vars = outer_mutable;
                    self.ir.push_str(&format!("SCOPE_END\nJUMP\tL{end_label}\nLABEL\tL{next_label}\n"));
                }
                self.expect(Token::RBrace, "}")?;
                if arm_count == 0 { return Err("match должен содержать хотя бы одну ветку".into()); }
                self.check_match_exhaustiveness(scrut_ty, &coverage, false)?;
                self.ir.push_str(&format!("LABEL\tL{end_label}\n"));
            }
            "if" => {
                let condition = self.read_statement_expr(StatementForm::Condition)?;
                if self.ty(&condition)? != Ty::Bool { return Err("условие if должно иметь тип bool".into()); }
                let otherwise = self.label_count;
                let end = otherwise + 1;
                self.label_count += 2;
                let condition_ir = self.lower_expr(&condition)?;
                self.ir.push_str(&format!("JUMP_IF_FALSE\t{condition_ir}\tL{otherwise}\nSCOPE_BEGIN\n"));
                self.scope_depth += 1;
                self.defer_scopes.push(Vec::new());
                self.expect(Token::LBrace, "{")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                self.block_body()?;
                let if_defers = self.defer_scopes.pop().unwrap_or_default();
                if !if_defers.is_empty() { self.emit_defers(&if_defers)?; }
                self.scope_depth -= 1;
                self.vars = outer_vars.clone();
                self.mutable_vars = outer_mutable_vars.clone();
                self.ir.push_str(&format!("SCOPE_END\nJUMP\tL{end}\nLABEL\tL{otherwise}\n"));
                if matches!(self.peek(), Token::Ident(name) if name == "else") {
                    self.take();
                    self.ir.push_str("SCOPE_BEGIN\n");
                    self.scope_depth += 1;
                    self.defer_scopes.push(Vec::new());
                    if matches!(self.peek(), Token::Ident(name) if name == "if") {
                        self.statement()?;
                    } else {
                        self.expect(Token::LBrace, "{")?;
                        self.block_body()?;
                    }
                    let else_defers = self.defer_scopes.pop().unwrap_or_default();
                    if !else_defers.is_empty() { self.emit_defers(&else_defers)?; }
                    self.scope_depth -= 1;
                    self.ir.push_str("SCOPE_END\n");
                }
                self.vars = outer_vars;
                self.mutable_vars = outer_mutable_vars;
                self.ir.push_str(&format!("LABEL\tL{end}\n"));
            }
            "break" | "continue" => {
                self.expect(Token::Semicolon, ";")?;
                if self.defer_depth > 0 && self.loop_stack.len() <= *self.defer_loop_bases.last().unwrap_or(&0) {
                    return Err(format!("{keyword} нельзя использовать внутри defer для выхода из внешнего цикла"));
                }
                let context = self.loop_stack.last().cloned().ok_or_else(|| format!("{keyword} допустим только внутри цикла"))?;
                let scopes_to_close = self.scope_depth.saturating_sub(context.scope_depth);
                for offset in 0..scopes_to_close {
                    let scope_idx = self.defer_scopes.len().saturating_sub(1 + offset);
                    let defers = self.defer_scopes.get(scope_idx).cloned().unwrap_or_default();
                    if !defers.is_empty() { self.emit_defers(&defers)?; }
                }
                if scopes_to_close > 0 {
                    self.ir.push_str(&format!("SCOPE_UNWIND\t{scopes_to_close}\n"));
                }
                let target = if keyword == "break" { context.break_label } else { context.continue_label };
                self.ir.push_str(&format!("JUMP\tL{target}\n"));
            }
            "for" => {
                if self.in_task { return Err("for внутри spawn пока не поддерживается".into()); }
                let header = if self.ran_parser { stage1_parser::try_for_header(self)? } else { None };
                if let Some(header) = &header {
                    self.pos = header.initial.start - 2; // counter name, then '='
                } else {
                    self.expect(Token::LParen, "(")?;
                    if self.ident("let в инициализаторе for")? != "let" { return Err("инициализатор for должен иметь вид let mut i = 0".into()); }
                    if self.ident("mut")? != "mut" { return Err("переменная-счётчик for должна быть mut".into()); }
                }
                let name = self.ident("переменная-счётчик for")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                if self.vars.contains_key(&name) { return Err(format!("переменная {name} уже объявлена в этой области")); }
                self.expect(Token::Equal, "=")?;
                let initial = self.read_for_expr(header.as_ref().map(|h| (h, &h.initial)))?;
                if self.ty(&initial)? != Ty::Int { return Err("инициализатор for должен иметь тип i64".into()); }
                self.expect(Token::Semicolon, ";")?;
                self.vars.insert(name.clone(), Ty::Int);
                self.mutable_vars.insert(name.clone());
                let condition = self.read_for_expr(header.as_ref().map(|h| (h, &h.condition)))?;
                if self.ty(&condition)? != Ty::Bool { return Err("условие for должно иметь тип bool".into()); }
                self.expect(Token::Semicolon, ";")?;
                let update_name = self.ident("переменная в обновлении for")?;
                if update_name != name { return Err("в обновлении for можно изменять только переменную-счётчик".into()); }
                self.expect(Token::Equal, "=")?;
                let update = self.read_for_expr(header.as_ref().map(|h| (h, &h.update)))?;
                if self.ty(&update)? != Ty::Int { return Err("обновление счётчика for должно иметь тип i64".into()); }
                self.expect(Token::RParen, ")")?;
                let start = self.label_count;
                let increment = start + 1;
                let end = start + 2;
                self.label_count += 3;
                self.ir.push_str("SCOPE_BEGIN\n");
                self.scope_depth += 1;
                self.defer_scopes.push(Vec::new());
                let initial = self.lower_expr(&initial)?;
                self.ir.push_str(&format!("LET_I\t{name}\t{initial}\nLABEL\tL{start}\n"));
                let condition = self.lower_expr(&condition)?;
                self.ir.push_str(&format!("JUMP_IF_FALSE\t{condition}\tL{end}\nSCOPE_BEGIN\n"));
                let loop_scope_depth = self.scope_depth;
                self.scope_depth += 1;
                self.defer_scopes.push(Vec::new());
                self.loop_stack.push(LoopContext { continue_label: increment, break_label: end, scope_depth: loop_scope_depth });
                self.expect(Token::LBrace, "{")?;
                let loop_vars = self.vars.clone();
                let loop_mutable_vars = self.mutable_vars.clone();
                self.block_body()?;
                self.loop_stack.pop();
                let body_defers = self.defer_scopes.pop().unwrap_or_default();
                if !body_defers.is_empty() { self.emit_defers(&body_defers)?; }
                self.scope_depth -= 1;
                self.vars = loop_vars;
                self.mutable_vars = loop_mutable_vars;
                self.ir.push_str(&format!("SCOPE_END\nLABEL\tL{increment}\n"));
                let update = self.lower_expr(&update)?;
                self.ir.push_str(&format!("SET_I\t{name}\t{update}\nJUMP\tL{start}\nLABEL\tL{end}\nSCOPE_END\n"));
                self.defer_scopes.pop();
                self.scope_depth -= 1;
                self.vars = outer_vars;
                self.mutable_vars = outer_mutable_vars;
            }
            "while" => {
                if self.in_task { return Err("while внутри spawn пока не поддерживается".into()); }
                let condition = self.read_statement_expr(StatementForm::Condition)?;
                if self.ty(&condition)? != Ty::Bool { return Err("условие while должно иметь тип bool (например, i < 10)".into()); }
                let start = self.label_count;
                let end = start + 1;
                self.label_count += 2;
                self.ir.push_str(&format!("LABEL\tL{start}\n"));
                let condition_ir = self.lower_expr(&condition)?;
                self.ir.push_str(&format!("JUMP_IF_FALSE\t{condition_ir}\tL{end}\nSCOPE_BEGIN\n"));
                let loop_scope_depth = self.scope_depth;
                self.scope_depth += 1;
                self.defer_scopes.push(Vec::new());
                self.loop_stack.push(LoopContext { continue_label: start, break_label: end, scope_depth: loop_scope_depth });
                self.expect(Token::LBrace, "{")?;
                let outer_vars = self.vars.clone();
                let outer_mutable_vars = self.mutable_vars.clone();
                self.block_body()?;
                self.loop_stack.pop();
                let body_defers = self.defer_scopes.pop().unwrap_or_default();
                if !body_defers.is_empty() { self.emit_defers(&body_defers)?; }
                self.scope_depth -= 1;
                self.vars = outer_vars;
                self.mutable_vars = outer_mutable_vars;
                self.ir.push_str(&format!("SCOPE_END\nJUMP\tL{start}\nLABEL\tL{end}\n"));
            }
            "spawn" => {
                if self.defer_depth > 0 { return Err("spawn нельзя использовать внутри defer".into()); }
                if self.in_task { return Err("вложенный spawn пока не поддерживается".into()); }
                if self.task_count >= 64 { return Err("задач spawn не может быть больше 64".into()); }
                let id = self.task_count;
                self.task_count += 1;
                self.ir.push_str(&format!("TASK_BEGIN\t{id}\n"));
                self.expect(Token::LBrace, "{")?;
                self.in_task = true;
                self.block_body()?;
                self.in_task = false;
                self.ir.push_str(&format!("TASK_END\t{id}\n"));
            }
            "let" => {
                if self.in_task { return Err("в spawn-блоке пока разрешены только print-выражения без захвата переменных".into()); }
                let (name, is_mutable, expr) = self.read_binding(false)?;
                let ty = self.ty(&expr)?;
                match ty {
                    Ty::Struct(id) => self.bind_struct_value(&name, is_mutable, id, &expr, false, false, 0)?,
                    Ty::Enum(id) => self.bind_enum_value(&name, is_mutable, id, &expr, false, false)?,
                    _ => {
                        let opcode = bind_opcode(ty, false, false)?;
                        self.vars.insert(name.clone(), ty);
                        if is_mutable { self.mutable_vars.insert(name.clone()); }
                        let encoded = self.lower_expr(&expr)?;
                        self.ir.push_str(&format!("{opcode}\t{name}\t{encoded}\n"));
                    }
                }
            }
            "print" => {
                let expr = self.read_statement_expr(StatementForm::DelimitedCall)?;
                if self.in_task && contains_variable(&expr) {
                    return Err("spawn-блоки пока не захватывают переменные из внешнего кода".into());
                }
                let opcode = match self.ty(&expr)? { Ty::Int => "PRINT_I", Ty::F64 => "PRINT_F", Ty::Bool => "PRINT_B", Ty::Str => "PRINT_S", Ty::IntArray | Ty::Struct(_) | Ty::Enum(_) => return Err("печать этого типа Ran пока не поддерживается".into()) };
                let encoded = self.lower_expr(&expr)?;
                self.ir.push_str(&format!("{opcode}\t{encoded}\n"));
            }
            "free" => {
                if self.in_task { return Err("free нельзя вызывать внутри spawn".into()); }
                let value = self.read_statement_expr(StatementForm::DelimitedCall)?;
                if self.ty(&value)? != Ty::IntArray { return Err("free ожидает массив, созданный через alloc_array".into()); }
                let encoded = self.lower_expr(&value)?;
                self.ir.push_str(&format!("FREE_ARRAY\t{encoded}\n"));
            }
            "return" => {
                if self.defer_depth > 0 { return Err("return нельзя использовать внутри defer".into()); }
                if self.in_task { return Err("return внутри spawn-блока пока не поддерживается".into()); }
                self.saw_return = true;
                let expected = self.current_function.as_ref().and_then(|name| self.function_returns.get(name)).copied().flatten();
                if *self.peek() != Token::Semicolon && (self.current_function.is_none() || expected.is_none()) {
                    return Err("return со значением допустим только в функции с -> type".into());
                }
                if let Some(value) = self.read_return_value()? {
                    let actual = self.ty(&value)?;
                    if Some(actual) != expected { return Err(format!("return функции ожидает {}, получен {:?}", encode_ty(expected.unwrap()), actual)); }
                    let encoded = self.lower_expr(&value)?;
                    let opcode = match actual { Ty::Int | Ty::Enum(_) => "RETURN_I", Ty::F64 => "RETURN_F", Ty::Bool => "RETURN_B", Ty::Str => "RETURN_S", _ => return Err("функции пока возвращают только i64, f64, bool, str или простой enum".into()) };
                    if self.has_active_defers() {
                        let ret_temp = format!("__ran_ret_{}", self.temp_count);
                        self.temp_count += 1;
                        let let_opcode = bind_opcode(actual, false, false)?;
                        self.ir.push_str(&format!("{let_opcode}\t{ret_temp}\t{encoded}\n"));
                        self.emit_all_function_defers()?;
                        self.ir.push_str(&format!("{opcode}\tV{ret_temp}\n"));
                    } else {
                        self.ir.push_str(&format!("{opcode}\t{encoded}\n"));
                    }
                    self.function_return_count += 1;
                } else {
                    if expected.is_some() { return Err("функция с типом возврата должна использовать return value;".into()); }
                    if self.has_active_defers() { self.emit_all_function_defers()?; }
                    self.ir.push_str("RETURN\n");
                }
            }
            _ if self.vars.contains_key(&keyword) => {
                if self.in_task { return Err("присваивание переменных внутри spawn пока не поддерживается".into()); }
                if !self.mutable_vars.contains(&keyword) { return Err(format!("нельзя изменять неизменяемую переменную {keyword}; объяви её через let mut")); }
                if self.eat(Token::Dot) {
                    let mut path = vec![self.ident("имя поля struct")?];
                    while self.eat(Token::Dot) {
                        path.push(self.ident("имя поля struct")?);
                    }
                    let field_ty = self.resolve_field_path(&keyword, &path, None)?;
                    let flat_name = format!("{keyword}__{}", path.join("__"));
                    if self.eat(Token::LBracket) {
                        if field_ty != Ty::IntArray { return Err(format!("{keyword}.{} не является массивом", path.join("."))); }
                        let index = self.expr(0)?;
                        self.expect(Token::RBracket, "]")?;
                        if self.ty(&index)? != Ty::Int { return Err("индекс массива должен быть целым числом".into()); }
                        let value = self.read_statement_expr(StatementForm::Assignment)?;
                        if self.ty(&value)? != Ty::Int { return Err("массивы Ran содержат только целые числа".into()); }
                        let index_ir = self.lower_expr(&index)?;
                        let value_ir = self.lower_expr(&value)?;
                        self.ir.push_str(&format!("ARRAY_SET\t{flat_name}\t{index_ir}\t{value_ir}\n"));
                        return Ok(());
                    }
                    let value = self.read_statement_expr(StatementForm::Assignment)?;
                    if self.ty(&value)? != field_ty { return Err(format!("поле {keyword}.{} получает значение неверного типа", path.join("."))); }
                    match field_ty {
                        Ty::Struct(sid) => self.bind_struct_value(&flat_name, true, sid, &value, false, true, 0)?,
                        Ty::Enum(eid) => self.bind_enum_value(&flat_name, true, eid, &value, false, true)?,
                        _ => {
                            let opcode = bind_opcode(field_ty, false, true)?;
                            let encoded = self.lower_expr(&value)?;
                            self.ir.push_str(&format!("{opcode}\t{flat_name}\t{encoded}\n"));
                        }
                    }
                    return Ok(());
                }
                if self.eat(Token::LBracket) {
                    if self.vars[&keyword] != Ty::IntArray { return Err(format!("{keyword} не является массивом")); }
                    let index = self.expr(0)?;
                    self.expect(Token::RBracket, "]")?;
                    if self.ty(&index)? != Ty::Int { return Err("индекс массива должен быть целым числом".into()); }
                    let value = self.read_statement_expr(StatementForm::Assignment)?;
                    if self.ty(&value)? != Ty::Int { return Err("массивы Ran содержат только целые числа".into()); }
                    let index_ir = self.lower_expr(&index)?;
                    let value_ir = self.lower_expr(&value)?;
                    self.ir.push_str(&format!("ARRAY_SET\t{keyword}\t{index_ir}\t{value_ir}\n"));
                    return Ok(());
                }
                let expr = self.read_statement_expr(StatementForm::Assignment)?;
                let actual = self.ty(&expr)?;
                let expected = self.vars[&keyword];
                if actual != expected { return Err(format!("нельзя присвоить {actual:?} переменной {keyword} типа {expected:?}")); }
                match expected {
                    Ty::Struct(sid) => self.bind_struct_value(&keyword, true, sid, &expr, false, true, 0)?,
                    Ty::Enum(eid) => self.bind_enum_value(&keyword, true, eid, &expr, false, true)?,
                    _ => {
                        let opcode = bind_opcode(expected, false, true)?;
                        let encoded = self.lower_expr(&expr)?;
                        self.ir.push_str(&format!("{opcode}\t{keyword}\t{encoded}\n"));
                    }
                }
            }
            _ => return Err(format!("неизвестная инструкция: {keyword}")),
        }
        Ok(())
    }
    fn expr(&mut self, min_prec: u8) -> Result<Expr, String> {
        if self.expression_depth >= EXPRESSION_DEPTH_LIMIT { return Err("вложенность выражений превышает 128 уровней".into()); }
        self.expression_depth += 1;
        let result = self.expr_with_frontend(min_prec);
        self.expression_depth -= 1;
        result
    }
    fn expr_with_frontend(&mut self, min_prec: u8) -> Result<Expr, String> {
        if self.ran_parser && min_prec == 0 {
            if let Some((expr, end)) = stage1_parser::try_expression(self)? {
                self.pos = end;
                return Ok(expr);
            }
        }
        self.expr_inner(min_prec)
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
            Token::Ident(name) if name == "match" => {
                if self.in_task { return Err("match внутри spawn пока не поддерживается".into()); }
                let prev_allow = self.allow_struct_literal;
                let scrutinee = if self.eat(Token::LParen) {
                    self.allow_struct_literal = true;
                    let value = self.expr(0);
                    self.allow_struct_literal = prev_allow;
                    let value = value?;
                    self.expect(Token::RParen, ")")?;
                    value
                } else {
                    self.allow_struct_literal = false;
                    let value = self.expr(0);
                    self.allow_struct_literal = prev_allow;
                    value?
                };
                self.expect(Token::LBrace, "{")?;
                let mut arms = Vec::new();
                while *self.peek() != Token::RBrace && *self.peek() != Token::Eof {
                    let patterns = self.parse_match_pattern_list()?;
                    self.expect(Token::FatArrow, "=>")?;
                    let value = self.expr(0)?;
                    arms.push(MatchExprArm { patterns, value });
                    if !self.eat(Token::Comma) { break; }
                }
                self.expect(Token::RBrace, "}")?;
                Expr::Match(Box::new(scrutinee), arms)
            }
            Token::LBracket => {
                let mut values = Vec::new();
                if *self.peek() != Token::RBracket {
                    loop {
                        values.push(self.expr(0)?);
                        if !self.eat(Token::Comma) { break; }
                        if *self.peek() == Token::RBracket { break; }
                    }
                }
                self.expect(Token::RBracket, "]")?;
                Expr::Array(values)
            }
            Token::Ident(name) => {
                if self.eat(Token::ColonColon) {
                    let variant = self.ident("имя варианта enum")?;
                    let mut args = Vec::new();
                    if self.eat(Token::LParen) {
                        if *self.peek() != Token::RParen {
                            loop {
                                args.push(self.expr(0)?);
                                if !self.eat(Token::Comma) { break; }
                                if *self.peek() == Token::RParen { break; }
                            }
                        }
                        self.expect(Token::RParen, ")")?;
                    }
                    Expr::EnumInit(name, variant, args)
                } else if self.eat(Token::LParen) {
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
                    self.finish_call(name, args)?
                } else if self.eat(Token::LBracket) {
                    let index = self.expr(0)?;
                    self.expect(Token::RBracket, "]")?;
                    Expr::Index(name, Box::new(index))
                } else if self.eat(Token::Dot) {
                    let mut path = vec![self.ident("имя поля struct")?];
                    while self.eat(Token::Dot) {
                        path.push(self.ident("имя поля struct")?);
                    }
                    if self.eat(Token::LBracket) {
                        let index = self.expr(0)?;
                        self.expect(Token::RBracket, "]")?;
                        Expr::Index(format!("{name}__{}", path.join("__")), Box::new(index))
                    } else {
                        Expr::Field(name, path)
                    }
                } else if self.allow_struct_literal && self.struct_names.contains_key(&name) && self.eat(Token::LBrace) {
                    let mut fields = Vec::new();
                    if *self.peek() != Token::RBrace {
                        loop {
                            let field = self.ident("имя поля struct")?;
                            self.expect(Token::Colon, ":")?;
                            let value = self.expr(0)?;
                            fields.push((field, value));
                            if !self.eat(Token::Comma) { break; }
                            if *self.peek() == Token::RBrace { break; }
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
            let Some((op, precedence)) = binary_operator(self.peek()) else { break; };
            if precedence < min_prec { break; }
            self.take();
            let right = self.expr(precedence + 1)?;
            left = Expr::Binary(Box::new(left), op.to_owned(), Box::new(right));
        }
        Ok(left)
    }
    fn finish_call(&self, name: String, mut args: Vec<Expr>) -> Result<Expr, String> {
        let expr = if name == "alloc_array" {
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
            Expr::Button("__ran_tick".into(), String::new())
        } else if name == "button" {
            if self.in_task { return Err("button нельзя вызывать внутри spawn".into()); }
            if args.len() != 2 { return Err("button ожидает два строковых аргумента: id и подпись".into()); }
            let mut args = args.into_iter();
            let id = match args.next().unwrap() { Expr::Str(value) => value, _ => return Err("первый аргумент button должен быть строковым id".into()) };
            let label = match args.next().unwrap() { Expr::Str(value) => value, _ => return Err("второй аргумент button должен быть строкой".into()) };
            if id.is_empty() || id.len() > 128 || label.is_empty() || label.len() > 512 { return Err("id button: 1–128 байт, подпись: 1–512 байт".into()); }
            if id.starts_with("__ran_") { return Err("префикс id __ran_ зарезервирован host-приложением".into()); }
            Expr::Button(id, label)
        } else { Expr::Call(name, args) };
        Ok(expr)
    }
    fn ty(&self, expr: &Expr) -> Result<Ty, String> {
        self.ty_in(expr, None)
    }
    fn ty_in(&self, expr: &Expr, extra: Option<&HashMap<String, Ty>>) -> Result<Ty, String> {
        match expr {
            Expr::Int(_) => Ok(Ty::Int),
            Expr::Float(_) => Ok(Ty::F64),
            Expr::Array(values) => {
                for value in values { if self.ty_in(value, extra)? != Ty::Int { return Err("массивы Ran пока содержат только целые числа".into()); } }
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
                    if self.ty_in(value, extra)? != expected { return Err(format!("поле {name}.{field} имеет неверный тип")); }
                }
                Ok(Ty::Struct(id))
            }
            Expr::Field(root, path) => self.resolve_field_path(root, path, extra),
            Expr::EnumInit(enum_name, variant_name, args) => {
                let id = *self.enum_names.get(enum_name).ok_or_else(|| format!("неизвестный enum {enum_name}"))?;
                let def = &self.enum_defs[id];
                if def.variants.is_empty() { return Err(format!("enum {enum_name} должен быть объявлен до использования")); }
                let variant = def.variants.iter().find(|variant| variant.name == *variant_name)
                    .ok_or_else(|| format!("в enum {enum_name} нет варианта {variant_name}"))?;
                if args.len() != variant.fields.len() {
                    return Err(format!("{enum_name}::{variant_name} ожидает {} аргумент(а/ов), получено {}", variant.fields.len(), args.len()));
                }
                for (arg, &expected) in args.iter().zip(&variant.fields) {
                    let actual = self.ty_in(arg, extra)?;
                    if actual != expected {
                        return Err(format!("аргумент {enum_name}::{variant_name} имеет неверный тип: ожидался {}, получен {}", encode_ty(expected), encode_ty(actual)));
                    }
                }
                Ok(Ty::Enum(id))
            }
            Expr::Match(scrutinee, arms) => {
                if arms.is_empty() { return Err("выражение match должно содержать хотя бы одну ветку".into()); }
                let scrut_ty = self.ty_in(scrutinee, extra)?;
                if !matches!(scrut_ty, Ty::Int | Ty::Bool | Ty::Str | Ty::Enum(_)) {
                    return Err("match поддерживает только типы i64, bool, str и enum".into());
                }
                let mut coverage = MatchCoverage {
                    has_wildcard: false, seen_true: false, seen_false: false,
                    seen_variants: HashSet::new(), seen_ints: HashSet::new(), seen_strs: HashSet::new(),
                };
                let mut result_ty: Option<Ty> = None;
                for arm in arms {
                    let bindings = self.validate_match_arm_patterns(scrut_ty, &arm.patterns, &mut coverage, extra)?;
                    let arm_ty = if bindings.is_empty() {
                        self.ty_in(&arm.value, extra)?
                    } else {
                        let mut merged = extra.cloned().unwrap_or_default();
                        for (bind_name, _, _, fty) in bindings {
                            merged.insert(bind_name, fty);
                        }
                        self.ty_in(&arm.value, Some(&merged))?
                    };
                    match arm_ty {
                        Ty::Int | Ty::F64 | Ty::Bool | Ty::Str => {}
                        Ty::Enum(eid) if !self.enum_defs[eid].has_payload => {}
                        _ => return Err("выражение match может возвращать только i64, f64, bool, str или простой enum".into()),
                    }
                    if let Some(expected) = result_ty {
                        if arm_ty != expected {
                            return Err(format!("все ветки выражения match должны возвращать один тип: ожидался {}, получен {}", encode_ty(expected), encode_ty(arm_ty)));
                        }
                    } else {
                        result_ty = Some(arm_ty);
                    }
                }
                self.check_match_exhaustiveness(scrut_ty, &coverage, true)?;
                Ok(result_ty.unwrap())
            }
            Expr::AllocArray(length) => { if self.ty_in(length, extra)? == Ty::Int { Ok(Ty::IntArray) } else { Err("alloc_array принимает длину i64".into()) } }
            Expr::ArrayLength(array) => { if self.ty_in(array, extra)? == Ty::IntArray { Ok(Ty::Int) } else { Err("array_len ожидает [i64]".into()) } }
            Expr::Index(name, index) => {
                let target_ty = extra.and_then(|map| map.get(name)).or_else(|| self.vars.get(name));
                if target_ty != Some(&Ty::IntArray) { return Err(format!("{name} не является массивом чисел")); }
                if self.ty_in(index, extra)? != Ty::Int { return Err("индекс массива должен быть целым числом".into()); }
                Ok(Ty::Int)
            }
            Expr::Bool(_) => Ok(Ty::Bool),
            Expr::Str(_) => Ok(Ty::Str),
            Expr::Var(name) => extra.and_then(|map| map.get(name)).or_else(|| self.vars.get(name)).copied().ok_or_else(|| format!("необъявленная переменная: {name}")),
            Expr::Button(_, _) | Expr::JoystickActive(_) => Ok(Ty::Bool),
            Expr::JoystickX(_) | Expr::JoystickY(_) => Ok(Ty::Int),
            Expr::Call(name, args) => {
                if let Some(params) = self.function_params.get(name) {
                    if args.len() != params.len() { return Err(format!("{name} ожидает {} аргументов, получено {}", params.len(), args.len())); }
                    for (argument, (param, expected)) in args.iter().zip(params) {
                        let actual = self.ty_in(argument, extra)?;
                        if actual != *expected { return Err(format!("аргумент {param} функции {name}: ожидался {}, получен {:?}", encode_ty(*expected), actual)); }
                    }
                    return self.function_returns.get(name).copied().flatten().ok_or_else(|| format!("void-функция {name} не возвращает значение"));
                }
                if let Some((module, expected, result)) = builtin_signature(name) {
                    if !self.std_modules.contains(module) { return Err(format!("{name} требует import \"{module}\";")); }
                    if args.len() != expected.len() { return Err(format!("{name} ожидает {} аргумент(а/ов), получено {}", expected.len(), args.len())); }
                    for (index, (argument, expected)) in args.iter().zip(expected.iter()).enumerate() {
                        let actual = self.ty_in(argument, extra)?;
                        if actual != *expected { return Err(format!("аргумент {} функции {name}: ожидался {}, получен {}", index + 1, encode_ty(*expected), encode_ty(actual))); }
                    }
                    return Ok(result);
                }
                let function = self.ffi_functions.get(name).ok_or_else(|| format!("необъявленная внешняя функция: {name}"))?;
                if args.len() != function.params.len() { return Err(format!("{name} ожидает {} аргументов, получено {}", function.params.len(), args.len())); }
                for (argument, expected) in args.iter().zip(&function.params) {
                    let expected_type = match expected { FfiParam::I64 => Ty::Int, FfiParam::CStr => Ty::Str };
                    if self.ty_in(argument, extra)? != expected_type { return Err(format!("неверный тип аргумента при вызове {name}; ожидался {expected_type:?}")); }
                }
                Ok(Ty::Int)
            }
            Expr::Unsafe(value) => self.ty_in(value, extra),
            Expr::Unary(op, value) => {
                let actual = self.ty_in(value, extra)?;
                if *op == "UNARY_NEG" && matches!(actual, Ty::Int | Ty::F64) { Ok(actual) }
                else if *op == "LOGICAL_NOT" && actual == Ty::Bool { Ok(Ty::Bool) }
                else { Err(format!("оператор {} не поддерживает тип {}", if *op == "UNARY_NEG" { "-" } else { "!" }, encode_ty(actual))) }
            }
            Expr::Binary(left, op, right) => {
                let left_type = self.ty_in(left, extra)?;
                let right_type = self.ty_in(right, extra)?;
                match op.as_str() {
                    "&&" | "||" if contains_ffi_call(left) || contains_ffi_call(right) => Err(format!("FFI-вызовы в логических выражениях пока запрещены до реализации short-circuit для {op}")),
                    "&&" | "||" if contains_button(left) || contains_button(right) => Err(format!("button нужно проверять отдельно в if для корректного события: {op}")),
                    "&&" | "||" if left_type == Ty::Bool && right_type == Ty::Bool => Ok(Ty::Bool),
                    "&&" | "||" => Err(format!("оператор {op} требует два значения bool")),
                    "==" | "!=" if left_type == right_type && matches!(left_type, Ty::Int | Ty::F64 | Ty::Bool | Ty::Str) => Ok(Ty::Bool),
                    "==" | "!=" if left_type == right_type && matches!(left_type, Ty::Enum(eid) if !self.enum_defs[eid].has_payload) => Ok(Ty::Bool),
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
                let temp = format!("__ran_call_{}", self.temp_count);
                self.temp_count += 1;
                if self.vars.contains_key(&temp) { return Err("конфликт временной переменной компилятора".into()); }
                self.vars.insert(temp.clone(), return_type);
                self.mutable_vars.insert(temp.clone());
                let (opcode, default) = match return_type {
                    Ty::Int | Ty::Enum(_) => ("LET_I", "N0"),
                    Ty::F64 => ("LET_F", "D0000000000000000"),
                    Ty::Bool => ("LET_B", "Bfalse"),
                    Ty::Str => ("LET_S", "S"),
                    _ => return Err("функции пока могут возвращать только i64, f64, bool, str или простой enum".into()),
                };
                self.ir.push_str(&format!("{opcode}\t{temp}\t{default}\n"));
                let call_opcode = match return_type { Ty::Int | Ty::Enum(_) => "CALL_RET_I", Ty::F64 => "CALL_RET_F", Ty::Bool => "CALL_RET_B", Ty::Str => "CALL_RET_S", _ => unreachable!() };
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
            Expr::Field(root, path) => Ok(format!("V{root}__{}", path.join("__"))),
            Expr::EnumInit(enum_name, variant_name, _) => {
                let id = *self.enum_names.get(enum_name).ok_or_else(|| format!("неизвестный enum {enum_name}"))?;
                let def = &self.enum_defs[id];
                if def.has_payload {
                    return Err(format!("enum {enum_name} с полями должен использоваться при объявлении/присваивании переменной или в match"));
                }
                let vidx = def.variants.iter().position(|variant| variant.name == *variant_name)
                    .ok_or_else(|| format!("в enum {enum_name} нет варианта {variant_name}"))?;
                Ok(format!("N{vidx}"))
            }
            Expr::Match(scrutinee, arms) => {
                let result_ty = self.ty(expr)?;
                let scrut_ty = self.ty(scrutinee)?;
                let result_temp = format!("__ran_match_res_{}", self.temp_count);
                self.temp_count += 1;
                let let_op = bind_opcode(result_ty, false, false)?;
                let set_op = bind_opcode(result_ty, false, true)?;
                let default_val = default_ir_for_ty(result_ty)?;
                self.vars.insert(result_temp.clone(), result_ty);
                self.mutable_vars.insert(result_temp.clone());
                self.ir.push_str(&format!("{let_op}\t{result_temp}\t{default_val}\n"));
                let (tag_var, payload_base) = self.lower_match_scrutinee(scrutinee, scrut_ty)?;
                let end_label = self.label_count;
                self.label_count += 1;
                for arm in arms {
                    let next_label = self.label_count;
                    self.label_count += 1;
                    if let Some(cond) = self.match_arm_condition(scrut_ty, &tag_var, &arm.patterns) {
                        self.ir.push_str(&format!("JUMP_IF_FALSE\t{cond}\tL{next_label}\n"));
                    }
                    self.ir.push_str("SCOPE_BEGIN\n");
                    let outer_vars = self.vars.clone();
                    let outer_mutable = self.mutable_vars.clone();
                    if let (Some(ref base), Ty::Enum(eid)) = (&payload_base, scrut_ty) {
                        if let Some(MatchPattern::EnumVariant(_, variant_name, bindings)) = arm.patterns.first() {
                            if let Some((vidx, vdef)) = self.enum_defs[eid].variants.iter().enumerate().find(|(_, v)| v.name == *variant_name) {
                                let field_types = vdef.fields.clone();
                                for (fi, (bind_name, fty)) in bindings.iter().zip(field_types).enumerate() {
                                    if bind_name == "_" { continue; }
                                    let opcode = bind_opcode(fty, false, false)?;
                                    self.vars.insert(bind_name.clone(), fty);
                                    self.ir.push_str(&format!("{opcode}\t{bind_name}\tV{base}__v{vidx}_{fi}\n"));
                                }
                            }
                        }
                    }
                    let val_ir = self.lower_expr(&arm.value)?;
                    self.ir.push_str(&format!("{set_op}\t{result_temp}\t{val_ir}\n"));
                    self.vars = outer_vars;
                    self.mutable_vars = outer_mutable;
                    self.ir.push_str(&format!("SCOPE_END\nJUMP\tL{end_label}\nLABEL\tL{next_label}\n"));
                }
                self.ir.push_str(&format!("LABEL\tL{end_label}\n"));
                Ok(format!("V{result_temp}"))
            }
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
            Expr::Field(root, path) => out.push(format!("V{root}__{}", path.join("__"))),
            Expr::EnumInit(_, _, _) => unreachable!("enum initializers are lowered by lower_expr"),
            Expr::Match(_, _) => unreachable!("match expressions are lowered by lower_expr"),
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
    value.ends_with(".rn") && !value.starts_with('/') && !value.contains('\\') && !value.contains(':')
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
        Expr::Var(_) | Expr::Index(_, _) => true,
        Expr::AllocArray(index) | Expr::ArrayLength(index) => contains_variable(index),
        Expr::Field(_, _) => true,
        Expr::StructInit(_, fields) => fields.iter().any(|(_, value)| contains_variable(value)),
        Expr::EnumInit(_, _, args) => args.iter().any(contains_variable),
        Expr::Match(scrutinee, arms) => contains_variable(scrutinee) || arms.iter().any(|arm| contains_variable(&arm.value)),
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
        Expr::EnumInit(_, _, args) => args.iter().any(contains_ffi_call),
        Expr::Match(scrutinee, arms) => contains_ffi_call(scrutinee) || arms.iter().any(|arm| contains_ffi_call(&arm.value)),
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
        Expr::EnumInit(_, _, args) => args.iter().any(contains_button),
        Expr::Match(scrutinee, arms) => contains_button(scrutinee) || arms.iter().any(|arm| contains_button(&arm.value)),
        Expr::Field(_, _) | Expr::Int(_) | Expr::Float(_) | Expr::Bool(_) | Expr::Str(_) | Expr::Var(_) => false,
    }
}
fn hex(bytes: &[u8]) -> String {
    const DIGITS: &[u8; 16] = b"0123456789abcdef";
    let mut result = String::with_capacity(bytes.len() * 2);
    for &byte in bytes { result.push(DIGITS[(byte >> 4) as usize] as char); result.push(DIGITS[(byte & 15) as usize] as char); }
    result
}
#[derive(Clone, Copy, Default)]
pub(crate) enum Frontend {
    #[default]
    Rust,
    #[allow(dead_code)] // Selected by the CLI; the embedding API keeps the bootstrap lexer.
    RanLexer,
    #[allow(dead_code)] // Selected by the CLI.
    RanParser,
}

pub(crate) fn compile(src: &str) -> Result<String, String> {
    compile_with_frontend(src, Frontend::Rust)
}

pub(crate) fn compile_with_frontend(src: &str, frontend: Frontend) -> Result<String, String> {
    // MinGW executables and some Windows embedding hosts have a small main
    // stack. Give the recursive parser room to reach its explicit limits
    // rather than aborting the process before it can report a source error.
    #[cfg(windows)]
    {
        std::thread::scope(|scope| {
            std::thread::Builder::new().name("ran-frontend".into()).stack_size(8 * 1024 * 1024)
                .spawn_scoped(scope, || compile_inner(src, frontend))
                .map_err(|error| format!("не удалось запустить фронтенд Ran: {error}"))?
                .join().map_err(|_| "внутренняя ошибка фронтенда Ran".to_owned())?
        })
    }
    #[cfg(not(windows))]
    compile_inner(src, frontend)
}

fn compile_inner(src: &str, frontend: Frontend) -> Result<String, String> {
    if src.len() > 16 * 1024 * 1024 { return Err("исходный файл превышает ограничение 16 МиБ".into()); }
    let mut standard_modules = HashSet::new();
    let mut source = String::with_capacity(src.len());
    let source_lines: Vec<String> = src.lines().map(str::to_owned).collect();
    for (idx, line) in src.lines().enumerate() {
        let line_no = idx + 1;
        match parse_import_line(line).map_err(|err| format!("строка {line_no}, столбец 1: {err}"))? {
            Some(module @ ("fs" | "json" | "math" | "time" | "text" | "process")) => {
                standard_modules.insert(module.to_owned());
                source.push('\n');
            }
            Some(module) => return Err(format!("строка {line_no}, столбец 1: неизвестный стандартный модуль {module}; файловые include нужно загружать как проектный файл")),
            None => { source.push_str(line); source.push('\n'); }
        }
    }
    let (tokens, spans) = match frontend {
        Frontend::Rust => lex_with_spans(&source),
        Frontend::RanLexer | Frontend::RanParser => stage1_lexer::lex_with_spans(&source),
    }?;
    let ran_parser = matches!(frontend, Frontend::RanParser);
    let layout = if ran_parser { stage1_declarations::parse(&tokens)? } else { None };
    Parser {
        tokens, spans, source_lines, pos: 0, std_modules: standard_modules, loop_stack: Vec::new(), scope_depth: 0,
        vars: HashMap::new(), mutable_vars: HashSet::new(), ffi_functions: HashMap::new(),
        function_names: HashSet::new(), function_params: HashMap::new(), function_returns: HashMap::new(),
        struct_names: HashMap::new(), struct_defs: Vec::new(),
        enum_names: HashMap::new(), enum_defs: Vec::new(),
        defer_scopes: Vec::new(), defer_depth: 0, defer_loop_bases: Vec::new(),
        allow_struct_literal: true, ran_parser, layout,
        current_function: None, function_return_count: 0, temp_count: 0, unsafe_depth: 0,
        ir: "RAN_IR_V1\n".into(), task_count: 0, in_task: false, saw_return: false,
        expression_depth: 0, statement_depth: 0, game_count: 0, label_count: 0, pixel_rect_count: 0, box3d_count: 0,
    }.parse()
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

#[derive(Clone)]
struct SourceOrigin {
    file: std::sync::Arc<PathBuf>,
    line: usize,
}

#[derive(Default)]
pub(crate) struct ProjectSource {
    pub(crate) text: String,
    origins: Vec<Option<SourceOrigin>>,
    eof: Option<SourceOrigin>,
}

impl ProjectSource {
    // Keep the embedding API's existing diagnostic format; the CLI maps its
    // flattened source coordinates back to the original project file.
    pub(crate) fn diagnostic(&self, entry: &Path, error: &str) -> String {
        let format = || -> Option<String> {
            let (line, tail) = error.strip_prefix("строка ")?.split_once(", столбец ")?;
            let (col, message) = tail.split_once(": ")?;
            let line = line.parse::<usize>().ok()?;
            let col = col.parse::<usize>().ok()?;
            let index = line.checked_sub(1)?;
            let origin = self.origins.get(index).and_then(Option::as_ref).or_else(|| {
                if index >= self.origins.len() { self.eof.as_ref() } else { None }
            })?;
            let mut result = format!("{}:{}:{}: {}", origin.file.display(), origin.line, col, message.lines().next()?);
            if let Some(source) = self.text.lines().nth(index) {
                let width = origin.line.to_string().len();
                let heading = &source[..source.char_indices().nth(col.saturating_sub(1)).map_or(source.len(), |(offset, _)| offset)];
                let caret: String = heading.chars().map(|c| if c == '\t' { '\t' } else { ' ' }).collect();
                result.push_str(&format!("\n  {} | {source}\n  {:width$} | {caret}^", origin.line, ""));
            }
            Some(result)
        };
        format().unwrap_or_else(|| format!("{}: {error}", entry.display()))
    }
}

fn expand_project_file(
    file: &Path,
    project_root: &Path,
    is_root: bool,
    visiting: &mut Vec<PathBuf>,
    visited: &mut HashSet<PathBuf>,
    modules: &mut Vec<ProjectSource>,
    total_bytes: &mut usize,
) -> Result<ProjectSource, String> {
    let canonical = file.canonicalize().map_err(|error| format!("не удалось открыть импорт {}: {error}", file.display()))?;
    if !canonical.starts_with(project_root) {
        return Err(format!("импорт выходит за пределы проекта: {}", file.display()));
    }
    if visiting.contains(&canonical) {
        return Err(format!("цикл импортов обнаружен в {}", canonical.display()));
    }
    if !is_root && !matches!(canonical.extension().and_then(|ext| ext.to_str()), Some("rn" | "rh")) {
        return Err(format!("поддерживаются только импорты .rn и .rh: {}", canonical.display()));
    }
    if !is_root && visited.contains(&canonical) { return Ok(ProjectSource::default()); }
    if visited.len() >= MAX_PROJECT_MODULES { return Err("проект превышает лимит 64 файлов".into()); }
    let file_size = fs::metadata(&canonical).map_err(|error| format!("{}: {error}", canonical.display()))?.len();
    if file_size > MAX_PROJECT_SOURCE_BYTES as u64 || (*total_bytes as u64).saturating_add(file_size) > MAX_PROJECT_SOURCE_BYTES as u64 {
        return Err("суммарный размер файлов проекта превышает 16 МиБ".into());
    }
    let source = fs::read_to_string(&canonical).map_err(|error| format!("{}: {error}", canonical.display()))?;
    *total_bytes = total_bytes.checked_add(source.len()).ok_or_else(|| "слишком большой проект".to_owned())?;
    visiting.push(canonical.clone());
    let mut body = ProjectSource::default();
    let origin_file = std::sync::Arc::new(canonical.clone());
    for (index, line) in source.lines().enumerate() {
        let origin = SourceOrigin { file: origin_file.clone(), line: index + 1 };
        let context = |error| format!("{}:{}:1: {error}", origin.file.display(), origin.line);
        match parse_import_line(line).map_err(context)? {
            Some(import @ ("json" | "fs" | "math" | "time" | "text" | "process")) => {
                body.text.push_str("import \"");
                body.text.push_str(import);
                body.text.push_str("\";\n");
                body.origins.push(Some(origin));
            }
            Some(import) => {
                let relative = Path::new(import);
                if import.contains('\\') || import.contains(':') || relative.is_absolute() || relative.components().any(|part| matches!(part, std::path::Component::ParentDir | std::path::Component::RootDir | std::path::Component::Prefix(_))) {
                    return Err(context(format!("путь import должен оставаться внутри проекта: {import}")));
                }
                let imported_path = match import {
                    "aabb" => project_root.join("include/aabb.rh"),
                    "box2d" => project_root.join("include/box2d.rh"),
                    "box3d" => project_root.join("include/box3d.rh"),
                    _ if import.starts_with("include/") => project_root.join(relative),
                    _ => canonical.parent().unwrap_or(project_root).join(relative),
                };
                let imported_body = expand_project_file(&imported_path, project_root, false, visiting, visited, modules, total_bytes)
                    .map_err(|error| format!("{error}\n  импорт из {}:{}", origin.file.display(), origin.line))?;
                if !imported_body.text.is_empty() { modules.push(imported_body); }
            }
            None => { body.text.push_str(line); body.text.push('\n'); body.origins.push(Some(origin)); }
        }
    }
    visiting.pop();
    visited.insert(canonical);
    body.eof = Some(SourceOrigin { file: origin_file, line: source.lines().count() + 1 });
    Ok(body)
}

pub(crate) fn load_mapped_project(path: &Path) -> Result<ProjectSource, String> {
    let root_file = path.canonicalize().map_err(|error| format!("{}: {error}", path.display()))?;
    let mut project_root = root_file.parent().ok_or_else(|| "не удалось определить корень проекта".to_owned())?.to_path_buf();
    for ancestor in root_file.ancestors().skip(1) {
        if ancestor.join("main.rn").is_file() && ancestor.join("include").is_dir() { project_root = ancestor.to_path_buf(); break; }
    }
    let mut visiting = Vec::new();
    let mut visited = HashSet::new();
    let mut modules = Vec::new();
    let mut total_bytes = 0usize;
    let root_source = expand_project_file(&root_file, &project_root, true, &mut visiting, &mut visited, &mut modules, &mut total_bytes)?;
    let mut project = ProjectSource::default();
    for module in modules {
        project.text.push_str(&module.text);
        project.text.push('\n');
        project.origins.extend(module.origins);
        project.origins.push(None);
    }
    project.text.push_str(&root_source.text);
    project.origins.extend(root_source.origins);
    project.eof = root_source.eof;
    Ok(project)
}

#[allow(dead_code)] // The C embedding API still returns flattened source.
pub(crate) fn load_project_source(path: &Path) -> Result<String, String> {
    Ok(load_mapped_project(path)?.text)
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

#[allow(dead_code)]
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
    use super::{compile, load_project_source, run_source, run_source_checked, run_source_with_event};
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
        assert_eq!(run_source(include_str!("../examples/manual_memory.rn")).unwrap(), "43\n7\n3\n");
    }

    #[test]
    fn json_and_filesystem_standard_modules_work() {
        let path = std::env::temp_dir().join(format!("ran-json-fs-{}-{}.json", std::process::id(), SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_nanos()));
        let path = path.to_string_lossy().replace('\\', "/");
        let source = include_str!("../examples/json_fs.rn").replace("player-save.json", &path);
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
        let output = run_source(include_str!("../examples/float_math.rn")).unwrap();
        let lines: Vec<&str> = output.lines().collect();
        assert_eq!(&lines[..3], &["3", "0", "1"]);
        assert!((lines[3].parse::<f64>().unwrap() - std::f64::consts::FRAC_PI_4).abs() < 1e-12);
        assert_eq!(&lines[4..], &["true", "true", "true"]);
    }

    #[test]
    fn aabb_examples_import_helpers_and_stop_at_walls() {
        let source_2d = load_project_source(Path::new("examples/aabb_2d.rn")).unwrap();
        let output_2d = run_source(&source_2d).unwrap();
        assert!(output_2d.starts_with("2\n4\nclear\n"));
        assert!(output_2d.contains("PIXEL_RECT\t2\t4\t2\t2\t00ff00"), "{output_2d:?}");

        let source_3d = load_project_source(Path::new("examples/aabb_3d.rn")).unwrap();
        let output_3d = run_source(&source_3d).unwrap();
        assert!(output_3d.starts_with("3\n6\n5\nfalse\n"));
        assert!(output_3d.contains("SCENE3D\t16\t16\t16"));
        assert!(output_3d.contains("BOX3D\t3\t6\t5\t2\t2\t2\t00ff00"));
    }

    #[test]
    fn physics_imports_expose_the_native_box_engines() {
        let box2d_source = load_project_source(Path::new("examples/box2d_physics.rn")).unwrap();
        let box2d_ir = compile(&box2d_source).unwrap();
        assert!(box2d_ir.contains("FFI_DECL\trn_box2d_world_create\ti64,i64\t72616e5f70687973696373\n"));
        assert!(box2d_ir.contains("CALL_RET_I\tbox2d_world_create"));

        let box3d_source = load_project_source(Path::new("examples/box3d_physics.rn")).unwrap();
        let box3d_ir = compile(&box3d_source).unwrap();
        assert!(box3d_ir.contains("FFI_DECL\trn_box3d_world_create\ti64,i64,i64\t72616e5f70687973696373\n"));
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
    fn mini_fps_example_compiles_with_camera_and_controls() {
        assert_eq!(include_str!("../test/capsule_shooter.rn"), include_str!("../examples/capsule_shooter.rn"));
        let output = run_source(include_str!("../examples/capsule_shooter.rn")).unwrap();
        assert!(output.contains("\u{1e}SCENE3D\t16\t5\t16\n"));
        assert!(output.contains("\u{1e}CAMERA3D\t3\t2\t3\t0\n"));
        assert!(output.contains("\u{1e}JOYSTICK\t150\t700\t112\t6d6f7665\n"));
        assert!(output.contains("\u{1e}BUTTON\t6a756d70\t4a554d50\n"));
        assert!(output.contains("\u{1e}BUTTON\t66697265\t46495245\n"));
        let turned = super::runtime::run_source_with_event(include_str!("../examples/capsule_shooter.rn"), Some("__ran_joy__:6c6f6f6b:100:0:1")).unwrap();
        assert!(turned.contains("\u{1e}CAMERA3D\t3\t2\t3\t100\n"));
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
    fn tick_is_a_hidden_host_event_and_snake_3d_emits_a_scene() {
        let source = "fn main() { if (tick()) { print(1); } scene3d(3, 4, 5); box3d(0, 0, 0, 1, 1, 1, 0xff00ff); }";
        let initial = run_source_with_event(source, None).unwrap();
        assert!(!initial.contains("__ran_tick"));
        assert!(initial.contains("\x1eSCENE3D\t3\t4\t5\n"));
        let stepped = run_source_with_event(source, Some("__ran_tick")).unwrap();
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
        assert!(compile(source).unwrap_err().contains("требует import \"include/new_year.rh\""));
    }

    #[test]
    fn new_year_demo_emits_native_tree_and_snow_protocol_commands() {
        let source = load_project_source(Path::new("test/new_year_demo.rn")).unwrap();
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
        let root = std::env::temp_dir().join(format!("ran-import-test-{}-{unique}", std::process::id()));
        fs::create_dir_all(root.join("include")).unwrap();
        fs::write(root.join("main.rn"), "imp \"include/api.rh\";\nfn main() { print(42); }\n").unwrap();
        fs::write(root.join("include/api.rh"), "unsafe extern \"C\" { fn strlen(value: *const u8) -> i64; }\n").unwrap();
        let expanded = load_project_source(&root.join("main.rn")).unwrap();
        let ir = compile(&expanded).unwrap();
        assert!(ir.contains("FFI_DECL\tstrlen\t"));
        fs::write(root.join("include/api.rh"), "import \"loop.rh\";\n").unwrap();
        fs::write(root.join("include/loop.rh"), "import \"api.rh\";\n").unwrap();
        assert!(load_project_source(&root.join("main.rn")).unwrap_err().contains("цикл импортов"));
        fs::remove_dir_all(root).unwrap();
    }

    #[test]
    fn recursive_functions_support_direct_and_mutual_recursion() {
        let source = r#"
            let mut visits = 0;
            fn fib(n: i64) -> i64 {
                visits = visits + 1;
                if (n <= 1) { return n; }
                let a = fib(n - 1);
                let b = fib(n - 2);
                return a + b;
            }
            fn fact(n: i64) -> i64 {
                if (n <= 1) { return 1; }
                return n * fact(n - 1);
            }
            fn is_even(n: i64) -> bool {
                if (n == 0) { return true; }
                return is_odd(n - 1);
            }
            fn is_odd(n: i64) -> bool {
                if (n == 0) { return false; }
                return is_even(n - 1);
            }
            fn main() {
                print(fib(10));
                print(visits);
                print(fact(6));
                print(is_even(8));
                print(is_odd(8));
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "55\n177\n720\ntrue\nfalse\n");
    }

    #[test]
    fn recursion_depth_limit_protects_interpreter_stack() {
        let source = r#"
            fn loop_forever(n: i64) -> i64 {
                return loop_forever(n + 1);
            }
            fn main() {
                print(loop_forever(0));
            }
        "#;
        let error = run_source(source).unwrap_err();
        assert!(error.contains("глубина рекурсии"), "{error}");
    }

    #[test]
    fn nested_structs_support_chained_fields_copying_and_nested_arrays() {
        let source = r#"
            struct Vec2 { x: i64, y: i64 }
            struct Rect { origin: Vec2, size: Vec2 }
            struct Palette { slots: [i64] }
            struct Scene { bounds: Rect, palette: Palette }
            fn main() {
                let mut scene = Scene {
                    bounds: Rect {
                        origin: Vec2 { x: 2, y: 3 },
                        size: Vec2 { x: 10, y: 20 },
                    },
                    palette: Palette { slots: [4, 8, 15] },
                };
                scene.bounds.origin.x = scene.bounds.origin.x + 5;
                let saved = scene.bounds.origin;
                scene.bounds.origin = Vec2 { x: 100, y: 200 };
                scene.palette.slots[1] = 42;
                print(saved.x);
                print(saved.y);
                print(scene.bounds.origin.x);
                print(scene.bounds.size.y);
                print(scene.palette.slots[1]);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "7\n3\n100\n20\n42\n");
    }

    #[test]
    fn nested_structs_enforce_mutability_and_type_checks() {
        let immutable = r#"
            struct Vec2 { x: i64, y: i64 }
            struct Boxed { pos: Vec2 }
            fn main() {
                let b = Boxed { pos: Vec2 { x: 1, y: 2 } };
                b.pos.x = 3;
            }
        "#;
        assert!(compile(immutable).unwrap_err().contains("неизменяемую переменную b"));

        let mismatch = r#"
            struct A { x: i64 }
            struct B { x: i64 }
            struct Holder { item: A }
            fn main() {
                let h = Holder { item: B { x: 1 } };
            }
        "#;
        assert!(compile(mismatch).unwrap_err().contains("неверный тип"));
    }

    #[test]
    fn unit_enums_work_in_variables_functions_structs_and_match() {
        let source = r#"
            enum Dir { North, South, East, West }
            struct Walker { dir: Dir, steps: i64 }
            fn opposite(d: Dir) -> Dir {
                return match d {
                    Dir::North => Dir::South,
                    Dir::South => Dir::North,
                    Dir::East => Dir::West,
                    Dir::West => Dir::East,
                };
            }
            fn axis_code(d: Dir) -> i64 {
                return match d {
                    Dir::North | Dir::South => 1,
                    Dir::East | Dir::West => 2,
                };
            }
            fn main() {
                let mut w = Walker { dir: Dir::North, steps: 3 };
                let opp = opposite(w.dir);
                print(opp == Dir::South);
                print(opp != Dir::North);
                print(axis_code(opp));
                w.dir = Dir::West;
                match w.dir {
                    Dir::North | Dir::South => { print("vertical"); }
                    Dir::East => { print("east"); }
                    Dir::West => { print("west"); }
                }
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "true\ntrue\n1\nwest\n");
    }

    #[test]
    fn payload_enums_support_tagged_data_destructuring_and_reassignment() {
        let source = r#"
            enum Shape {
                Empty,
                Circle(f64),
                Rect(i64, i64),
            }
            struct Node { shape: Shape }
            fn main() {
                let mut s = Shape::Circle(2.5);
                let label_a = match s {
                    Shape::Empty => "empty",
                    Shape::Circle(_) => "circle",
                    Shape::Rect(_, _) => "rect",
                };
                print(label_a);
                s = Shape::Rect(6, 7);
                let area = match s {
                    Shape::Empty => 0,
                    Shape::Circle(_) => 1,
                    Shape::Rect(w, h) => w * h,
                };
                print(area);
                let node = Node { shape: Shape::Circle(4.0) };
                match node.shape {
                    Shape::Empty => { print(0.0); }
                    Shape::Circle(r) => { print(r * 2.0); }
                    Shape::Rect(w, h) => { print(w + h); }
                }
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "circle\n42\n8\n");
    }

    #[test]
    fn match_supports_scalar_patterns_negative_ints_and_checks_exhaustiveness() {
        let source = r#"
            fn classify(n: i64) -> str {
                return match n {
                    -1 => "neg",
                    0 | 1 => "small",
                    _ => "big",
                };
            }
            fn main() {
                print(classify(-1));
                print(classify(1));
                print(classify(9));
                let ok = match "ran" {
                    "ran" => true,
                    _ => false,
                };
                print(ok);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "neg\nsmall\nbig\ntrue\n");

        let non_exhaustive = r#"
            enum Light { Red, Yellow, Green }
            fn main() {
                let l = Light::Red;
                match l {
                    Light::Red => { print(1); }
                }
            }
        "#;
        assert!(compile(non_exhaustive).unwrap_err().contains("не покрывает все варианты"));

        let missing_wildcard = r#"
            fn main() {
                let x = match 5 {
                    5 => 1,
                };
            }
        "#;
        assert!(compile(missing_wildcard).unwrap_err().contains("ветку по умолчанию _"));

        let duplicate_variant = r#"
            enum Bit { Zero, One }
            fn main() {
                let b = Bit::Zero;
                match b {
                    Bit::Zero => { print(0); }
                    Bit::Zero => { print(1); }
                    Bit::One => { print(2); }
                }
            }
        "#;
        assert!(compile(duplicate_variant).unwrap_err().contains("повторно"));
    }

    #[test]
    fn defer_runs_lifo_across_blocks_loops_early_return_and_recursion() {
        let source = r#"
            fn read_and_cleanup(value: i64) -> i64 {
                let mut buf = alloc_array(2);
                defer free(buf);
                buf[0] = value;
                buf[1] = value + 10;
                if (value > 0) {
                    return buf[0] + buf[1];
                }
                return 0;
            }
            fn countdown(n: i64) {
                if (n <= 0) { return; }
                defer print(n);
                countdown(n - 1);
            }
            fn main() {
                {
                    defer print(1);
                    defer { print(2); }
                    print(0);
                }
                let mut sum = 0;
                for (let mut i = 0; i < 4; i = i + 1) {
                    defer { sum = sum + 10; }
                    if (i == 1) { continue; }
                    if (i == 3) { break; }
                    sum = sum + i;
                }
                print(sum);
                print(read_and_cleanup(5));
                countdown(3);
            }
        "#;
        assert_eq!(run_source(source).unwrap(), "0\n2\n1\n42\n20\n1\n2\n3\n");
    }

    #[test]
    fn defer_rejects_return_spawn_and_escaping_break() {
        let bad_return = "fn main() { defer { return; } }";
        assert!(compile(bad_return).unwrap_err().contains("return нельзя использовать внутри defer"));

        let bad_spawn = "fn main() { defer { spawn { print(1); } } }";
        assert!(compile(bad_spawn).unwrap_err().contains("spawn нельзя использовать внутри defer"));

        let bad_break = "fn main() { for (let mut i = 0; i < 3; i = i + 1) { defer { break; } } }";
        assert!(compile(bad_break).unwrap_err().contains("внутри defer"));
    }

    #[test]
    fn diagnostics_report_exact_line_column_and_source_snippet() {
        let type_source = "import \"math\";\nfn main() {\n    let x = \"oops\" + 1;\n}\n";
        let type_err = compile(type_source).unwrap_err();
        assert!(type_err.contains("строка 3, столбец"), "ожидалась точная строка 3 после import: {type_err}");
        assert!(type_err.contains("let x = \"oops\" + 1;"), "ожидался фрагмент исходной строки: {type_err}");
        assert!(type_err.contains('^'), "ожидался указатель позиции ^: {type_err}");

        let syntax_source = "import \"math\";\nfn main() {\n    let x: i64 = 1;\n}\n";
        let syntax_err = compile(syntax_source).unwrap_err();
        assert!(syntax_err.contains("строка 3, столбец 10"), "ожидалась точная позиция ':' (3:10): {syntax_err}");

        let lex_error = compile("fn main() {\n    let a = @;\n}\n").unwrap_err();
        assert!(lex_error.contains("строка 2, столбец 13"), "ожидалась точная позиция в лексере: {lex_error}");
    }

    #[test]
    fn leak_checker_flags_unfreed_alloc_array_and_accepts_defer_free() {
        let leaky = r#"
            fn main() {
                let mut buf = alloc_array(4);
                buf[0] = 7;
                print(buf[0]);
            }
        "#;
        let error = run_source_checked(leaky).unwrap_err();
        assert!(error.contains("утечка памяти") && error.contains("1 массив"), "неожиданная ошибка: {error}");

        let clean = r#"
            fn main() {
                let mut buf = alloc_array(4);
                defer free(buf);
                buf[0] = 7;
                print(buf[0]);
            }
        "#;
        assert_eq!(run_source_checked(clean).unwrap(), "7\n");
    }

    #[test]
    fn reef_runner_showcase_game_runs_full_gameplay_loop() {
        let path = Path::new(env!("CARGO_MANIFEST_DIR")).join("examples/reef_runner.rn");
        let source = load_project_source(&path).unwrap();
        let ir = compile(&source).unwrap();
        assert!(ir.starts_with("RAN_IR_V1\n"));

        let menu_frame = run_source_with_event(&source, None).unwrap();
        assert!(menu_frame.contains("\x1ePIXEL_RECT\t"), "в меню должна быть 2D пиксельная графика");
        assert!(menu_frame.contains("\x1eBUTTON\t706c6179\t"), "в меню должна быть кнопка play");

        let play_frame = run_source_with_event(&source, Some("play")).unwrap();
        assert!(play_frame.contains("\x1eMUSIC\t"), "при старте игры должна запускаться фоновая музыка");
        assert!(play_frame.contains("\x1eSOUND\t"), "при старте игры должен воспроизводиться звук");

        let active_frame = run_source_with_event(&source, Some("__ran_tick")).unwrap();
        assert!(active_frame.contains("\x1eJOYSTICK\t"), "во время игры должен отображаться джойстик");
        assert!(active_frame.contains("\x1eBUTTON\t64617368\t"), "во время игры должна быть кнопка dash");

        let dash_frame = run_source_with_event(&source, Some("dash")).unwrap();
        assert!(dash_frame.contains("\x1eSOUND\t"), "рывок dash должен проигрывать звуковой эффект");

        let muted_frame = run_source_with_event(&source, Some("mute")).unwrap();
        assert!(muted_frame.contains("\x1eSTOP_MUSIC"), "кнопка mute должна останавливать музыку");

        for _ in 0..8 {
            let frame = run_source_with_event(&source, Some("__ran_tick")).unwrap();
            assert!(frame.contains("\x1ePIXEL_RECT\t"));
        }
    }
}
