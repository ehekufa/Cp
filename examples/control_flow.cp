fn main() {
    let mut total = 0;
    for (let mut i = 0; i < 10; i = i + 1) {
        if (i == 2) { continue; }
        if (i == 7) { break; }
        total = total + i;
    }
    print(total); // 19
}
