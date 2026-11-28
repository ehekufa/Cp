use std::{collections::HashMap, ffi::CString, sync::{Mutex, OnceLock}};
use std::ffi::c_void;

use super::{compile, FfiFunction, FfiParam};

#[derive(Clone, Debug)]
enum RuntimeValue { Int(i64), Bool(bool), Str(String) }

#[derive(Default)]
struct UiState { labels: Vec<String>, buttons: Vec<(String, String)>, media: Vec<String> }
impl UiState {
    fn add_media(&mut self, command: String) -> Result<(), String> {
        if self.media.len() >= 128 { return Err("за один запуск допускается не больше 128 команд с ресурсами".into()); }
        self.media.push(command);
        Ok(())
    }
    fn add_label(&mut self, label: String) -> Result<(), String> {
        if self.labels.len() >= 64 { return Err("UI позволяет не больше 64 надписей за один запуск".into()); }
        self.labels.push(label);
        Ok(())
    }
    fn add_button(&mut self, id: String, label: String) -> Result<(), String> {
        if let Some((_, existing_label)) = self.buttons.iter_mut().find(|(existing_id, _)| existing_id.as_str() == id.as_str()) {
            *existing_label = label;
            return Ok(());
        }
        if self.buttons.len() >= 64 { return Err("UI позволяет не больше 64 кнопок за один запуск".into()); }
        self.buttons.push((id, label));
        Ok(())
    }
    fn append_protocol(&self, output: &mut String) {
        for label in &self.labels {
            output.push_str("\u{1e}LABEL\t");
            output.push_str(&super::hex(label.as_bytes()));
            output.push('\n');
        }
        for (id, label) in &self.buttons {
            output.push_str("\u{1e}BUTTON\t");
            output.push_str(&super::hex(id.as_bytes()));
            output.push('\t');
            output.push_str(&super::hex(label.as_bytes()));
            output.push('\n');
        }
        for command in &self.media {
            output.push_str("\u{1e}");
            output.push_str(command);
            output.push('\n');
        }
    }
}

#[cfg(any(target_os = "linux", target_os = "android"))]
#[link(name = "dl")]
extern "C" {
    fn dlsym(handle: *mut c_void, symbol: *const std::ffi::c_char) -> *mut c_void;
    fn dlopen(path: *const std::ffi::c_char, flags: i32) -> *mut c_void;
}

#[cfg(target_os = "macos")]
extern "C" {
    fn dlsym(handle: *mut c_void, symbol: *const std::ffi::c_char) -> *mut c_void;
    fn dlopen(path: *const std::ffi::c_char, flags: i32) -> *mut c_void;
}

#[cfg(target_os = "windows")]
#[link(name = "kernel32")]
extern "system" {
    fn GetModuleHandleA(name: *const u8) -> *mut c_void;
    fn LoadLibraryA(name: *const u8) -> *mut c_void;
    fn GetProcAddress(module: *mut c_void, name: *const u8) -> *mut c_void;
}

static FFI_LIBRARIES: OnceLock<Mutex<HashMap<String, usize>>> = OnceLock::new();

fn load_ffi_library(path: &str) -> Result<*mut c_void, String> {
    let path_c = CString::new(path).map_err(|_| "путь FFI-библиотеки содержит нулевой байт".to_owned())?;
    let libraries = FFI_LIBRARIES.get_or_init(|| Mutex::new(HashMap::new()));
    let mut libraries = libraries.lock().map_err(|_| "блокировка FFI-библиотек повреждена".to_owned())?;
    if let Some(handle) = libraries.get(path) { return Ok(*handle as *mut c_void); }
    #[cfg(any(target_os = "linux", target_os = "android", target_os = "macos"))]
    let handle = unsafe { dlopen(path_c.as_ptr(), 2) }; // RTLD_NOW; keep the handle alive for process lifetime.
    #[cfg(target_os = "windows")]
    let handle = unsafe { LoadLibraryA(path_c.as_ptr() as *const u8) };
    #[cfg(not(any(target_os = "linux", target_os = "android", target_os = "macos", target_os = "windows")))]
    let handle: *mut c_void = std::ptr::null_mut();
    if handle.is_null() { return Err(format!("не удалось загрузить FFI-библиотеку `{path}`")); }
    libraries.insert(path.to_owned(), handle as usize);
    Ok(handle)
}

