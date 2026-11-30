#![allow(clippy::missing_safety_doc)]

#[allow(dead_code)]
#[path = "frontend.rs"]
mod compiler;

use std::{ffi::{CStr, CString}, os::raw::c_char, panic::{catch_unwind, AssertUnwindSafe}};

fn into_c_string(value: String) -> *mut c_char {
    CString::new(value)
        .unwrap_or_else(|_| CString::new("Ошибка: результат содержит нулевой байт.").expect("static message has no NUL"))
        .into_raw()
}

/// Compile Ran source and execute it without a UI event.
#[no_mangle]
pub unsafe extern "C" fn ran_run_source(source: *const c_char) -> *mut c_char {
    ran_run_source_with_event(source, std::ptr::null())
}

/// Compile and execute Ran source, passing the id of the clicked built-in UI button.
#[no_mangle]
pub unsafe extern "C" fn ran_run_source_with_event(source: *const c_char, event_id: *const c_char) -> *mut c_char {
    if source.is_null() {
        return into_c_string("Ошибка: пустой исходный код.".to_owned());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        // JNI passes valid, NUL-terminated UTF-8 strings.
        let source = CStr::from_ptr(source).to_str().map_err(|_| "Ошибка: исходный код должен быть UTF-8.".to_owned())?;
        let event = if event_id.is_null() { None } else {
            Some(CStr::from_ptr(event_id).to_str().map_err(|_| "Ошибка: id кнопки должен быть UTF-8.".to_owned())?)
        };
        compiler::run_source_with_event(source, event).map_err(|error| format!("Ошибка: {error}"))
    }));
    match result {
        Ok(Ok(output)) => into_c_string(output),
        Ok(Err(error)) => into_c_string(error),
        Err(_) => into_c_string("Ошибка: внутренняя ошибка компилятора.".to_owned()),
    }
}

/// Load a Ran source file and expand local `.rh`/`.rn` imports relative to the project root.
#[no_mangle]
pub unsafe extern "C" fn ran_load_project_source(path: *const c_char) -> *mut c_char {
    if path.is_null() {
        return into_c_string("Ошибка: пустой путь к файлу.".to_owned());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        let path = CStr::from_ptr(path).to_str().map_err(|_| "Ошибка: путь должен быть UTF-8.".to_owned())?;
        compiler::load_project_source(std::path::Path::new(path)).map_err(|error| format!("Ошибка: {error}"))
    }));
    match result {
        Ok(Ok(source)) => into_c_string(source),
        Ok(Err(error)) => into_c_string(error),
        Err(_) => into_c_string("Ошибка: внутренняя ошибка компилятора.".to_owned()),
    }
}

/// Return main.rn's game menu as tab-separated hexadecimal UTF-8 fields.
#[no_mangle]
pub unsafe extern "C" fn ran_list_games(source: *const c_char) -> *mut c_char {
    if source.is_null() {
        return into_c_string("Ошибка: пустой main.rn.".to_owned());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        let source = CStr::from_ptr(source).to_str().map_err(|_| "Ошибка: main.rn должен быть UTF-8.".to_owned())?;
        compiler::list_games(source).map_err(|error| format!("Ошибка: {error}"))
    }));
    match result {
        Ok(Ok(menu)) => into_c_string(menu),
        Ok(Err(error)) => into_c_string(error),
        Err(_) => into_c_string("Ошибка: внутренняя ошибка компилятора.".to_owned()),
    }
}

