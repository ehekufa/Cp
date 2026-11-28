use std::{collections::HashMap, env, fs, path::{Path, PathBuf}, process::{Command, ExitCode}};

#[derive(Clone, Debug, PartialEq)]
enum Token {
    Ident(String), Number(i64), String(String),
    LParen, RParen, LBrace, RBrace, Semicolon, Equal, Plus, Minus, Star, Slash, Eof,
}

fn lex(src: &str) -> Result<Vec<Token>, String> {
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
        if c.is_ascii_alphabetic() || c == '_' {
            let start = i; i += 1;
            while i < chars.len() && (chars[i].is_ascii_alphanumeric() || chars[i] == '_') { i += 1; }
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
            ';' => Token::Semicolon, '=' => Token::Equal, '+' => Token::Plus, '-' => Token::Minus,
            '*' => Token::Star, '/' => Token::Slash,
            _ => return Err(format!("неожиданный символ: {c}")),
        };
        out.push(token); i += 1;
    }
    out.push(Token::Eof);
    Ok(out)
}

#[derive(Clone, Copy, Debug, PartialEq)]
enum Ty { Int, Str }
#[derive(Clone, Debug)]
enum Expr { Int(i64), Str(String), Var(String), Binary(Box<Expr>, char, Box<Expr>) }
struct Parser { tokens: Vec<Token>, pos: usize, vars: HashMap<String, Ty>, ir: String, task_count: usize, in_task: bool, saw_return: bool, expression_depth: usize }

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
    fn parse(mut self) -> Result<String, String> {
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
        let keyword = self.ident("let, print или return")?;
        match keyword.as_str() {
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
                let name = self.ident("имя переменной")?;
                if self.vars.contains_key(&name) { return Err(format!("переменная {name} уже объявлена")); }
                self.expect(Token::Equal, "=")?;
                let expr = self.expr(0)?;
                self.expect(Token::Semicolon, ";")?;
                let ty = self.ty(&expr)?;
                let opcode = if ty == Ty::Int { "LET_I" } else { "LET_S" };
                self.vars.insert(name.clone(), ty);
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
                let opcode = if self.ty(&expr)? == Ty::Int { "PRINT_I" } else { "PRINT_S" };
                self.ir.push_str(&format!("{opcode}\t{}\n", self.ir_expr(&expr)));
            }
            "return" => {
                if self.in_task { return Err("return внутри spawn-блока пока не поддерживается".into()); }
                self.expect(Token::Semicolon, ";")?;
                self.saw_return = true;
                self.ir.push_str("RETURN\n");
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
            Token::Ident(name) => Expr::Var(name),
            Token::LParen => { let expr = self.expr(0)?; self.expect(Token::RParen, ")")?; expr },
            token => return Err(format!("ожидалось выражение, получено {token:?}")),
        };
        loop {
            let (op, precedence) = match self.peek() {
                Token::Plus => ('+', 1), Token::Minus => ('-', 1),
                Token::Star => ('*', 2), Token::Slash => ('/', 2), _ => break,
            };
            if precedence < min_prec { break; }
            self.take();
            let right = self.expr(precedence + 1)?;
            left = Expr::Binary(Box::new(left), op, Box::new(right));
        }
        Ok(left)
    }
    fn ty(&self, expr: &Expr) -> Result<Ty, String> {
        match expr {
            Expr::Int(_) => Ok(Ty::Int),
            Expr::Str(_) => Ok(Ty::Str),
            Expr::Var(name) => self.vars.get(name).copied().ok_or_else(|| format!("необъявленная переменная: {name}")),
            Expr::Binary(left, op, right) => {
                if self.ty(left)? == Ty::Int && self.ty(right)? == Ty::Int { Ok(Ty::Int) }
                else { Err(format!("оператор {op} пока работает только с числами")) }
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
            Expr::Str(value) => out.push(format!("S{}", hex(value.as_bytes()))),
            Expr::Var(name) => out.push(format!("V{name}")),
            Expr::Binary(left, op, right) => {
                Self::postfix(left, out); Self::postfix(right, out); out.push(op.to_string());
            }
        }
    }
}