fn resolve_ffi_symbol(name: &str, library: Option<&str>) -> Result<*mut c_void, String> {
    let symbol = CString::new(name).map_err(|_| "имя FFI-функции содержит нулевой байт".to_owned())?;
    #[cfg(any(target_os = "linux", target_os = "android", target_os = "macos"))]
    let handle = if let Some(path) = library { load_ffi_library(path)? }
        else if cfg!(target_os = "macos") { (-2isize) as *mut c_void }
        else { std::ptr::null_mut() };
    #[cfg(target_os = "windows")]
    let handle = if let Some(path) = library { load_ffi_library(path)? } else {
        let mut module = unsafe { GetModuleHandleA(b"ucrtbase.dll\0".as_ptr()) };
        if module.is_null() { module = unsafe { LoadLibraryA(b"ucrtbase.dll\0".as_ptr()) }; }
        module
    };
    #[cfg(any(target_os = "linux", target_os = "android", target_os = "macos"))]
    let address = unsafe { dlsym(handle, symbol.as_ptr()) };
    #[cfg(target_os = "windows")]
    let address = unsafe { if handle.is_null() { std::ptr::null_mut() } else { GetProcAddress(handle, symbol.as_ptr() as *const u8) } };
    #[cfg(not(any(target_os = "linux", target_os = "android", target_os = "macos", target_os = "windows")))]
    let address: *mut c_void = std::ptr::null_mut();
    if address.is_null() {
        let source = library.map(|path| format!(" в `{path}`")).unwrap_or_else(|| " в системных библиотеках".to_owned());
        Err(format!("не удалось найти C ABI symbol `{name}`{source}"))
    } else { Ok(address) }
}

unsafe fn invoke_ffi_i64(address: *mut c_void, args: &[usize]) -> Result<i64, String> {
    let result = match args {
        [] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn() -> i64>(address)(),
        [a] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize) -> i64>(address)(*a),
        [a, b] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize) -> i64>(address)(*a, *b),
        [a, b, c] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize) -> i64>(address)(*a, *b, *c),
        [a, b, c, d] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize, usize) -> i64>(address)(*a, *b, *c, *d),
        [a, b, c, d, e] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize, usize, usize) -> i64>(address)(*a, *b, *c, *d, *e),
        [a, b, c, d, e, f] => std::mem::transmute::<*mut c_void, unsafe extern "C" fn(usize, usize, usize, usize, usize, usize) -> i64>(address)(*a, *b, *c, *d, *e, *f),
        _ => return Err("FFI поддерживает максимум шесть аргументов".into()),
    };
    Ok(result)
}

fn call_ffi(name: &str, args: Vec<RuntimeValue>, ffi_functions: &HashMap<String, FfiFunction>) -> Result<RuntimeValue, String> {
    let signature = ffi_functions.get(name).ok_or_else(|| format!("неизвестная внешняя функция в IR: {name}"))?;
    if args.len() != signature.params.len() { return Err(format!("неверное число аргументов FFI для {name}")); }
    let mut c_strings = Vec::new();
    let mut raw_args = Vec::with_capacity(args.len());
    for (arg, param) in args.into_iter().zip(&signature.params) {
        match (arg, param) {
            (RuntimeValue::Int(value), FfiParam::I64) => raw_args.push(value as usize),
            (RuntimeValue::Str(value), FfiParam::CStr) => {
                let value = CString::new(value).map_err(|_| format!("строка для FFI `{name}` содержит нулевой байт"))?;
                raw_args.push(value.as_ptr() as usize);
                c_strings.push(value);
            }
            _ => return Err(format!("тип аргумента не соответствует FFI-сигнатуре {name}")),
        }
    }
    let address = resolve_ffi_symbol(name, signature.library.as_deref())?;
    let result = unsafe { invoke_ffi_i64(address, &raw_args)? };
    drop(c_strings); // Keep temporary C strings alive through the foreign call.
    Ok(RuntimeValue::Int(result))
}

