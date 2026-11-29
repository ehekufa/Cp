// Narrow C ABI FFI example. Run only trusted source: FFI can call native code.
unsafe extern "C" {
    fn strlen(value: *const u8) -> i64;
}

fn main() {
    let length = unsafe { strlen("C+ FFI") };
    print(length);
}
