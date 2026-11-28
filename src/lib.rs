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

/// Compile C+ source and execute it without a UI event.
#[no_mangle]
pub unsafe extern "C" fn cplus_run_source(source: *const c_char) -> *mut c_char {
    cplus_run_source_with_event(source, std::ptr::null())
}

/// Compile and execute C+ source, passing the id of the clicked built-in UI button.
#[no_mangle]
pub unsafe extern "C" fn cplus_run_source_with_event(source: *const c_char, event_id: *const c_char) -> *mut c_char {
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

/// Return main.cp's game menu as tab-separated hexadecimal UTF-8 fields.
#[no_mangle]
pub unsafe extern "C" fn cplus_list_games(source: *const c_char) -> *mut c_char {
    if source.is_null() {
        return into_c_string("Ошибка: пустой main.cp.".to_owned());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        let source = CStr::from_ptr(source).to_str().map_err(|_| "Ошибка: main.cp должен быть UTF-8.".to_owned())?;
        compiler::list_games(source).map_err(|error| format!("Ошибка: {error}"))
    }));
    match result {
        Ok(Ok(menu)) => into_c_string(menu),
        Ok(Err(error)) => into_c_string(error),
        Err(_) => into_c_string("Ошибка: внутренняя ошибка компилятора.".to_owned()),
    }
}

/// Release a string returned by `cplus_run_source` or `cplus_list_games`.
#[no_mangle]
pub unsafe extern "C" fn cplus_free_string(value: *mut c_char) {
    if !value.is_null() {
        // The pointer is allocated by `into_c_string` in this same library.
        drop(CString::from_raw(value));
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn c_abi_compiles_and_runs_cplus_source() {
        let source = CString::new("fn main() { print(42); }").unwrap();
        unsafe {
            let result = cplus_run_source(source.as_ptr());
            assert!(!result.is_null());
            assert_eq!(CStr::from_ptr(result).to_str().unwrap(), "42\n");
            cplus_free_string(result);
        }
    }

    #[test]
    fn c_abi_executes_mutable_loops_in_shared_runtime() {
        let source = CString::new("fn main() { let mut count = 2; while (count > 0) { print(count); count = count - 1; } }").unwrap();
        unsafe {
            let result = cplus_run_source(source.as_ptr());
            assert_eq!(CStr::from_ptr(result).to_str().unwrap(), "2\n1\n");
            cplus_free_string(result);
        }
    }

    #[test]
    fn c_abi_executes_unsafe_system_ffi() {
        let source = CString::new(r#"unsafe extern "C" { fn strlen(value: *const u8) -> i64; } fn main() { print(unsafe { strlen("ffi") }); }"#).unwrap();
        unsafe {
            let result = cplus_run_source(source.as_ptr());
            assert_eq!(CStr::from_ptr(result).to_str().unwrap(), "3\n");
            cplus_free_string(result);
        }
    }

    #[test]
    fn c_abi_returns_menu_declared_by_main_cp() {
        let source = CString::new(r#"fn main() { game("Змейка", "test/snake.cp"); }"#).unwrap();
        unsafe {
            let result = cplus_list_games(source.as_ptr());
            let menu = CStr::from_ptr(result).to_str().unwrap();
            assert!(menu.contains("746573742f736e616b652e6370"));
            cplus_free_string(result);
        }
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
    fn c_abi_runs_image_and_audio_resource_commands() {
        let source = r#"fn main() { let x = 10; image("assets/sprite.png", x + 2, 24, 160, 90); play_sound("assets/click.wav"); play_music("assets/theme.ogg"); stop_music(); }"#;
        let output = compiler::run_source(source).unwrap();
        assert!(output.contains("\x1eIMAGE\t6173736574732f7370726974652e706e67\t12\t24\t160\t90\n"));
        assert!(output.contains("\x1eSOUND\t6173736574732f636c69636b2e776176\n"));
        assert!(output.contains("\x1eMUSIC\t6173736574732f7468656d652e6f6767\n"));
        assert!(output.contains("\x1eSTOP_MUSIC\n"));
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
            let result = cplus_run_source(source.as_ptr());
            assert!(CStr::from_ptr(result).to_str().unwrap().starts_with("Ошибка:"));
            cplus_free_string(result);
        }
    }
}
