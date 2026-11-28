#![allow(clippy::missing_safety_doc)]

#[allow(dead_code)]
#[path = "main.rs"]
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

/// Release a string returned by `cplus_run_source`.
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
    fn c_abi_returns_compiler_errors_as_text() {
        let source = CString::new("fn main() { print(missing); }").unwrap();
        unsafe {
            let result = cplus_run_source(source.as_ptr());
            assert!(CStr::from_ptr(result).to_str().unwrap().starts_with("Ошибка:"));
            cplus_free_string(result);
        }
    }
}
