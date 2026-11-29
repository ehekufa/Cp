// Heap arrays use alloc_array(length), array_len(array), and free(array).
// Arrays passed as [i64] share their storage, so updates are visible to the caller.
struct Player {
    health: i64,
    alive: bool,
};

fn add(left: i64, right: i64) -> i64 {
    return left + right;
}

fn add_one(values: [i64]) {
    values[0] = values[0] + 1;
}

fn main() {
    let mut player = Player { health: add(40, 2), alive: true };
    player.health = add(player.health, 1);
    print(player.health);

    let mut scores = alloc_array(3);
    scores[0] = 6;
    add_one(scores);
    print(scores[0]);
    print(array_len(scores));
    free(scores);
}