fn contains_variable(expr: &Expr) -> bool {
    match expr {
        Expr::Var(_) => true,
        Expr::Binary(left, _, right) => contains_variable(left) || contains_variable(right),
        Expr::Int(_) | Expr::Str(_) => false,
    }
}
fn hex(bytes: &[u8]) -> String {
    const DIGITS: &[u8; 16] = b"0123456789abcdef";
    let mut result = String::with_capacity(bytes.len() * 2);
    for &byte in bytes { result.push(DIGITS[(byte >> 4) as usize] as char); result.push(DIGITS[(byte & 15) as usize] as char); }
    result
}
fn compile(src: &str) -> Result<String, String> {
    if src.len() > 512 * 1024 { return Err("исходный файл превышает ограничение 512 КБ".into()); }
    let tokens = lex(src)?;
    Parser { tokens, pos: 0, vars: HashMap::new(), ir: "CPLUS_IR_V1\n".into(), task_count: 0, in_task: false, saw_return: false, expression_depth: 0 }.parse()
}

#[derive(Clone, Debug)]
enum RuntimeValue { Int(i64), Str(String) }

fn eval_postfix(postfix: &str, variables: &HashMap<String, RuntimeValue>) -> Result<RuntimeValue, String> {
    let mut stack = Vec::new();
    for token in postfix.split_whitespace() {
        if let Some(value) = token.strip_prefix('N') {
            stack.push(RuntimeValue::Int(value.parse().map_err(|_| format!("неверное целое в IR: {value}"))?));
        } else if let Some(value) = token.strip_prefix('S') {
            if value.len() % 2 != 0 { return Err("неверная hex-строка в IR".into()); }
            let mut bytes = Vec::with_capacity(value.len() / 2);
            for pair in value.as_bytes().chunks_exact(2) {
                let pair = std::str::from_utf8(pair).map_err(|_| "неверная hex-строка в IR")?;
                bytes.push(u8::from_str_radix(pair, 16).map_err(|_| "неверная hex-строка в IR")?);
            }
            stack.push(RuntimeValue::Str(String::from_utf8(bytes).map_err(|_| "строка IR не является UTF-8")?));
        } else if let Some(name) = token.strip_prefix('V') {
            stack.push(variables.get(name).cloned().ok_or_else(|| format!("неизвестная переменная в IR: {name}"))?);
        } else if matches!(token, "+" | "-" | "*" | "/") {
            let right = stack.pop().ok_or_else(|| "неполное арифметическое выражение в IR".to_owned())?;
            let left = stack.pop().ok_or_else(|| "неполное арифметическое выражение в IR".to_owned())?;
            let (RuntimeValue::Int(left), RuntimeValue::Int(right)) = (left, right) else {
                return Err("арифметика поддерживает только целые числа".into());
            };
            let value = match token {
                "+" => left.checked_add(right),
                "-" => left.checked_sub(right),
                "*" => left.checked_mul(right),
                "/" => left.checked_div(right),
                _ => unreachable!(),
            }.ok_or_else(|| format!("ошибка целочисленной операции: {left} {token} {right}"))?;
            stack.push(RuntimeValue::Int(value));
        } else {
            return Err(format!("неизвестный токен в IR: {token}"));
        }
    }
    if stack.len() != 1 { return Err("некорректное выражение в IR".into()); }
    Ok(stack.pop().unwrap())
}

