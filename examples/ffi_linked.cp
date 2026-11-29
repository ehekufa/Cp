// Demonstrates passing a user-linked native library through cp build.
unsafe extern "C" {
    fn cplus_test_add(value: i64) -> i64;
}

fn main() {
    print(unsafe { cplus_test_add(40) });
}
