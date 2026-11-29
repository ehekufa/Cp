// [i64] parameters share the same runtime array storage with the caller.
fn print_pair(values: [i64]) {
    print(values[0]);
    print(values[1]);
}

fn increment_first(values: [i64]) {
    values[0] = values[0] + 1;
}

fn main() {
    let mut coordinates = [12, 34];
    print_pair(coordinates);
    increment_first(coordinates);
    print_pair(coordinates);
}
