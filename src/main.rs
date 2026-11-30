#[path = "frontend.rs"]
mod frontend;
use frontend::{compile, load_mapped_project};
use std::{env, fs, path::{Path, PathBuf}, process::{Command, ExitCode}};

fn usage() {
    eprintln!(
        "Singularity · Ran compiler v{}\n\nUsage:\n  rn --version                                   показать версию компилятора\n  rn                                             интерактивно запустить main.rn или указанный файл\n  rn new <name> [--template cli]                 создать консольный проект Ran\n  rn run [file.rn|project/] [--check-leaks] [-- args...]  скомпилировать и запустить нативный процесс; в папке ищется main.rn\n  rn check <file.rn|project/>                    проверить синтаксис и типы без запуска\n  rn emit-c <file.rn> [-o output.c]              сгенерировать переносимый C11 код\n  rn emit-asm <file.rn> [-o output.s]            нативный ассемблер (Linux x86-64, без fallback)\n  rn build <file.rn|project/> [-o program] [--backend auto|native|c] [--link-lib NAME] [--link-search DIR] [--link-arg ARG]",
        env!("CARGO_PKG_VERSION")
    );
}

#[derive(Clone, Copy, Default, PartialEq, Eq)]
enum Backend { #[default] Auto, Native, C }

struct Workspace(PathBuf);

impl Workspace {
    fn create(parent: &Path) -> Result<Self, String> {
        use std::sync::atomic::{AtomicUsize, Ordering};
        static NEXT: AtomicUsize = AtomicUsize::new(0);
        for _ in 0..64 {
            let dir = parent.join(format!(".singularity-{}-{}", std::process::id(), NEXT.fetch_add(1, Ordering::Relaxed)));
            let mut builder = fs::DirBuilder::new();
            #[cfg(unix)]
            {
                use std::os::unix::fs::DirBuilderExt;
                builder.mode(0o700);
            }
            match builder.create(&dir) {
                Ok(()) => return Ok(Self(dir)),
                Err(error) if error.kind() == std::io::ErrorKind::AlreadyExists => continue,
                Err(error) => return Err(format!("Singularity: не удалось создать рабочий каталог в {}: {error}", parent.display())),
            }
        }
        Err(format!("Singularity: не удалось выбрать рабочий каталог в {}", parent.display()))
    }
}

impl Drop for Workspace {
    fn drop(&mut self) { let _ = fs::remove_dir_all(&self.0); }
}

fn prepare_backend(workspace: &Workspace) -> Result<PathBuf, String> {
    let source = Path::new(env!("CARGO_MANIFEST_DIR")).join("backend/main.cpp");
    let binary = workspace.0.join(if cfg!(windows) { "singularity.exe" } else { "singularity" });
    let cxx = env::var_os("CXX").unwrap_or_else(|| "c++".into());
    let status = Command::new(&cxx).arg("-std=c++17").arg("-O2").arg(&source).arg("-o").arg(&binary)
        .status().map_err(|error| format!("Singularity: не удалось запустить CXX={}: {error}", cxx.to_string_lossy()))?;
    if !status.success() { return Err(format!("Singularity: сборка бэкенда {} завершилась с {status}", source.display())); }
    Ok(binary)
}

// Only an explicit native 'unsupported' result allows the automatic C11 path.
fn generate(backend: &Path, mode: &str, ir: &Path, output: &Path) -> Result<Option<String>, String> {
    let result = Command::new(backend).arg(mode).arg(ir).arg(output).output()
        .map_err(|error| format!("Singularity {mode}: не удалось запустить генератор: {error}"))?;
    if result.status.success() { return Ok(None); }
    let message = String::from_utf8_lossy(&result.stderr);
    let message = message.trim();
    if mode == "--singularity" && result.status.code() == Some(2) {
        return Ok(Some(message.to_owned()));
    }
    Err(format!("Singularity {mode}: {}{sep}{message}", result.status, sep = if message.is_empty() { "" } else { ": " }))
}

fn build_c(c_path: &Path, binary_path: &Path, link_args: &[String]) -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let runtime = root.join("runtime");
    let compiler = env::var("CC").unwrap_or_else(|_| "cc".into());
    let mut command = Command::new(compiler);
    command.arg(c_path).arg(runtime.join("ran_runtime.c"))
        .arg("-I").arg(&runtime).arg("-std=c11").arg("-O2").arg("-ffp-contract=off");
    if !cfg!(windows) { command.arg("-pthread").arg("-lm"); }
    if cfg!(any(target_os = "linux", target_os = "android")) { command.arg("-ldl"); }
    for argument in link_args { command.arg(argument); }
    let status = command.arg("-o").arg(binary_path)
        .status().map_err(|error| format!("не удалось запустить C-компилятор: {error}"))?;
    if status.success() { Ok(()) } else { Err(format!("Singularity C11: компиляция или линковка завершилась с {status}")) }
}

