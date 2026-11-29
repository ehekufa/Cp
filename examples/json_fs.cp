import "json";
import "fs";

fn main() {
    let response = "{\"player\":{\"name\":\"Ada\",\"score\":42},\"online\":true}";
    let player = json_get_raw(response, "player");
    let name = json_get_string(player, "name");
    let score = json_get_i64(player, "score");
    let online = json_get_bool(response, "online");

    let save = "{\"name\":" + json_quote(name) + ",\"score\":" + json_number(score) + ",\"online\":" + json_boolean(online) + "}";
    let path = "player-save.json";
    let saved = write_file(path, save);
    let loaded = read_file(path);

    print(json_get_string(loaded, "name"));
    print(json_get_i64(loaded, "score"));
    print(json_get_bool(loaded, "online"));
    print(file_exists(path));
}
