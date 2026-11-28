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

/// Compile C+ source with the shared frontend and execute its IR interpreter backend.
#[no_mangle]
pub unsafe extern "C" fn cplus_run_source(source: *const c_char) -> *mut c_char {
    if source.is_null() {
        return into_c_string("Ошибка: пустой исходный код.".to_owned());
    }
    let result = catch_unwind(AssertUnwindSafe(|| {
        // The JNI bridge passes a valid, NUL-terminated UTF-8 string.
        let source = CStr::from_ptr(source).to_str().map_err(|_| "Ошибка: исходный код должен быть UTF-8.".to_owned())?;
        compiler::run_source(source).map_err(|error| format!("Ошибка: {error}"))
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
    fn c_abi_returns_compiler_errors_as_text() {
        let source = CString::new("fn main() { print(missing); }").unwrap();
        unsafe {
            let result = cplus_run_source(source.as_ptr());
            assert!(CStr::from_ptr(result).to_str().unwrap().starts_with("Ошибка:"));
            cplus_free_string(result);
        }
    }
}