fn build_assembly(assembly_path: &Path, binary_path: &Path, link_args: &[String]) -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let runtime = root.join("runtime");
    let compiler = env::var("CC").unwrap_or_else(|_| "cc".into());
    let mut command = Command::new(compiler);
    command.arg(assembly_path).arg(runtime.join("ran_runtime.c"))
        .arg("-I").arg(&runtime).arg("-std=c11").arg("-O2").arg("-pthread").arg("-ldl");
    for argument in link_args { command.arg(argument); }
    let status = command.arg("-o").arg(binary_path)
        .status().map_err(|error| format!("не удалось запустить ассемблер/линкер: {error}"))?;
    if status.success() { Ok(()) } else { Err(format!("Singularity native: ассемблер или линкер завершился с {status}")) }
}

fn scaffold_project(target_dir: &Path, template: &str) -> Result<(), String> {
    if template != "cli" {
        return Err(format!("неизвестный шаблон `{template}`; поддерживается только cli"));
    }
    let project_name = target_dir
        .file_name()
        .and_then(|name| name.to_str())
        .filter(|name| !name.is_empty() && *name != "." && *name != "..")
        .ok_or_else(|| "укажите корректное имя каталога проекта, например: rn new my_app".to_owned())?;

    if target_dir.exists() {
        if !target_dir.is_dir() {
            return Err(format!("путь {} уже существует и не является каталогом", target_dir.display()));
        }
        let mut entries = fs::read_dir(target_dir)
            .map_err(|error| format!("не удалось прочитать каталог {}: {error}", target_dir.display()))?;
        if entries.next().is_some() {
            return Err(format!("каталог {} не пуст — выберите новое имя проекта", target_dir.display()));
        }
    }

    let include_dir = target_dir.join("include");
    fs::create_dir_all(&include_dir)
        .map_err(|error| format!("не удалось создать каталог {}: {error}", include_dir.display()))?;

    let ran_toml = format!(
        "[package]\nname = \"{project_name}\"\nversion = \"0.1.0\"\nran_edition = \"2026\"\ntemplate = \"{template}\"\nentry = \"main.rn\"\n\n[targets]\nandroid = \"rn build . --android -o {project_name}.apk\"\nnative = \"rn build main.rn -o {project_name}\"\n"
    );

    let (header_rel, header_src, main_src, readme_src) = (
            "include/math_utils.rh",
            r#"// Вспомогательные функции для CLI-проекта Ran.
fn factorial(n: i64) -> i64 {
    if (n <= 1) { return 1; }
    return n * factorial(n - 1);
}
"#,
            format!(
                r#"// {project_name} — стартовое консольное приложение на Ran (`rn new {project_name} --template cli`).
import "include/math_utils.rh";

struct Stats {{
    count: i64,
    total: i64,
}}

enum Grade {{ Low, High }}

fn classify(value: i64) -> Grade {{
    if (value >= 100) {{
        return Grade::High;
    }}
    return Grade::Low;
}}

fn main() {{
    let mut samples = alloc_array(4);
    defer free(samples);
    samples[0] = factorial(3);
    samples[1] = factorial(4);
    samples[2] = factorial(5);
    samples[3] = 10;

    let mut sum = 0;
    for (let mut i = 0; i < array_len(samples); i = i + 1) {{
        sum = sum + samples[i];
    }}
    let report = Stats {{ count: array_len(samples), total: sum }};
    print("{project_name} ready");
    print(report.count);
    print(report.total);

    let g = classify(report.total);
    match g {{
        Grade::Low => {{ print("low"); }}
        Grade::High => {{ print("high"); }}
    }}
}}
"#
            ),
            format!(
                "# {project_name}\n\nCLI / systems project created with `rn new {project_name} --template cli`.\n\n## Commands\n\n```bash\nrn check main.rn\nrn run --check-leaks .\nrn build main.rn -o {project_name}\nRAN_CHECK_LEAKS=1 ./{project_name}\n```\n"
            ),
    );

    fs::write(target_dir.join("ran.toml"), ran_toml)
        .map_err(|error| format!("не удалось записать ran.toml: {error}"))?;
    fs::write(target_dir.join(header_rel), header_src)
        .map_err(|error| format!("не удалось записать {header_rel}: {error}"))?;
    fs::write(target_dir.join("main.rn"), main_src)
        .map_err(|error| format!("не удалось записать main.rn: {error}"))?;
    fs::write(target_dir.join("README.md"), readme_src)
        .map_err(|error| format!("не удалось записать README.md: {error}"))?;

    println!("Создан проект Ran `{project_name}` (шаблон: {template}) в {}", target_dir.display());
    println!("  - {}/ran.toml", target_dir.display());
    println!("  - {}/{}", target_dir.display(), header_rel);
    println!("  - {}/main.rn", target_dir.display());
    println!("  - {}/README.md", target_dir.display());
    println!("\nДальше:");
    println!("  cd {}", target_dir.display());
    println!("  rn check main.rn");
    println!("  rn run .");
    Ok(())
}

