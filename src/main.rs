#[path = "frontend.rs"]
mod frontend;
use frontend::{compile, decode_hex, game_entries, load_project_source, run_source};
#[cfg(test)]
use frontend::list_games;
use std::{env, fs, path::{Path, PathBuf}, process::{Command, ExitCode}};

fn usage() {
    eprintln!("C+ compiler v{}\n\nUsage:\n  cp --version               показать версию компилятора\n  cp                         интерактивно запустить main.cp или указанный файл\n  cp run [file.cp|project/]  запустить interpreter; в папке ищется main.cp\n  cp check <file.cp>\n  cp emit-c <file.cp> [-o output.c]\n  cp build <file.cp> [-o program] [--link-lib NAME] [--link-search DIR] [--link-arg ARG]", env!("CARGO_PKG_VERSION"));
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
fn build_c(c_path: &Path, binary_path: &Path, link_args: &[String]) -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let runtime = root.join("runtime");
    let compiler = env::var("CC").unwrap_or_else(|_| "cc".into());
    let mut command = Command::new(compiler);
    command.arg(c_path).arg(runtime.join("cplus_runtime.c"))
        .arg("-I").arg(&runtime).arg("-std=c11").arg("-O2");
    if !cfg!(windows) { command.arg("-pthread").arg("-lm"); }
    if cfg!(any(target_os = "linux", target_os = "android")) { command.arg("-ldl"); }
    for argument in link_args { command.arg(argument); }
    let status = command.arg("-o").arg(binary_path)
        .status().map_err(|error| format!("не удалось запустить C-компилятор: {error}"))?;
    if status.success() { Ok(()) } else { Err("ошибка сборки сгенерированного C-кода".into()) }
}
fn build_assembly(assembly_path: &Path, binary_path: &Path, link_args: &[String]) -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let runtime = root.join("runtime");
    let compiler = env::var("CC").unwrap_or_else(|_| "cc".into());
    let mut command = Command::new(compiler);
    command.arg(assembly_path).arg(runtime.join("cplus_runtime.c"))
        .arg("-I").arg(&runtime).arg("-std=c11").arg("-O2").arg("-pthread");
    for argument in link_args { command.arg(argument); }
    let status = command.arg("-o").arg(binary_path)
        .status().map_err(|error| format!("не удалось запустить ассемблер/линкер: {error}"))?;
    if status.success() { Ok(()) } else { Err("ассемблер или линкер завершился с ошибкой".into()) }
}
fn choose_game(entries: &[(String, String)], project_root: &Path) -> Result<(), String> {
    use std::io::{self, Write};
    println!("Приложения из main.cp:");
    for (index, (title, path)) in entries.iter().enumerate() {
        println!("  {}. {}  ({path})", index + 1, title);
    }
    eprint!("Что запустить? [1]: ");
    io::stderr().flush().map_err(|error| format!("ошибка вывода меню: {error}"))?;
    let mut answer = String::new();
    io::stdin().read_line(&mut answer).map_err(|error| format!("не удалось прочитать выбор: {error}"))?;
    let answer = answer.trim();
    let selected = if answer.is_empty() { 0 } else {
        let value: usize = answer.parse().map_err(|_| "введи номер пункта меню".to_owned())?;
        value.checked_sub(1).ok_or_else(|| "номер пункта начинается с 1".to_owned())?
    };
    let (_, relative_path) = entries.get(selected).ok_or_else(|| "такого пункта меню нет".to_owned())?;
    execute("run", &project_root.join(relative_path), None, &[])
}