fn execute_ir_lines(lines: &[String]) -> Result<String, String> {
    let mut variables = HashMap::new();
    let mut output = String::new();
    for line in lines {
        let fields: Vec<&str> = line.split('\t').collect();
        match fields.as_slice() {
            ["LET_I", name, expr] => match eval_postfix(expr, &variables)? {
                value @ RuntimeValue::Int(_) => { variables.insert((*name).to_owned(), value); }
                _ => return Err(format!("ожидалось целое значение для {name}")),
            },
            ["LET_S", name, expr] => match eval_postfix(expr, &variables)? {
                value @ RuntimeValue::Str(_) => { variables.insert((*name).to_owned(), value); }
                _ => return Err(format!("ожидалась строка для {name}")),
            },
            ["PRINT_I", expr] => match eval_postfix(expr, &variables)? {
                RuntimeValue::Int(value) => { output.push_str(&value.to_string()); output.push('\n'); }
                _ => return Err("print ожидал целое значение".into()),
            },
            ["PRINT_S", expr] => match eval_postfix(expr, &variables)? {
                RuntimeValue::Str(value) => { output.push_str(&value); output.push('\n'); }
                _ => return Err("print ожидал строку".into()),
            },
            ["RETURN"] => break,
            _ => return Err(format!("неизвестная инструкция IR: {line}")),
        }
    }
    Ok(output)
}

pub fn run_source(src: &str) -> Result<String, String> {
    enum Operation { Main(Vec<String>), Spawn(Vec<String>) }
    let ir = compile(src)?;
    let mut operations = Vec::new();
    let mut main_lines = Vec::new();
    let mut active_task: Option<Vec<String>> = None;
    for line in ir.lines().skip(1) {
        if line.starts_with("TASK_BEGIN\t") {
            if active_task.is_some() { return Err("вложенные задачи в IR не поддерживаются".into()); }
            if !main_lines.is_empty() { operations.push(Operation::Main(std::mem::take(&mut main_lines))); }
            active_task = Some(Vec::new());
        } else if line.starts_with("TASK_END\t") {
            operations.push(Operation::Spawn(active_task.take().ok_or_else(|| "TASK_END без TASK_BEGIN".to_owned())?));
        } else if let Some(task) = active_task.as_mut() {
            task.push(line.to_owned());
        } else {
            main_lines.push(line.to_owned());
        }
    }
    if active_task.is_some() { return Err("не завершённая задача в IR".into()); }
    if !main_lines.is_empty() { operations.push(Operation::Main(main_lines)); }
    let mut output = String::new();
    let mut workers = Vec::new();
    for operation in operations {
        match operation {
            Operation::Main(lines) => output.push_str(&execute_ir_lines(&lines)?),
            Operation::Spawn(lines) => {
                let worker = std::thread::Builder::new().name("cplus-spawn".to_owned())
                    .spawn(move || execute_ir_lines(&lines))
                    .map_err(|error| format!("не удалось создать spawn-задачу: {error}"))?;
                workers.push(worker);
            }
        }
    }
    for worker in workers {
        let task_output = worker.join().map_err(|_| "задача C+ аварийно завершилась".to_owned())??;
        output.push_str(&task_output);
    }
    Ok(output)
}