/// Release a string returned by `ran_run_source` or `ran_list_games`.
#[no_mangle]
pub unsafe extern "C" fn ran_free_string(value: *mut c_char) {
    if !value.is_null() {
        // The pointer is allocated by `into_c_string` in this same library.
        drop(CString::from_raw(value));
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn c_abi_compiles_and_runs_ran_source() {
        let source = CString::new("fn main() { print(42); }").unwrap();
        unsafe {
            let result = ran_run_source(source.as_ptr());
            assert!(!result.is_null());
            assert_eq!(CStr::from_ptr(result).to_str().unwrap(), "42\n");
            ran_free_string(result);
        }
    }

    #[test]
    fn c_abi_executes_mutable_loops_in_shared_runtime() {
        let source = CString::new("fn main() { let mut count = 2; while (count > 0) { print(count); count = count - 1; } }").unwrap();
        unsafe {
            let result = ran_run_source(source.as_ptr());
            assert_eq!(CStr::from_ptr(result).to_str().unwrap(), "2\n1\n");
            ran_free_string(result);
        }
    }

    #[test]
    fn c_abi_executes_unsafe_system_ffi() {
        let source = CString::new(r#"unsafe extern "C" { fn strlen(value: *const u8) -> i64; } fn main() { print(unsafe { strlen("ffi") }); }"#).unwrap();
        unsafe {
            let result = ran_run_source(source.as_ptr());
            assert_eq!(CStr::from_ptr(result).to_str().unwrap(), "3\n");
            ran_free_string(result);
        }
    }

    #[test]
    fn c_abi_returns_menu_declared_by_main_rn() {
        let source = CString::new(r#"fn main() { game("Змейка", "test/snake.rn"); }"#).unwrap();
        unsafe {
            let result = ran_list_games(source.as_ptr());
            let menu = CStr::from_ptr(result).to_str().unwrap();
            assert!(menu.contains("746573742f736e616b652e726e"));
            ran_free_string(result);
        }
    }

    #[test]
    fn joystick_axes_persist_between_host_tick_events_and_reset_on_release() {
        let source = r#"fn main() { Joystick(120, 240, 96, "move"); print(joystick_x("move")); print(joystick_y("move")); print(joystick_active("move")); }"#;
        let initial = compiler::run_source_with_event(source, None).unwrap();
        assert!(initial.contains("0\n0\nfalse\n"));
        let moved = compiler::run_source_with_event(source, Some("__ran_joy__:6d6f7665:75:-25:1")).unwrap();
        assert!(moved.contains("75\n-25\ntrue\n"));
        let tick = compiler::run_source_with_event(source, Some("__ran_tick")).unwrap();
        assert!(tick.contains("75\n-25\ntrue\n"));
        let released = compiler::run_source_with_event(source, Some("__ran_joy__:6d6f7665:0:0:0")).unwrap();
        assert!(released.contains("0\n0\nfalse\n"));
    }

    #[test]
    fn c_abi_runs_builtin_ui_buttons_with_click_events() {
        let source = r#"fn main() { label("Привет"); if (button("play", "Играть")) { print("clicked"); } }"#;
        let initial = compiler::run_source_with_event(source, None).unwrap();
        assert!(initial.contains("\x1eLABEL\t"));
        assert!(initial.contains("\x1eBUTTON\t706c6179\t"));
        assert!(!initial.contains("clicked\n"));
        let clicked = compiler::run_source_with_event(source, Some("play")).unwrap();
        assert!(clicked.contains("clicked\n"));
        assert!(clicked.contains("\x1eBUTTON\t706c6179\t"));
    }

    #[test]
    fn mutable_ran_game_state_survives_button_events_and_string_rows_render() {
        let source = r#"let mut count = 0; fn main() { if (button("next", "Следующий ход")) { count = count + 1; } let row = "Шаг: " + "счётчик"; print(row); print(count); }"#;
        let first = compiler::run_source_with_event(source, None).unwrap();
        assert!(first.contains("Шаг: счётчик\n0\n"));
        let second = compiler::run_source_with_event(source, Some("next")).unwrap();
        assert!(second.contains("Шаг: счётчик\n1\n"));
        let third = compiler::run_source_with_event(source, Some("next")).unwrap();
        assert!(third.contains("Шаг: счётчик\n2\n"));
        let restarted = compiler::run_source_with_event(source, None).unwrap();
        assert!(restarted.contains("Шаг: счётчик\n0\n"));
    }

    #[test]
    fn snake_rn_runs_source_written_gameplay_and_persists_moves() {
        let source = include_str!("../test/snake.rn");
        assert!(source.lines().filter(|line| !line.trim().is_empty() && !line.trim().starts_with("//")).count() >= 30);
        let first = compiler::run_source_with_event(source, None).unwrap();
        assert!(first.contains("Очки:\n0\n"));
        assert!(!first.contains("\x1eSNAKE\n"));
        let one_step = compiler::run_source_with_event(source, Some("snake_right")).unwrap();
        assert!(one_step.contains("Очки:\n0\n"));
        let ate_food = compiler::run_source_with_event(source, Some("snake_right")).unwrap();
        assert!(ate_food.contains("Очки:\n1\n"));
        assert!(ate_food.contains("\x1eBUTTON\t736e616b655f7269676874\t"));
    }

    #[test]
    fn c_abi_runs_image_and_audio_resource_commands() {
        let source = r#"fn main() { let x = 10; image("assets/sprite.png", x + 2, 24, 160, 90); play_sound("assets/click.wav"); play_music("assets/theme.ogg"); stop_music(); }"#;
        let output = compiler::run_source(source).unwrap();
        assert!(output.contains("\x1eIMAGE\t6173736574732f7370726974652e706e67\t12\t24\t160\t90\n"));
        assert!(output.contains("\x1eSOUND\t6173736574732f636c69636b2e776176\n"));
        assert!(output.contains("\x1eMUSIC\t6173736574732f7468656d652e6f6767\n"));
        assert!(output.contains("\x1eSTOP_MUSIC\n"));
    }

    #[test]
    fn three_dimensional_snake_example_exposes_six_axis_controls_and_tick() {
        let source = include_str!("../examples/snake_3d.rn");
        let first = compiler::run_source_with_event(source, None).unwrap();
        assert!(first.contains("\x1eSCENE3D\t8\t6\t8\n"));
        assert!(first.contains("\x1eBUTTON\t785f6d696e7573\t"));
        assert!(first.contains("\x1eBUTTON\t7a5f706c7573\t"));
        assert_eq!(first.matches("\x1eBOX3D\t").count(), 4);
        let moved = compiler::run_source_with_event(source, Some("__ran_tick")).unwrap();
        assert_eq!(moved.matches("\x1eBOX3D\t").count(), 4);
        let turned = compiler::run_source_with_event(source, Some("y_plus")).unwrap();
        assert!(turned.contains("\x1eBOX3D\t4\t2\t3\t1\t1\t1\t8df5bb\n"));
    }

    #[test]
    fn c_abi_serializes_pixel_art_rectangles_for_the_android_renderer() {
        let output = compiler::run_source("fn main() { pixel(1, 2, 0x123456); pixel_rect(4, 6, 8, 10, 0xffcc00); }").unwrap();
        assert!(output.contains("\x1ePIXEL_RECT\t1\t2\t1\t1\t123456\n"));
        assert!(output.contains("\x1ePIXEL_RECT\t4\t6\t8\t10\tffcc00\n"));
    }

    #[test]
    fn c_abi_dispatches_builtin_snake_game_view() {
        let output = compiler::run_source("fn main() { snake(); }").unwrap();
        assert!(output.contains("\x1eSNAKE\n"));
    }

    #[test]
    fn c_abi_rejects_unsafe_media_paths_and_dimensions() {
        assert!(compiler::run_source(r#"fn main() { image("../secret.png", 0, 0, 10, 10); }"#).is_err());
        assert!(compiler::run_source(r#"fn main() { play_sound("assets/../../secret.wav"); }"#).is_err());
        assert!(compiler::run_source(r#"fn main() { image("assets/sprite.png", 0, 0, 0, 10); }"#).is_err());
    }

    #[test]
    fn c_abi_returns_compiler_errors_as_text() {
        let source = CString::new("fn main() { print(missing); }").unwrap();
        unsafe {
            let result = ran_run_source(source.as_ptr());
            assert!(CStr::from_ptr(result).to_str().unwrap().starts_with("Ошибка:"));
            ran_free_string(result);
        }
    }
}
