// Native C-backend coverage for the current [i64] slice.
let mut values = [5, 8];

fn main() {
    values[1] = 21;
    print(values[1]);
    print(array_len(values));

    let mut heap = alloc_array(2);
    heap[0] = 7;
    print(heap[0]);
    free(heap);
}