fn eval_postfix(postfix: &str, variables: &HashMap<String, RuntimeValue>, ffi_functions: &HashMap<String, FfiFunction>, ui: &mut UiState, clicked_id: Option<&str>) -> Result<RuntimeValue, String> {
    let mut stack = Vec::new();
    for token in postfix.split_whitespace() {
        if let Some(value) = token.strip_prefix('N') {
            stack.push(RuntimeValue::Int(value.parse().map_err(|_| format!("неверное целое в IR: {value}"))?));
        } else if token == "Btrue" {
            stack.push(RuntimeValue::Bool(true));
        } else if token == "Bfalse" {
            stack.push(RuntimeValue::Bool(false));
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
        } else if let Some(call) = token.strip_prefix('C') {
            let (name, count) = call.rsplit_once(':').ok_or_else(|| format!("неверный CALL в IR: {token}"))?;
            let count: usize = count.parse().map_err(|_| format!("неверное число аргументов в CALL: {token}"))?;
            if stack.len() < count { return Err(format!("не хватает аргументов для {name}")); }
            let first_arg = stack.len() - count;
            let args = stack.drain(first_arg..).collect();
            stack.push(call_ffi(name, args, ffi_functions)?);
        } else if let Some(button) = token.strip_prefix('Q') {
            let (id_hex, label_hex) = button.split_once(':').ok_or_else(|| format!("неверная кнопка в IR: {token}"))?;
            let id = super::decode_hex(id_hex)?;
            let label = super::decode_hex(label_hex)?;
            ui.add_button(id.clone(), label)?;
            stack.push(RuntimeValue::Bool(clicked_id == Some(id.as_str())));
        } else if token == "UNARY_NEG" || token == "LOGICAL_NOT" {
            let value = stack.pop().ok_or_else(|| "неполное унарное выражение в IR".to_owned())?;
            match (token, value) {
                ("UNARY_NEG", RuntimeValue::Int(value)) => stack.push(RuntimeValue::Int(value.checked_neg().ok_or_else(|| "переполнение унарного минуса".to_owned())?)),
                ("LOGICAL_NOT", RuntimeValue::Bool(value)) => stack.push(RuntimeValue::Bool(!value)),
                _ => return Err(format!("неверный тип для унарного оператора {token}")),
            }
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
        } else if matches!(token, "==" | "!=" | "<" | "<=" | ">" | ">=" | "&&" | "||") {
            let right = stack.pop().ok_or_else(|| "неполное сравнение в IR".to_owned())?;
            let left = stack.pop().ok_or_else(|| "неполное сравнение в IR".to_owned())?;
            let result = match (token, left, right) {
                ("==", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a == b,
                ("!=", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a != b,
                ("<", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a < b,
                ("<=", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a <= b,
                (">", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a > b,
                (">=", RuntimeValue::Int(a), RuntimeValue::Int(b)) => a >= b,
                ("==", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a == b,
                ("!=", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a != b,
                ("&&", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a && b,
                ("||", RuntimeValue::Bool(a), RuntimeValue::Bool(b)) => a || b,
                ("==", RuntimeValue::Str(a), RuntimeValue::Str(b)) => a == b,
                ("!=", RuntimeValue::Str(a), RuntimeValue::Str(b)) => a != b,
                _ => return Err(format!("несовместимые значения для оператора {token}")),
            };
            stack.push(RuntimeValue::Bool(result));
        } else {
            return Err(format!("неизвестный токен в IR: {token}"));
        }
    }
    if stack.len() != 1 { return Err("некорректное выражение в IR".into()); }
    Ok(stack.pop().unwrap())
}

fn execute_ir_lines(lines: &[String], ffi_functions: &HashMap<String, FfiFunction>, ui: &mut UiState, clicked_id: Option<&str>) -> Result<String, String> {
    const STEP_LIMIT: usize = 10_000_000;
    let mut variables = HashMap::new();
    let mut scopes: Vec<std::collections::HashSet<String>> = vec![std::collections::HashSet::new()];
    let mut labels = HashMap::new();
    for (index, line) in lines.iter().enumerate() {
        let fields: Vec<&str> = line.split('\t').collect();
        if fields.len() == 2 && fields[0] == "LABEL" {
            if labels.insert(fields[1], index).is_some() { return Err(format!("повторная метка в IR: {}", fields[1])); }
        }
    }
    let mut output = String::new();
    let mut pc = 0usize;
    let mut steps = 0usize;
    while pc < lines.len() {
        steps += 1;
        if steps > STEP_LIMIT { return Err("превышен лимит выполнения 10 миллионов инструкций".into()); }
        let fields: Vec<&str> = lines[pc].split('\t').collect();
        match fields.as_slice() {
            ["LET_I", name, expr] => match eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::Int(_) => { variables.insert((*name).to_owned(), value); scopes.last_mut().unwrap().insert((*name).to_owned()); }
                _ => return Err(format!("ожидалось целое значение для {name}")),
            },
            ["LET_B", name, expr] => match eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::Bool(_) => { variables.insert((*name).to_owned(), value); scopes.last_mut().unwrap().insert((*name).to_owned()); }
                _ => return Err(format!("ожидалось логическое значение для {name}")),
            },
            ["LET_S", name, expr] => match eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)? {
                value @ RuntimeValue::Str(_) => { variables.insert((*name).to_owned(), value); scopes.last_mut().unwrap().insert((*name).to_owned()); }
                _ => return Err(format!("ожидалась строка для {name}")),
            },
            ["SET_I", name, expr] | ["SET_B", name, expr] | ["SET_S", name, expr] => {
                let value = eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)?;
                let old = variables.get(*name).ok_or_else(|| format!("неизвестная переменная в IR: {name}"))?;
                let same_type = matches!((old, &value), (RuntimeValue::Int(_), RuntimeValue::Int(_)) | (RuntimeValue::Bool(_), RuntimeValue::Bool(_)) | (RuntimeValue::Str(_), RuntimeValue::Str(_)));
                if !same_type { return Err(format!("несовпадение типов при присваивании {name}")); }
                variables.insert((*name).to_owned(), value);
            }
            ["PRINT_I", expr] => match eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Int(value) => { output.push_str(&value.to_string()); output.push('\n'); }
                _ => return Err("print ожидал целое значение".into()),
            },
            ["PRINT_B", expr] => match eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Bool(value) => { output.push_str(if value { "true\n" } else { "false\n" }); }
                _ => return Err("print ожидал логическое значение".into()),
            },
            ["PRINT_S", expr] => match eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Str(value) => { output.push_str(&value); output.push('\n'); }
                _ => return Err("print ожидал строку".into()),
            },
            ["UI_LABEL", encoded] => ui.add_label(super::decode_hex(encoded)?)?,
            ["UI_IMAGE", encoded, x_expr, y_expr, width_expr, height_expr] => {
                super::decode_hex(encoded)?;
                let mut bounds = Vec::with_capacity(4);
                for expression in [x_expr, y_expr, width_expr, height_expr] {
                    match eval_postfix(expression, &variables, ffi_functions, ui, clicked_id)? {
                        RuntimeValue::Int(value) if (-100000..=100000).contains(&value) => bounds.push(value),
                        RuntimeValue::Int(_) => return Err("координаты image ограничены ±100000 dp".into()),
                        _ => return Err("координаты и размеры image должны быть целыми числами".into()),
                    }
                }
                if bounds[2] <= 0 || bounds[3] <= 0 { return Err("размер image должен быть положительным".into()); }
                ui.add_media(format!("IMAGE\t{encoded}\t{}\t{}\t{}\t{}", bounds[0], bounds[1], bounds[2], bounds[3]))?;
            }
            ["UI_SOUND", encoded] | ["UI_MUSIC", encoded] => {
                super::decode_hex(encoded)?;
                let kind = if fields[0] == "UI_SOUND" { "SOUND" } else { "MUSIC" };
                ui.add_media(format!("{kind}\t{encoded}"))?;
            }
            ["UI_STOP_MUSIC"] => ui.add_media("STOP_MUSIC".to_owned())?,
            ["UI_SNAKE"] => ui.add_media("SNAKE".to_owned())?,
            ["SCOPE_BEGIN"] => scopes.push(std::collections::HashSet::new()),
            ["SCOPE_END"] => {
                if scopes.len() <= 1 { return Err("SCOPE_END без соответствующего SCOPE_BEGIN".into()); }
                for name in scopes.pop().unwrap() { variables.remove(&name); }
            }
            ["JUMP", label] => {
                pc = *labels.get(label).ok_or_else(|| format!("неизвестная метка в IR: {label}"))?;
                continue;
            }
            ["JUMP_IF_FALSE", expr, label] => match eval_postfix(expr, &variables, ffi_functions, ui, clicked_id)? {
                RuntimeValue::Bool(false) => {
                    pc = *labels.get(label).ok_or_else(|| format!("неизвестная метка в IR: {label}"))?;
                    continue;
                }
                RuntimeValue::Bool(true) => {}
                _ => return Err("условие перехода должно быть bool".into()),
            },
            ["LABEL", _] => {}
            ["RETURN"] => break,
            _ => return Err(format!("неизвестная инструкция IR: {}", lines[pc])),
        }
        if output.len() > 4 * 1024 * 1024 { return Err("вывод программы превысил лимит 4 МиБ".into()); }
        pc += 1;
    }
    Ok(output)
}

pub fn run_source(src: &str) -> Result<String, String> {
    run_source_with_event(src, None)
}

pub fn run_source_with_event(src: &str, clicked_id: Option<&str>) -> Result<String, String> {
    enum Operation { Main(Vec<String>), Spawn(Vec<String>) }
    let ir = compile(src)?;
    let mut ffi_functions = HashMap::new();
    for line in ir.lines().skip(1).filter(|line| line.starts_with("FFI_DECL\t")) {
        let fields: Vec<&str> = line.split('\t').collect();
        if !(fields.len() == 3 || fields.len() == 4) || fields[0] != "FFI_DECL" { return Err("поврежденное объявление FFI в IR".into()); }
        let params = if fields[2] == "-" { Vec::new() } else {
            fields[2].split(',').map(|param| match param {
                "i64" => Ok(FfiParam::I64),
                "cstr" => Ok(FfiParam::CStr),
                _ => Err(format!("неизвестный FFI тип в IR: {param}")),
            }).collect::<Result<Vec<_>, _>>()?
        };
        let library = if fields.len() == 4 && fields[3] != "-" { Some(super::decode_hex(fields[3])?) } else { None };
        if ffi_functions.insert(fields[1].to_owned(), FfiFunction { params, library }).is_some() {
            return Err(format!("повторное FFI имя в IR: {}", fields[1]));
        }
    }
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
        } else if line.starts_with("FFI_DECL\t") {
            // Declaration metadata is consumed above; it is not an executable instruction.
        } else if line.starts_with("GAME\t") && active_task.is_none() {
            // `game(...)` declares a project menu entry; execution happens after selection.
        } else if let Some(task) = active_task.as_mut() {
            task.push(line.to_owned());
        } else {
            main_lines.push(line.to_owned());
        }
    }
    if active_task.is_some() { return Err("не завершённая задача в IR".into()); }
    if !main_lines.is_empty() { operations.push(Operation::Main(main_lines)); }
    let mut output = String::new();
    let mut ui = UiState::default();
    let mut workers = Vec::new();
    for operation in operations {
        match operation {
            Operation::Main(lines) => output.push_str(&execute_ir_lines(&lines, &ffi_functions, &mut ui, clicked_id)?),
            Operation::Spawn(lines) => {
                let task_ffi = ffi_functions.clone();
                let worker = std::thread::Builder::new().name("cplus-spawn".to_owned())
                    .spawn(move || {
                        let mut task_ui = UiState::default();
                        execute_ir_lines(&lines, &task_ffi, &mut task_ui, None)
                    })
                    .map_err(|error| format!("не удалось создать spawn-задачу: {error}"))?;
                workers.push(worker);
            }
        }
    }
    for worker in workers {
        let task_output = worker.join().map_err(|_| "задача C+ аварийно завершилась".to_owned())??;
        output.push_str(&task_output);
    }
    ui.append_protocol(&mut output);
    Ok(output)
}

