// Mutable state, integer comparisons, and while loops run in the shared C+ interpreter.
fn main() {
    let mut remaining = 5;
    while (remaining > 0) {
        print(remaining);
        remaining = remaining - 1;
    }
    print("Старт!");
}