fn usage() {
    eprintln!("C+ compiler prototype\n\nUsage:\n  cp                         интерактивно запустить main.cp или указанный файл\n  cp run [file.cp|project/]  собрать и запустить; в папке ищется main.cp\n  cp check <file.cp>\n  cp emit-c <file.cp> [-o output.c]\n  cp build <file.cp> [-o program]");
}
fn run_backend(mode: &str, ir_path: &Path, output_path: &Path) -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let backend_source = root.join("backend").join("main.cpp");
    let backend_suffix = if cfg!(windows) { ".exe" } else { "" };
    let backend_binary = env::temp_dir().join(format!("cplus-backend-{}{backend_suffix}", std::process::id()));
    let cxx = env::var("CXX").unwrap_or_else(|_| "c++".into());
    let status = Command::new(cxx).arg("-std=c++17").arg("-O2").arg(&backend_source).arg("-o").arg(&backend_binary)
        .status().map_err(|error| format!("не удалось запустить C++-компилятор: {error}"))?;
    if !status.success() { return Err("ошибка сборки C++-бэкенда".into()); }
    let result = Command::new(&backend_binary).arg(mode).arg(ir_path).arg(output_path).status()
        .map_err(|error| format!("не удалось запустить C++-бэкенд: {error}"))?;
    let _ = fs::remove_file(&backend_binary);
    if !result.success() { return Err(format!("режим {mode} завершился с кодом {}", result.code().unwrap_or(-1))); }
    Ok(())
}
fn build_c(c_path: &Path, binary_path: &Path) -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let runtime = root.join("runtime");
    let compiler = env::var("CC").unwrap_or_else(|_| "cc".into());
    let mut command = Command::new(compiler);
    command.arg(c_path).arg(runtime.join("cplus_runtime.c"))
        .arg("-I").arg(&runtime).arg("-std=c11").arg("-O2");
    if !cfg!(windows) { command.arg("-pthread"); }
    let status = command.arg("-o").arg(binary_path)
        .status().map_err(|error| format!("не удалось запустить C-компилятор: {error}"))?;
    if status.success() { Ok(()) } else { Err("ошибка сборки сгенерированного C-кода".into()) }
}
fn build_assembly(assembly_path: &Path, binary_path: &Path) -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let runtime = root.join("runtime");
    let compiler = env::var("CC").unwrap_or_else(|_| "cc".into());
    let status = Command::new(compiler).arg(assembly_path).arg(runtime.join("cplus_runtime.c"))
        .arg("-I").arg(&runtime).arg("-std=c11").arg("-O2").arg("-pthread").arg("-o").arg(binary_path)
        .status().map_err(|error| format!("не удалось запустить ассемблер/линкер: {error}"))?;
    if status.success() { Ok(()) } else { Err("ассемблер или линкер завершился с ошибкой".into()) }
}
fn run_binary(binary: &Path) -> Result<(), String> {
    let status = Command::new(binary).status().map_err(|error| format!("не удалось запустить программу: {error}"))?;
    if status.success() { Ok(()) }
    else { Err(format!("программа завершилась с кодом {}", status.code().unwrap_or(-1))) }
}

fn execute(command: &str, input: &Path, output: Option<PathBuf>) -> Result<(), String> {
    let input = if input.is_dir() { input.join("main.cp") } else { input.to_path_buf() };
    let source = fs::read_to_string(&input).map_err(|error| format!("{}: {error}", input.display()))?;
    let ir = compile(&source).map_err(|error| format!("{}: {error}", input.display()))?;
    if command == "check" { println!("{}: OK", input.display()); return Ok(()); }
    if command != "emit-c" && command != "build" && command != "run" { return Err("неизвестная команда".into()); }

    let temp = env::temp_dir();
    let suffix = std::process::id();
    let ir_path = temp.join(format!("cplus-{suffix}.ir"));
    fs::write(&ir_path, ir).map_err(|error| format!("не удалось записать IR: {error}"))?;
    if command == "emit-c" {
        let generated_c = output.unwrap_or_else(|| input.with_extension("c"));
        let result = run_backend("--c", &ir_path, &generated_c);
        let _ = fs::remove_file(&ir_path);
        result?;
        println!("C-код сохранён: {}", generated_c.display());
        return Ok(());
    }

    let run_after_build = command == "run";
    let binary = if run_after_build {
        temp.join(format!("cplus-run-{suffix}{}", if cfg!(windows) { ".exe" } else { "" }))
    } else {
        output.unwrap_or_else(|| input.with_extension(if cfg!(windows) { "exe" } else { "" }))
    };
    let assembly = temp.join(format!("cplus-{suffix}.s"));
    let native = run_backend("--singularity", &ir_path, &assembly)
        .and_then(|()| build_assembly(&assembly, &binary));
    let _ = fs::remove_file(&assembly);
    if native.is_ok() {
        let _ = fs::remove_file(&ir_path);
        println!("Собрано собственным backend Singularity: {}", binary.display());
        if run_after_build {
            let result = run_binary(&binary);
            let _ = fs::remove_file(&binary);
            return result;
        }
        return Ok(());
    }

    eprintln!("Singularity backend не сработал ({}); переключаюсь на C backend.", native.unwrap_err());
    let generated_c = temp.join(format!("cplus-{suffix}.c"));
    let fallback = run_backend("--c", &ir_path, &generated_c)
        .and_then(|()| build_c(&generated_c, &binary));
    let _ = fs::remove_file(&ir_path);
    let _ = fs::remove_file(&generated_c);
    fallback?;
    println!("Собрано резервным C backend: {}", binary.display());
    if run_after_build {
        let result = run_binary(&binary);
        let _ = fs::remove_file(&binary);
        return result;
    }
    Ok(())
}

