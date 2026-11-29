// Fixed arrays can be passed to typed functions without global state.
// The argument is copied; mutations stay local to the receiving function.
fn print_pair(values: [i64]) {
    print(values[0]);
    print(values[1]);
}

fn main() {
    let mut coordinates = [12, 34];
    print_pair(coordinates);
    coordinates[0] = 56;
    print_pair(coordinates);
}