fn format_terminal_ui(raw: &str) -> Result<String, String> {
    let mut output = String::new();
    for line in raw.split_inclusive('\n') {
        let content = line.strip_suffix('\n').unwrap_or(line);
        if let Some(label_hex) = content.strip_prefix("\x1eLABEL\t") {
            output.push_str(&decode_hex(label_hex)?);
            output.push('\n');
        } else if let Some(button_fields) = content.strip_prefix("\x1eBUTTON\t") {
            let (id_hex, label_hex) = button_fields.split_once('\t').ok_or_else(|| "поврежденная UI-кнопка в runtime".to_owned())?;
            output.push_str("[КНОПКА] ");
            output.push_str(&decode_hex(label_hex)?);
            output.push_str(" (id: ");
            output.push_str(&decode_hex(id_hex)?);
            output.push_str(")\n");
        } else if let Some(image_fields) = content.strip_prefix("\x1eIMAGE\t") {
            let fields: Vec<&str> = image_fields.split('\t').collect();
            if fields.len() != 5 { return Err("поврежденная команда image в runtime".into()); }
            output.push_str("[ИЗОБРАЖЕНИЕ] ");
            output.push_str(&decode_hex(fields[0])?);
            output.push_str(&format!(" at {},{} {}x{} dp (визуализация доступна в Android host)\n", fields[1], fields[2], fields[3], fields[4]));
        } else if let Some(pixel_fields) = content.strip_prefix("\x1ePIXEL_RECT\t") {
            let fields: Vec<&str> = pixel_fields.split('\t').collect();
            if fields.len() != 5 { return Err("поврежденная команда pixel_rect в runtime".into()); }
            output.push_str(&format!("[ПИКСЕЛЬНЫЙ ПРЯМОУГОЛЬНИК] {},{} {}x{} dp #{} (визуализация доступна в Android host)\n", fields[0], fields[1], fields[2], fields[3], fields[4]));
        } else if let Some(joystick_fields) = content.strip_prefix("\x1eJOYSTICK\t") {
            let fields: Vec<&str> = joystick_fields.split('\t').collect();
            if fields.len() != 4 { return Err("поврежденная команда Joystick в runtime".into()); }
            output.push_str(&format!("[ДЖОЙСТИК] центр {},{} (0..1000), диаметр {} dp · назначение {}\n", fields[0], fields[1], fields[2], decode_hex(fields[3])?));
        } else if let Some(scene_fields) = content.strip_prefix("\x1eSCENE3D\t") {
            let fields: Vec<&str> = scene_fields.split('\t').collect();
            if fields.len() != 3 { return Err("поврежденная команда scene3d в runtime".into()); }
            output.push_str(&format!("[3D-СЦЕНА] объём {}×{}×{} (визуализация: cplus-raylib)\n", fields[0], fields[1], fields[2]));
        } else if let Some(box_fields) = content.strip_prefix("\x1eBOX3D\t") {
            let fields: Vec<&str> = box_fields.split('\t').collect();
            if fields.len() != 7 { return Err("поврежденная команда box3d в runtime".into()); }
            output.push_str(&format!("[3D-КУБ] {},{},{} {}×{}×{} #{}\n", fields[0], fields[1], fields[2], fields[3], fields[4], fields[5], fields[6]));
        } else if let Some(path_hex) = content.strip_prefix("\x1eSOUND\t") {
            output.push_str("[ЗВУК] ");
            output.push_str(&decode_hex(path_hex)?);
            output.push_str(" (воспроизведение доступно в Android host)\n");
        } else if let Some(path_hex) = content.strip_prefix("\x1eMUSIC\t") {
            output.push_str("[МУЗЫКА] ");
            output.push_str(&decode_hex(path_hex)?);
            output.push_str(" (воспроизведение доступно в Android host)\n");
        } else if content == "\x1eSTOP_MUSIC" {
            output.push_str("[МУЗЫКА] остановка\n");
        } else if content == "\x1eSNAKE" {
            output.push_str("[ИГРА] встроенная Змейка доступна в Android host\n");
        } else {
            output.push_str(line);
        }
    }
    Ok(output)
}