fn prompt_source_path() -> Result<PathBuf, String> {
    use std::io::{self, Write};
    eprint!("Какой файл C+ запустить? [main.cp]: ");
    io::stderr().flush().map_err(|error| format!("ошибка вывода приглашения: {error}"))?;
    let mut answer = String::new();
    io::stdin().read_line(&mut answer).map_err(|error| format!("не удалось прочитать имя файла: {error}"))?;
    let answer = answer.trim();
    Ok(if answer.is_empty() { PathBuf::from("main.cp") } else { PathBuf::from(answer) })
}

fn main() -> ExitCode {
    let args: Vec<String> = env::args().collect();
    if args.len() == 1 {
        println!("C+ · запуск программы");
        let input = match prompt_source_path() {
            Ok(path) => path,
            Err(error) => { eprintln!("ошибка: {error}"); return ExitCode::FAILURE; }
        };
        return match execute("run", &input, None) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    let command = &args[1];
    if command == "run" && args.len() == 2 {
        let input = match prompt_source_path() {
            Ok(path) => path,
            Err(error) => { eprintln!("ошибка: {error}"); return ExitCode::FAILURE; }
        };
        return match execute("run", &input, None) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    if args.len() < 3 { usage(); return ExitCode::from(2); }
    let input = PathBuf::from(&args[2]);
    let output = args.windows(2).find(|window| window[0] == "-o").map(|window| PathBuf::from(&window[1]));
    match execute(command, &input, output) {
        Ok(()) => ExitCode::SUCCESS,
        Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn emits_typed_ir_with_operator_precedence() {
        let ir = compile("fn main() { let answer = 2 + 3 * 4; print(answer); }").unwrap();
        assert!(ir.contains("LET_I\tanswer\tN2 N3 N4 * +\n"));
        assert!(ir.contains("PRINT_I\tVanswer\n"));
    }
    #[test]
    fn encodes_utf8_strings_for_cpp_backend() {
        let ir = compile("fn main() { print(\"Привет\\nC+\"); }").unwrap();
        assert!(ir.contains("PRINT_S\tS"));
        assert!(ir.contains("0a432b"));
    }
    #[test]
    fn rejects_unknown_variables() {
        assert!(compile("fn main() { print(nope); }").unwrap_err().contains("необъявленная переменная"));
    }
    #[test]
    fn emits_structured_concurrency_ir() {
        let ir = compile("fn main() { spawn { print(\"background\"); } }").unwrap();
        assert!(ir.contains("TASK_BEGIN\t0\nPRINT_S\tS"));
        assert!(ir.contains("TASK_END\t0\n"));
    }
    #[test]
    fn rejects_unsafe_task_captures() {
        let error = compile("fn main() { let message = \"hi\"; spawn { print(message); } }").unwrap_err();
        assert!(error.contains("не захватывают переменные"));
    }
    #[test]
    fn rejects_return_with_spawn() {
        assert!(compile("fn main() { spawn { print(1); } return; }").unwrap_err().contains("return вместе со spawn"));
    }
    #[test]
    fn rejects_string_arithmetic() {
        assert!(compile("fn main() { let bad = \"x\" + 1; }").unwrap_err().contains("только с числами"));
    }
    #[test]
    fn interpreter_runs_main_and_arithmetic_from_compiled_ir() {
        let output = run_source("fn main() { let answer = 40 + 2; print(\"Ответ:\"); print(answer); }").unwrap();
        assert_eq!(output, "Ответ:\n42\n");
    }
    #[test]
    fn interpreter_runs_spawn_tasks_after_main_output() {
        let output = run_source("fn main() { spawn { print(\"worker\"); } print(\"main\"); }").unwrap();
        assert_eq!(output, "main\nworker\n");
    }
}
