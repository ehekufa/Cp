#[path = "frontend.rs"]
mod frontend;
use frontend::{compile_with_frontend, decode_hex, game_entries, load_mapped_project, run_compiled, Frontend};
#[cfg(test)]
use frontend::{compile, list_games, load_project_source, run_source, run_source_checked};
use std::{env, fs, path::{Path, PathBuf}, process::{Command, ExitCode}};

fn usage() {
    eprintln!(
        "Singularity · Ran compiler v{}\n\nUsage:\n  rn --version                                   показать версию компилятора\n  rn                                             интерактивно запустить main.rn или указанный файл\n  rn new <name> [--template game|3d|cli]         создать новый проект Ran (по умолчанию: game)\n  rn run [file.rn|project/] [--check-leaks] [-- args...]  запустить interpreter; в папке ищется main.rn\n  rn check <file.rn|project/>                    проверить синтаксис и типы без запуска\n  rn emit-c <file.rn> [-o output.c]              сгенерировать переносимый C11 код\n  rn emit-asm <file.rn> [-o output.s]            нативный ассемблер (Linux x86-64, без fallback)\n  rn build <file.rn|project/> [-o program] [--backend auto|native|c] [--android] [--link-lib NAME] [--link-search DIR] [--link-arg ARG]\n  rn <run|check|emit-c|emit-asm|build> <path> --ran-lexer  экспериментальный лексер на Ran (без --android)\n  rn <run|check|emit-c|emit-asm|build> <path> --ran-parser  также разбирать выражения, простые инструкции, заголовки и границы блоков на Ran (без --android)",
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
            match fs::create_dir(&dir) {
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
        .arg("-I").arg(&runtime).arg("-std=c11").arg("-O2");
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

fn find_android_sdk_root(ran_root: &Path) -> Option<PathBuf> {
    for var in ["ANDROID_SDK_ROOT", "ANDROID_HOME"] {
        if let Ok(value) = env::var(var) {
            let trimmed = value.trim();
            if !trimmed.is_empty() && Path::new(trimmed).is_dir() {
                return Some(PathBuf::from(trimmed));
            }
        }
    }
    let local_props = ran_root.join("local.properties");
    if let Ok(contents) = fs::read_to_string(local_props) {
        for line in contents.lines() {
            if let Some(rest) = line.trim().strip_prefix("sdk.dir=") {
                let unescaped = rest.replace("\\:", ":").replace("\\\\", "\\");
                if Path::new(&unescaped).is_dir() {
                    return Some(PathBuf::from(unescaped));
                }
            }
        }
    }
    None
}

fn build_android(input: &Path, output: Option<PathBuf>) -> Result<(), String> {
    let canonical_entry = input.canonicalize().map_err(|error| format!("{}: {error}", input.display()))?;
    let project_dir = canonical_entry.parent().ok_or_else(|| "не удалось определить каталог проекта".to_owned())?;
    let ran_root = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let gradle_wrapper = if cfg!(windows) { ran_root.join("gradlew.bat") } else { ran_root.join("gradlew") };
    if !ran_root.join("app/build.gradle").is_file() {
        return Err(format!("Singularity Android: Gradle-проект не найден в {}", ran_root.display()));
    }
    let gradle = env::var_os("GRADLE").filter(|value| !value.is_empty()).unwrap_or_else(|| {
        if gradle_wrapper.is_file() { gradle_wrapper.into_os_string() }
        else if cfg!(windows) { "gradle.bat".into() } else { "gradle".into() }
    });
    if find_android_sdk_root(&ran_root).is_none() {
        return Err(
            "Android SDK не найден: укажите ANDROID_SDK_ROOT или ANDROID_HOME (и Android NDK 27.2.12479018 + Rust targets aarch64-linux-android, x86_64-linux-android), либо соберите APK через GitHub Actions (.github/workflows/builds.yml)"
                .into(),
        );
    }

    let apk_destination = output.unwrap_or_else(|| {
        let stem = if canonical_entry.file_stem().and_then(|s| s.to_str()) == Some("main") {
            project_dir.file_name().and_then(|s| s.to_str()).unwrap_or("ran-app")
        } else {
            canonical_entry.file_stem().and_then(|s| s.to_str()).unwrap_or("ran-app")
        };
        project_dir.join(format!("{stem}.apk"))
    });

    println!("Сборка Android APK для {}...", canonical_entry.display());
    let mut command = Command::new(&gradle);
    command.current_dir(&ran_root).args(["--no-daemon", "--stacktrace", ":app:assembleDebug"]);
    let default_entry = ran_root.join("main.rn").canonicalize().ok();
    if default_entry.as_ref() != Some(&canonical_entry) {
        command.arg(format!("-PranEntry={}", canonical_entry.display()))
            .arg(format!("-PranProjectDir={}", project_dir.display()));
    }
    let status = command
        .status()
        .map_err(|error| format!("Singularity Android: не удалось запустить Gradle ({}): {error}; установите Gradle 8.9 или задайте GRADLE", gradle.to_string_lossy()))?;
    if !status.success() {
        return Err(format!(
            "Gradle :app:assembleDebug завершился с кодом {}",
            status.code().unwrap_or(-1)
        ));
    }
    let built_apk = ran_root.join("app").join("build").join("outputs").join("apk").join("debug").join("app-debug.apk");
    if !built_apk.is_file() {
        return Err(format!("Gradle завершился успешно, но APK не найден по пути {}", built_apk.display()));
    }
    if let Some(parent) = apk_destination.parent() {
        if !parent.as_os_str().is_empty() {
            fs::create_dir_all(parent).map_err(|error| format!("не удалось создать каталог для APK: {error}"))?;
        }
    }
    fs::copy(&built_apk, &apk_destination)
        .map_err(|error| format!("не удалось скопировать APK в {}: {error}", apk_destination.display()))?;
    println!("Android APK собран: {}", apk_destination.display());
    Ok(())
}

fn scaffold_project(target_dir: &Path, template: &str) -> Result<(), String> {
    if !matches!(template, "game" | "3d" | "cli") {
        return Err(format!("неизвестный шаблон `{template}`; поддерживаются: game, 3d, cli"));
    }
    let project_name = target_dir
        .file_name()
        .and_then(|name| name.to_str())
        .filter(|name| !name.is_empty() && *name != "." && *name != "..")
        .ok_or_else(|| "укажите корректное имя каталога проекта, например: rn new my_game".to_owned())?;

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
        "[package]\nname = \"{project_name}\"\nversion = \"0.1.0\"\nran_edition = \"2026\"\ntemplate = \"{template}\"\nentry = \"main.rn\"\n\n[targets]\ndesktop = \"ran-raylib\"\nandroid = \"rn build . --android -o {project_name}.apk\"\nnative = \"rn build main.rn -o {project_name}\"\n"
    );

    let (header_rel, header_src, main_src, readme_src) = match template {
        "game" => (
            "include/game_math.rh",
            r#"// Вспомогательные функции 2D-игры Ran (ограничение координат и AABB-коллизии).
fn clamp_i64(value: i64, low: i64, high: i64) -> i64 {
    if (value < low) { return low; }
    if (value > high) { return high; }
    return value;
}

fn aabb_overlaps(ax: i64, ay: i64, aw: i64, ah: i64, bx: i64, by: i64, bw: i64, bh: i64) -> bool {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}
"#,
            format!(
                r#"// {project_name} — стартовая 2D-игра на Ran (`rn new {project_name} --template game`).
import "include/game_math.rh";

enum Phase {{ Menu, Playing }}

let mut phase = Phase::Menu;
let mut player_x = 80;
let mut player_y = 60;
let mut coin_x = 180;
let mut coin_y = 60;
let mut score = 0;

fn draw_arena() {{
    // Фон, внутренняя рамка, золотая монета и герой
    pixel_rect(0, 0, 240, 140, 0x0b1628);
    pixel_rect(4, 4, 232, 132, 0x132642);
    pixel_rect(coin_x, coin_y, 12, 12, 0xffd54a);
    pixel_rect(player_x, player_y, 16, 16, 0x38bdf8);
    pixel_rect(player_x + 4, player_y + 4, 3, 3, 0xffffff);
    pixel_rect(player_x + 9, player_y + 4, 3, 3, 0xffffff);
}}

fn main() {{
    match phase {{
        Phase::Menu => {{
            label("{project_name} · Ran 2D");
            label("Соберите золотые монеты джойстиком или стрелками");
            draw_arena();
            if (button("play", "PLAY")) {{
                phase = Phase::Playing;
            }}
        }}
        Phase::Playing => {{
            if (joystick_active("move")) {{
                let dx = joystick_x("move") / 16;
                let dy = joystick_y("move") / 16;
                player_x = clamp_i64(player_x + dx, 8, 216);
                player_y = clamp_i64(player_y + dy, 8, 116);
            }}
            if (aabb_overlaps(player_x, player_y, 16, 16, coin_x, coin_y, 12, 12)) {{
                score = score + 1;
                coin_x = 20 + ((coin_x + 57) - ((coin_x + 57) / 184) * 184);
                coin_y = 16 + ((coin_y + 39) - ((coin_y + 39) / 96) * 96);
            }}
            label("{project_name} · Очки:");
            print(score);
            draw_arena();
            Joystick(150, 800, 112, "move");
            if (button("menu", "MENU")) {{
                phase = Phase::Menu;
            }}
        }}
    }}
}}
"#
            ),
            format!(
                "# {project_name}\n\n2D game project created with `rn new {project_name} --template game`.\n\n## Commands\n\n```bash\nrn check main.rn\nrn run .\nrn run --check-leaks .\nrn build . --android -o {project_name}.apk\n```\n\nRun with the desktop Raylib host (`ran-raylib main.rn`) to play with 2D pixel graphics and keyboard/mouse controls.\n"
            ),
        ),
        "3d" => (
            "include/camera_rig.rh",
            r#"// Вспомогательные функции 3D-камеры и границ арены Ran.
fn wrap_yaw(angle: i64) -> i64 {
    let mut result = angle;
    while (result >= 360) { result = result - 360; }
    while (result < 0) { result = result + 360; }
    return result;
}

fn clamp_coord(value: i64, low: i64, high: i64) -> i64 {
    if (value < low) { return low; }
    if (value > high) { return high; }
    return value;
}
"#,
            format!(
                r#"// {project_name} — стартовая 3D-сцена на Ran (`rn new {project_name} --template 3d`).
import "include/camera_rig.rh";

let mut player_x = 4;
let mut player_z = 4;
let mut yaw = 0;

fn main() {{
    if (joystick_active("look")) {{
        yaw = wrap_yaw(yaw + joystick_x("look") / 20);
    }}
    if (joystick_active("move")) {{
        let mx = joystick_x("move");
        let my = joystick_y("move");
        if (mx > 30) {{ player_x = clamp_coord(player_x + 1, 2, 13); }}
        if (mx < -30) {{ player_x = clamp_coord(player_x - 1, 2, 13); }}
        if (my < -30) {{ player_z = clamp_coord(player_z + 1, 2, 13); }}
        if (my > 30) {{ player_z = clamp_coord(player_z - 1, 2, 13); }}
    }}
    if (button("reset", "RESET")) {{
        player_x = 4;
        player_z = 4;
        yaw = 0;
    }}

    label("{project_name} · Ran 3D");
    scene3d(16, 6, 16);
    box3d(0, 0, 0, 16, 1, 16, 0x172536);
    box3d(0, 1, 0, 16, 4, 1, 0x33536e);
    box3d(0, 1, 15, 16, 4, 1, 0x33536e);
    box3d(0, 1, 1, 1, 4, 14, 0x29465e);
    box3d(15, 1, 1, 1, 4, 14, 0x29465e);
    box3d(8, 1, 8, 2, 2, 2, 0x38bdf8);
    box3d(11, 1, 11, 1, 3, 1, 0xf24f68);
    camera3d(player_x, 2, player_z, yaw);

    Joystick(150, 760, 112, "move");
    Joystick(850, 760, 104, "look");
}}
"#
            ),
            format!(
                "# {project_name}\n\n3D scene project created with `rn new {project_name} --template 3d`.\n\n## Commands\n\n```bash\nrn check main.rn\nrn run .\nrn build . --android -o {project_name}.apk\n```\n\nOpen `main.rn` with `ran-raylib main.rn` for an interactive 3D viewport.\n"
            ),
        ),
        _ => (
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
        ),
    };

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

fn choose_game(entries: &[(String, String)], project_root: &Path, check_leaks: bool, frontend: Frontend) -> Result<(), String> {
    use std::io::{self, Write};
    println!("Приложения из main.rn:");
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
    execute("run", &project_root.join(relative_path), None, &[], check_leaks, false, frontend, Backend::Auto, &[])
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
            output.push_str(&format!("[ПИКСЕЛЬНЫЙ ПРЯМОУГОЛЬНИК] {},{} {}x{} dp #{} (визуализация: ran-raylib / Android host)\n", fields[0], fields[1], fields[2], fields[3], fields[4]));
        } else if let Some(joystick_fields) = content.strip_prefix("\x1eJOYSTICK\t") {
            let fields: Vec<&str> = joystick_fields.split('\t').collect();
            if fields.len() != 4 { return Err("поврежденная команда Joystick в runtime".into()); }
            output.push_str(&format!("[ДЖОЙСТИК] центр {},{} (0..1000), диаметр {} dp · назначение {}\n", fields[0], fields[1], fields[2], decode_hex(fields[3])?));
        } else if let Some(scene_fields) = content.strip_prefix("\x1eSCENE3D\t") {
            let fields: Vec<&str> = scene_fields.split('\t').collect();
            if fields.len() != 3 { return Err("поврежденная команда scene3d в runtime".into()); }
            output.push_str(&format!("[3D-СЦЕНА] объём {}×{}×{} (визуализация: ran-raylib)\n", fields[0], fields[1], fields[2]));
        } else if let Some(camera_fields) = content.strip_prefix("\x1eCAMERA3D\t") {
            let fields: Vec<&str> = camera_fields.split('\t').collect();
            if fields.len() != 4 { return Err("поврежденная команда camera3d в runtime".into()); }
            output.push_str(&format!("[3D-КАМЕРА] CAMERA3D {},{},{} поворот {}°\n", fields[0], fields[1], fields[2], fields[3]));
        } else if let Some(box_fields) = content.strip_prefix("\x1eBOX3D\t") {
            let fields: Vec<&str> = box_fields.split('\t').collect();
            if fields.len() != 7 { return Err("поврежденная команда box3d в runtime".into()); }
            output.push_str(&format!("[3D-КУБ] {},{},{} {}×{}×{} #{}\n", fields[0], fields[1], fields[2], fields[3], fields[4], fields[5], fields[6]));
        } else if let Some(path_hex) = content.strip_prefix("\x1eSOUND\t") {
            output.push_str("[ЗВУК] ");
            output.push_str(&decode_hex(path_hex)?);
            output.push_str(" (воспроизведение доступно в Android/desktop host)\n");
        } else if let Some(path_hex) = content.strip_prefix("\x1eMUSIC\t") {
            output.push_str("[МУЗЫКА] ");
            output.push_str(&decode_hex(path_hex)?);
            output.push_str(" (воспроизведение доступно в Android/desktop host)\n");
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

fn execute(command: &str, input: &Path, output: Option<PathBuf>, link_args: &[String], check_leaks: bool, android: bool, frontend: Frontend, requested_backend: Backend, program_args: &[String]) -> Result<(), String> {
    let input = if input.is_dir() { input.join("main.rn") } else { input.to_path_buf() };
    let source = load_mapped_project(&input)?;
    let ir = compile_with_frontend(&source.text, frontend).map_err(|error| source.diagnostic(&input, &error))?;
    if command == "check" { println!("{}: OK", input.display()); return Ok(()); }
    if command != "emit-c" && command != "emit-asm" && command != "build" && command != "run" { return Err("неизвестная команда".into()); }
    if command == "run" {
        let entries = game_entries(&ir)?;
        if !entries.is_empty() {
            return choose_game(&entries, input.parent().unwrap_or_else(|| Path::new(".")), check_leaks, frontend);
        }
        let result = run_compiled(&ir, &source.text, check_leaks, program_args);
        let output = result.map_err(|error| format!("{}: {error}", input.display()))?;
        print!("{}", format_terminal_ui(&output)?);
        return Ok(());
    }
    if command == "build" && android {
        return build_android(&input, output);
    }

    let result = (|| -> Result<(), String> {
        let default_extension = match command {
            "emit-c" => "c", "emit-asm" => "s", _ if cfg!(windows) => "exe", _ => "",
        };
        let destination = output.unwrap_or_else(|| input.with_extension(default_extension));
        let parent = destination.parent().filter(|path| !path.as_os_str().is_empty()).unwrap_or_else(|| Path::new("."));
        // Keep a normal absolute path for external tools. On Windows,
        // canonicalize() adds a verbatim prefix that some GCC tools reject.
        let parent = std::path::absolute(parent).map_err(|error| format!("каталог вывода {}: {error}", parent.display()))?;
        let workspace = Workspace::create(&parent)?;
        let ir_path = workspace.0.join("program.ir");
        fs::write(&ir_path, ir).map_err(|error| format!("не удалось записать IR: {error}"))?;
        let backend = prepare_backend(&workspace)?;
        let assembly = workspace.0.join("program.s");
        let c = workspace.0.join("program.c");
        let binary = workspace.0.join(if cfg!(windows) { "program.exe" } else { "program" });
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
        Ok(())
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
        return match execute("run", &input, None, &[], false, false, Frontend::Rust, Backend::Auto, &[]) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    let command = &args[1];
    if command == "new" {
        if args.len() < 3 {
            eprintln!("ошибка: укажите имя проекта: rn new <name> [--template game|3d|cli]");
            return ExitCode::from(2);
        }
        let target = PathBuf::from(&args[2]);
        let mut template = "game".to_owned();
        let mut index = 3;
        while index < args.len() {
            match args[index].as_str() {
                "--template" | "-t" => {
                    let Some(value) = args.get(index + 1) else {
                        eprintln!("ошибка: после --template укажите game, 3d или cli");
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
        return match execute("run", &input, None, &[], false, false, Frontend::Rust, Backend::Auto, &[]) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    if command == "run" && args.len() == 3 && args[2] == "--check-leaks" {
        let input = match prompt_source_path() {
            Ok(path) => path,
            Err(error) => { eprintln!("ошибка: {error}"); return ExitCode::FAILURE; }
        };
        return match execute("run", &input, None, &[], true, false, Frontend::Rust, Backend::Auto, &[]) {
            Ok(()) => ExitCode::SUCCESS,
            Err(error) => { eprintln!("ошибка: {error}"); ExitCode::FAILURE }
        };
    }
    if args.len() < 3 { usage(); return ExitCode::from(2); }
    let mut input: Option<PathBuf> = None;
    let mut output = None;
    let mut link_args = Vec::new();
    let mut check_leaks = false;
    let mut android = false;
    let mut frontend = Frontend::default();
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
            "--ran-lexer" => {
                if matches!(frontend, Frontend::Rust) { frontend = Frontend::RanLexer; }
            }
            "--ran-parser" => {
                frontend = Frontend::RanParser;
            }
            "--android" => {
                android = true;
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
    if command != "build" && (!link_args.is_empty() || android) {
        eprintln!("ошибка: параметры --android и --link-* поддерживаются только командой build");
        return ExitCode::from(2);
    }
    if command != "run" && check_leaks {
        eprintln!("ошибка: параметр --check-leaks поддерживается только командой run (для бинарников используйте RAN_CHECK_LEAKS=1)");
        return ExitCode::from(2);
    }
    if android && !matches!(frontend, Frontend::Rust) {
        eprintln!("ошибка: экспериментальные --ran-lexer и --ran-parser не поддерживаются с --android");
        return ExitCode::from(2);
    }
    if requested_backend.is_some() && (command != "build" || android) {
        eprintln!("ошибка: --backend доступен только для настольного build");
        return ExitCode::from(2);
    }
    match execute(command, &input, output, &link_args, check_leaks, android, frontend, requested_backend.unwrap_or_default(), program_args) {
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
    fn formats_pixel_rectangles_as_native_preview_commands() {
        let output = format_terminal_ui("\x1ePIXEL_RECT\t4\t8\t12\t16\tff22aa\n").unwrap();
        assert!(output.contains("4,8 12x16 dp #ff22aa"));
        assert!(output.contains("Android host"));
    }
    #[test]
    fn interpreter_calls_c_ffi_for_integer_and_string_arguments() {
        let source = r#"unsafe extern "C" { fn strlen(value: *const u8) -> i64; fn llabs(value: i64) -> i64; }
fn main() { let length = unsafe { strlen("Ran FFI") }; let magnitude = unsafe { llabs(-17) }; print(length + magnitude); }"#;
        assert_eq!(run_source(source).unwrap(), "24\n");
    }
    #[test]
    fn encodes_dynamic_ffi_library_metadata_in_ir() {
        let ir = compile(r#"unsafe extern "C" from "./libexample.so" { fn ran_example(value: i64) -> i64; }
fn main() { print(unsafe { ran_example(17) }); }"#).unwrap();
        assert!(ir.contains("FFI_DECL\tran_example\ti64\t2e2f6c69626578616d706c652e736f\n"));
    }
    #[test]
    fn reports_missing_ffi_symbols_at_runtime() {
        let source = r#"unsafe extern "C" { fn ran_symbol_that_does_not_exist_9f7a() -> i64; }
fn main() { print(unsafe { ran_symbol_that_does_not_exist_9f7a() }); }"#;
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
    fn compiles_game_menu_entries_for_main_rn() {
        let source = r#"fn main() { game("Змейка", "test/snake.rn"); game("Викторина", "test/quiz.rn"); }"#;
        let entries = game_entries(&compile(source).unwrap()).unwrap();
        assert_eq!(entries, vec![("Змейка".into(), "test/snake.rn".into()), ("Викторина".into(), "test/quiz.rn".into())]);
        assert!(list_games(source).unwrap().contains("746573742f736e616b652e726e"));
    }
    #[test]
    fn rejects_game_paths_outside_the_project() {
        let error = compile(r#"fn main() { game("bad", "../outside.rn"); }"#).unwrap_err();
        assert!(error.contains("относительным .rn файлом"));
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
    #[test]
    fn scaffolds_and_runs_all_project_templates() {
        let base = env::temp_dir().join(format!("ran-scaffold-test-{}", std::process::id()));
        let _ = fs::remove_dir_all(&base);
        fs::create_dir_all(&base).unwrap();
        for template in ["game", "3d", "cli"] {
            let dir = base.join(format!("demo_{template}"));
            scaffold_project(&dir, template).unwrap();
            assert!(dir.join("ran.toml").is_file());
            assert!(dir.join("main.rn").is_file());
            assert!(dir.join("README.md").is_file());
            let source = load_project_source(&dir.join("main.rn")).unwrap();
            let ir = compile(&source).unwrap();
            assert!(ir.starts_with("RAN_IR_V1\n"));
            let output = run_source_checked(&source).unwrap();
            match template {
                "game" => assert!(output.contains("\x1ePIXEL_RECT\t") && output.contains("\x1eBUTTON\t")),
                "3d" => assert!(output.contains("\x1eSCENE3D\t") && output.contains("\x1eCAMERA3D\t")),
                "cli" => assert!(output.contains("demo_cli ready\n4\n160\nhigh\n")),
                _ => unreachable!(),
            }
        }
        let non_empty_err = scaffold_project(&base.join("demo_game"), "game").unwrap_err();
        assert!(non_empty_err.contains("не пуст"));
        let bad_template_err = scaffold_project(&base.join("bad_tpl"), "unknown").unwrap_err();
        assert!(bad_template_err.contains("неизвестный шаблон"));
        let _ = fs::remove_dir_all(&base);
    }
}