fn execute(command: &str, input: &Path, output: Option<PathBuf>, link_args: &[String]) -> Result<(), String> {
    let input = if input.is_dir() { input.join("main.cp") } else { input.to_path_buf() };
    let source = load_project_source(&input).map_err(|error| format!("{}: {error}", input.display()))?;
    let ir = compile(&source).map_err(|error| format!("{}: {error}", input.display()))?;
    if command == "check" { println!("{}: OK", input.display()); return Ok(()); }
    if command != "emit-c" && command != "build" && command != "run" { return Err("неизвестная команда".into()); }
    if command == "run" {
        let entries = game_entries(&ir)?;
        if !entries.is_empty() {
            return choose_game(&entries, input.parent().unwrap_or_else(|| Path::new(".")));
        }
        let output = run_source(&source).map_err(|error| format!("{}: {error}", input.display()))?;
        print!("{}", format_terminal_ui(&output)?);
        return Ok(());
    }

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

    let binary = output.unwrap_or_else(|| input.with_extension(if cfg!(windows) { "exe" } else { "" }));
    let assembly = temp.join(format!("cplus-{suffix}.s"));
    let native = run_backend("--singularity", &ir_path, &assembly)
        .and_then(|()| build_assembly(&assembly, &binary, link_args));
    let _ = fs::remove_file(&assembly);
    if native.is_ok() {
        let _ = fs::remove_file(&ir_path);
        println!("Собрано собственным backend Singularity: {}", binary.display());
        return Ok(());
    }

    eprintln!("Singularity backend не сработал ({}); переключаюсь на C backend.", native.unwrap_err());
    let generated_c = temp.join(format!("cplus-{suffix}.c"));
    let fallback = run_backend("--c", &ir_path, &generated_c)
        .and_then(|()| build_c(&generated_c, &binary, link_args));
    let _ = fs::remove_file(&ir_path);
    let _ = fs::remove_file(&generated_c);
    fallback?;
    println!("Собрано резервным C backend: {}", binary.display());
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
    if args.len() == 2 && matches!(args[1].as_str(), "--version" | "-V" | "version") {
        println!("C+ {}", env!("CARGO_PKG_VERSION"));
        return ExitCode::SUCCESS;
    }
    if args.len() == 1 {
        println!("C+ · запуск программы");
        let input = match prompt_source_path() {
            Ok(path) => path,
            Err(error) => { eprintln!("ошибка: {error}"); return ExitCode::FAILURE; }
        };
        return match execute("run", &input, None, &[]) {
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
        return match execute("run", &input, None, &[]) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    if args.len() < 3 { usage(); return ExitCode::from(2); }
    let input = PathBuf::from(&args[2]);
    let mut output = None;
    let mut link_args = Vec::new();
    let mut index = 3;
    while index < args.len() {
        let option = &args[index];
        index += 1;
        match option.as_str() {
            "-o" => {
                let Some(path) = args.get(index) else { eprintln!("ошибка: после -o нужен путь"); return ExitCode::from(2); };
                output = Some(PathBuf::from(path));
                index += 1;
            }
            "--link-lib" => {
                let Some(name) = args.get(index) else { eprintln!("ошибка: после --link-lib нужно имя библиотеки"); return ExitCode::from(2); };
                if name.is_empty() || !name.chars().all(|ch| ch.is_ascii_alphanumeric() || matches!(ch, '_' | '+' | '-')) {
                    eprintln!("ошибка: неверное имя библиотеки `{name}`"); return ExitCode::from(2);
                }
                link_args.push(format!("-l{name}"));
                index += 1;
            }
            "--link-search" => {
                let Some(path) = args.get(index) else { eprintln!("ошибка: после --link-search нужен каталог"); return ExitCode::from(2); };
                link_args.push("-L".to_owned());
                link_args.push(path.clone());
                index += 1;
            }
            "--link-arg" => {
                let Some(argument) = args.get(index) else { eprintln!("ошибка: после --link-arg нужен аргумент линкера"); return ExitCode::from(2); };
                link_args.push(argument.clone());
                index += 1;
            }
            other => { eprintln!("ошибка: неизвестный параметр `{other}`"); usage(); return ExitCode::from(2); }
        }
    }
    if command != "build" && !link_args.is_empty() {
        eprintln!("ошибка: параметры --link-* поддерживаются только командой build");
        return ExitCode::from(2);
    }
    match execute(command, &input, output, &link_args) {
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
    fn formats_pixel_rectangles_as_native_preview_commands() {
        let output = format_terminal_ui("\x1ePIXEL_RECT\t4\t8\t12\t16\tff22aa\n").unwrap();
        assert!(output.contains("4,8 12x16 dp #ff22aa"));
        assert!(output.contains("Android host"));
    }
    #[test]
    fn interpreter_calls_c_ffi_for_integer_and_string_arguments() {
        let source = r#"unsafe extern "C" { fn strlen(value: *const u8) -> i64; fn llabs(value: i64) -> i64; }
fn main() { let length = unsafe { strlen("C+ FFI") }; let magnitude = unsafe { llabs(-17) }; print(length + magnitude); }"#;
        assert_eq!(run_source(source).unwrap(), "23\n");
    }
    #[test]
    fn encodes_dynamic_ffi_library_metadata_in_ir() {
        let ir = compile(r#"unsafe extern "C" from "./libexample.so" { fn cplus_example(value: i64) -> i64; }
fn main() { print(unsafe { cplus_example(17) }); }"#).unwrap();
        assert!(ir.contains("FFI_DECL\tcplus_example\ti64\t2e2f6c69626578616d706c652e736f\n"));
    }
    #[test]
    fn reports_missing_ffi_symbols_at_runtime() {
        let source = r#"unsafe extern "C" { fn cplus_symbol_that_does_not_exist_9f7a() -> i64; }
fn main() { print(unsafe { cplus_symbol_that_does_not_exist_9f7a() }); }"#;
        assert!(run_source(source).unwrap_err().contains("не удалось найти C ABI symbol"));
    }
    #[test]
    fn rejects_ffi_argument_type_mismatches() {
        let source = r#"unsafe extern "C" { fn strlen(value: *const u8) -> i64; }
fn main() { print(unsafe { strlen(3) }); }"#;
        assert!(compile(source).unwrap_err().contains("неверный тип аргумента"));
    }
    #[test]
    fn rejects_ffi_calls_outside_unsafe_blocks() {
        let source = r#"unsafe extern "C" { fn strlen(value: *const u8) -> i64; }
fn main() { print(strlen("bad")); }"#;
        assert!(compile(source).unwrap_err().contains("требует блока unsafe"));
    }
    #[test]
    fn compiles_game_menu_entries_for_main_cp() {
        let source = r#"fn main() { game("Змейка", "test/snake.cp"); game("Викторина", "test/quiz.cp"); }"#;
        let entries = game_entries(&compile(source).unwrap()).unwrap();
        assert_eq!(entries, vec![("Змейка".into(), "test/snake.cp".into()), ("Викторина".into(), "test/quiz.cp".into())]);
        assert!(list_games(source).unwrap().contains("746573742f736e616b652e6370"));
    }
    #[test]
    fn rejects_game_paths_outside_the_project() {
        let error = compile(r#"fn main() { game("bad", "../outside.cp"); }"#).unwrap_err();
        assert!(error.contains("относительным .cp файлом"));
    }
    #[test]
    fn interpreter_runs_mutable_state_and_while_loops() {
        let source = "fn main() { let mut count = 3; while (count > 0) { let snapshot = count; print(snapshot); count = count - 1; } print(count == 0); }";
        assert_eq!(run_source(source).unwrap(), "3\n2\n1\ntrue\n");
    }
    #[test]
    fn interpreter_runs_if_else_and_preserves_mutable_state() {
        let source = "fn main() { let mut score = 3; if (score > 2) { score = score + 4; } else { score = 0; } print(score); }";
        assert_eq!(run_source(source).unwrap(), "7\n");
    }
    #[test]
    fn interpreter_runs_boolean_operators_and_unary_minus() {
        let source = "fn main() { let n = -3; print(n); print(n <= -2 && !(n == -4)); print(true || false && false); let mut enabled = true; enabled = !enabled; print(enabled); }";
        assert_eq!(run_source(source).unwrap(), "-3\ntrue\ntrue\nfalse\n");
    }
    #[test]
    fn interpreter_runs_the_else_branch() {
        let source = "fn main() { let mut score = 1; if (score > 2) { score = 9; } else { score = 5; } print(score); }";
        assert_eq!(run_source(source).unwrap(), "5\n");
    }
    #[test]
    fn rejects_assignment_to_immutable_variables() {
        let error = compile("fn main() { let count = 1; count = 2; }").unwrap_err();
        assert!(error.contains("неизменяемую переменную"));
    }
    #[test]
    fn rejects_non_boolean_loop_conditions() {
        let error = compile("fn main() { while (1) { print(1); } }").unwrap_err();
        assert!(error.contains("условие while должно иметь тип bool"));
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
        assert!(compile("fn main() { let bad = \"x\" + 1; }").unwrap_err().contains("целые числа"));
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
