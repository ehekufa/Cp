// Shared feature set exercised by the interpreter, Singularity, and C emitter.
unsafe extern "C" {
    fn strlen(value: *const u8) -> i64;
}

fn main() {
    let mut remaining = 3;
    while (remaining > 0) {
        if (remaining == 2) {
            print("middle");
        } else {
            print(remaining);
        }
        remaining = remaining - 1;
    }
    print(remaining == 0);
    print(unsafe { strlen("C+ FFI") });
}
