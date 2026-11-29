// Struct fields currently lower to independent typed IR slots.
struct Point {
    x: f64,
    y: f64,
    label: str,
    active: bool,
    visits: i64,
};

fn main() {
    let mut point = Point {
        x: 1.5,
        y: -2.0,
        label: "home",
        active: true,
        visits: 0,
    };
    point.x = point.x + 2.25;
    point.visits = point.visits + 1;
    print(point.x);
    print(point.y);
    print(point.label);
    print(point.active);
    print(point.visits);
}
