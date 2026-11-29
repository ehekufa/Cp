// Native C-backend support for non-recursive C+ functions.
fn add(left: i64, right: i64) -> i64 {
    return left + right;
}

fn sum_pair(values: [i64]) -> i64 {
    return add(values[0], values[1]);
}

fn scale(value: f64, factor: f64) -> f64 {
    return value * factor;
}

fn identity(value: i64) -> i64 {
    return value;
}

fn positive(value: i64) -> i64 {
    if (value > 0) {
        return value;
    } else {
        return 0;
    }
}

fn main() {
    let mut value = 100;
    let values = [2, 3];
    value = sum_pair(values);
    print(value);
    print(scale(1.5, 2.0));
    print(identity(value));
    print(positive(value));
}