fn execute(command: &str, input: &Path, output: Option<PathBuf>, link_args: &[String], check_leaks: bool, requested_backend: Backend, program_args: &[String]) -> Result<ExitCode, String> {
    let input = if input.is_dir() { input.join("main.rn") } else { input.to_path_buf() };
    let source = load_mapped_project(&input)?;
    let ir = compile(&source.text).map_err(|error| source.diagnostic(&input, &error))?;
    if command == "check" { println!("{}: OK", input.display()); return Ok(ExitCode::SUCCESS); }
    if command != "emit-c" && command != "emit-asm" && command != "build" && command != "run" { return Err("неизвестная команда".into()); }
    let result = (|| -> Result<ExitCode, String> {
        let default_extension = match command {
            "emit-c" => "c", "emit-asm" => "s", _ if cfg!(windows) => "exe", _ => "",
        };
        let destination = output.unwrap_or_else(|| input.with_extension(default_extension));
        let workspace = if command == "run" {
            Workspace::create(&env::temp_dir())?
        } else {
            let parent = destination.parent().filter(|path| !path.as_os_str().is_empty()).unwrap_or_else(|| Path::new("."));
            // Do not add the Windows verbatim path prefix, which some GCC tools reject.
            let parent = std::path::absolute(parent).map_err(|error| format!("каталог вывода {}: {error}", parent.display()))?;
            Workspace::create(&parent)?
        };
        let ir_path = workspace.0.join("program.ir");
        fs::write(&ir_path, ir).map_err(|error| format!("не удалось записать IR: {error}"))?;
        let backend = prepare_backend(&workspace)?;
        let assembly = workspace.0.join("program.s");
        let c = workspace.0.join("program.c");
        let binary = workspace.0.join(if cfg!(windows) { "program.exe" } else { "program" });
        if command == "run" {
            // C11 supports argv and the leak-checking runtime. No interpreter or fallback.
            generate(&backend, "--c", &ir_path, &c)?;
            build_c(&c, &binary, link_args)?;
            let mut process = Command::new(&binary);
            process.args(program_args);
            if check_leaks { process.env("RAN_CHECK_LEAKS", "1"); }
            let status = process.status().map_err(|error| format!("не удалось запустить программу: {error}"))?;
            #[cfg(unix)]
            {
                use std::os::unix::process::ExitStatusExt;
                if let Some(signal) = status.signal() { return Ok(ExitCode::from((128 + signal) as u8)); }
            }
            return Ok(status.code().and_then(|code| u8::try_from(code).ok()).map(ExitCode::from).unwrap_or(ExitCode::FAILURE));
        }
        let (artifact, message) = if command == "emit-c" {
            generate(&backend, "--c", &ir_path, &c)?;
            (&c, "C-код сохранён")
        } else if command == "emit-asm" {
            if let Some(reason) = generate(&backend, "--singularity", &ir_path, &assembly)? { return Err(reason); }
            (&assembly, "Ассемблер Singularity сохранён")
        } else {
            let native = if requested_backend == Backend::C { false } else {
                match generate(&backend, "--singularity", &ir_path, &assembly)? {
                    None => true,
                    Some(reason) if requested_backend == Backend::Native => return Err(reason),
                    Some(reason) => { eprintln!("{reason}; используется C backend."); false }
                }
            };
            if native {
                build_assembly(&assembly, &binary, link_args)?;
                (&binary, "Собрано собственным backend Singularity")
            } else {
                generate(&backend, "--c", &ir_path, &c)?;
                build_c(&c, &binary, link_args)?;
                (&binary, "Собрано через C backend")
            }
        };
        fs::rename(artifact, &destination).map_err(|error| format!("не удалось сохранить {}: {error}", destination.display()))?;
        println!("{message}: {}", destination.display());
        Ok(ExitCode::SUCCESS)
    })();
    result.map_err(|error| format!("{}: {error}", input.display()))
}

