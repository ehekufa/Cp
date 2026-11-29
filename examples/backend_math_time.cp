// Built-in math and time calls supported by the generated C backend.
import "math";
import "time";

fn main() {
    print(sqrt(9.0));
    print(abs_f64(-2.5));
    print(atan2(0.0, 1.0));
    print(sin(0.0));
    print(cos(0.0));

    let start = now_ms();
    print(elapsed_ms(start) >= 0);
    print(delta_seconds(start) >= 0.0);
    let sample = rand();
    print(sample >= 0.0 && sample < 1.0);
}