fn prompt_source_path() -> Result<PathBuf, String> {
    use std::io::{self, Write};
    eprint!("Какой файл Ran запустить? [main.rn]: ");
    io::stderr().flush().map_err(|error| format!("ошибка вывода приглашения: {error}"))?;
    let mut answer = String::new();
    io::stdin().read_line(&mut answer).map_err(|error| format!("не удалось прочитать имя файла: {error}"))?;
    let answer = answer.trim();
    Ok(if answer.is_empty() { PathBuf::from("main.rn") } else { PathBuf::from(answer) })
}

fn main() -> ExitCode {
    let args: Vec<String> = match env::args_os().map(|arg| arg.into_string()).collect() {
        Ok(args) => args,
        Err(_) => { eprintln!("ошибка: аргументы командной строки должны быть в UTF-8"); return ExitCode::from(2); }
    };
    if args.len() == 2 && matches!(args[1].as_str(), "--version" | "-V" | "version") {
        println!("Ran {} (Singularity)", env!("CARGO_PKG_VERSION"));
        return ExitCode::SUCCESS;
    }
    if args.len() == 2 && matches!(args[1].as_str(), "--help" | "-h" | "help") {
        usage();
        return ExitCode::SUCCESS;
    }
    if args.len() == 1 {
        println!("Ran · запуск программы");
        let input = match prompt_source_path() {
            Ok(path) => path,
            Err(error) => { eprintln!("ошибка: {error}"); return ExitCode::FAILURE; }
        };
        return match execute("run", &input, None, &[], false, Backend::Auto, &[]) {
            Ok(code) => code,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    let command = &args[1];
    if command == "new" {
        if args.len() < 3 {
            eprintln!("ошибка: укажите имя проекта: rn new <name> [--template cli]");
            return ExitCode::from(2);
        }
        let target = PathBuf::from(&args[2]);
        let mut template = "cli".to_owned();
        let mut index = 3;
        while index < args.len() {
            match args[index].as_str() {
                "--template" | "-t" => {
                    let Some(value) = args.get(index + 1) else {
                        eprintln!("ошибка: после --template укажите cli");
                        return ExitCode::from(2);
                    };
                    template = value.clone();
                    index += 2;
                }
                other => {
                    eprintln!("ошибка: неизвестный параметр `{other}` для команды new");
                    usage();
                    return ExitCode::from(2);
                }
            }
        }
        return match scaffold_project(&target, &template) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    if command == "run" && args.len() == 2 {
        let input = match prompt_source_path() {
            Ok(path) => path,
            Err(error) => { eprintln!("ошибка: {error}"); return ExitCode::FAILURE; }
        };
        return match execute("run", &input, None, &[], false, Backend::Auto, &[]) {
            Ok(code) => code,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    if command == "run" && args.len() == 3 && args[2] == "--check-leaks" {
        let input = match prompt_source_path() {
            Ok(path) => path,
            Err(error) => { eprintln!("ошибка: {error}"); return ExitCode::FAILURE; }
        };
        return match execute("run", &input, None, &[], true, Backend::Auto, &[]) {
            Ok(code) => code,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    if args.len() < 3 { usage(); return ExitCode::from(2); }
    let mut input: Option<PathBuf> = None;
    let mut output = None;
    let mut link_args = Vec::new();
    let mut check_leaks = false;
    let mut requested_backend = None;
    let mut index = 2;
    let mut program_args = &args[args.len()..];
    while index < args.len() {
        let option = &args[index];
        index += 1;
        match option.as_str() {
            "-o" => {
                let Some(path) = args.get(index) else { eprintln!("ошибка: после -o нужен путь"); return ExitCode::from(2); };
                output = Some(PathBuf::from(path));
                index += 1;
            }
            "--" if command == "run" => {
                program_args = &args[index..];
                break;
            }
            "--check-leaks" => {
                check_leaks = true;
            }
            "--ran-lexer" | "--ran-parser" => {
                eprintln!("ошибка: {option} удалён вместе с VM; автономный frontend Ran: singularity check <project>");
                return ExitCode::from(2);
            }
            "--android" => {
                eprintln!("ошибка: старый Android-плейграунд удалён; используйте tools/singularity-android-apk.sh для Android AOT");
                return ExitCode::from(2);
            }
            "--backend" => {
                let mode = args.get(index).map(String::as_str);
                requested_backend = match mode {
                    Some("auto") => Some(Backend::Auto), Some("native") => Some(Backend::Native), Some("c") => Some(Backend::C),
                    _ => { eprintln!("ошибка: --backend принимает auto, native или c"); return ExitCode::from(2); }
                };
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
            other if other.starts_with('-') => {
                eprintln!("ошибка: неизвестный параметр `{other}`");
                usage();
                return ExitCode::from(2);
            }
            path if input.is_none() => {
                input = Some(PathBuf::from(path));
            }
            other => {
                eprintln!("ошибка: лишний аргумент `{other}`");
                usage();
                return ExitCode::from(2);
            }
        }
    }
    let Some(input) = input else {
        eprintln!("ошибка: не указан путь к файлу или каталогу проекта");
        usage();
        return ExitCode::from(2);
    };
    if command != "build" && command != "run" && !link_args.is_empty() {
        eprintln!("ошибка: параметры --link-* поддерживаются только командами build и run");
        return ExitCode::from(2);
    }
    if command == "run" && output.is_some() {
        eprintln!("ошибка: для сохранения бинарника используйте build -o");
        return ExitCode::from(2);
    }
    if command != "run" && check_leaks {
        eprintln!("ошибка: параметр --check-leaks поддерживается только командой run (для бинарников используйте RAN_CHECK_LEAKS=1)");
        return ExitCode::from(2);
    }
    if requested_backend.is_some() && command != "build" {
        eprintln!("ошибка: --backend доступен только для настольного build");
        return ExitCode::from(2);
    }
    match execute(command, &input, output, &link_args, check_leaks, requested_backend.unwrap_or_default(), program_args) {
        Ok(code) => code,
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
        let ir = compile("fn main() { print(\"Привет\\nRan\"); }").unwrap();
        assert!(ir.contains("PRINT_S\tS"));
        assert!(ir.contains("0a52616e"));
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
    fn encodes_dynamic_ffi_library_metadata_in_ir() {
        let ir = compile(r#"unsafe extern "C" from "./libexample.so" { fn ran_example(value: i64) -> i64; }
fn main() { print(unsafe { ran_example(17) }); }"#).unwrap();
        assert!(ir.contains("FFI_DECL\tran_example\ti64\t2e2f6c69626578616d706c652e736f\n"));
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
}
