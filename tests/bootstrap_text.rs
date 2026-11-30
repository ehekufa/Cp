use std::{fs, path::PathBuf, process::{Command, Output}};

struct Scratch(PathBuf);

impl Scratch {
    fn new(case: &str) -> Self {
        let path = std::env::temp_dir().join(format!("ran-byte-{case}-{}", std::process::id()));
        fs::create_dir(&path).unwrap();
        Self(path)
    }

    fn run(&self, source: &str) -> Output {
        fs::write(self.0.join("main.rn"), source).unwrap();
        Command::new(env!("CARGO_BIN_EXE_rn"))
            .current_dir(&self.0)
            .args(["run", "main.rn", "--check-leaks"])
            .output().expect("run rn")
    }
}

impl Drop for Scratch {
    fn drop(&mut self) { let _ = fs::remove_dir_all(&self.0); }
}

#[test]
fn byte_buffer_round_trips_raw_bytes_and_appends_utf8() {
    let scratch = Scratch::new("roundtrip");
    fs::write(scratch.0.join("вход.bin"), [0x00, 0xff]).unwrap();
    let output = scratch.run(r#"
import "fs";
import "text";
fn main() {
    let buffer = alloc_array(8);
    defer free(buffer);
    let size = read_bytes_into("вход.bin", buffer);
    let end = text_copy_bytes(buffer, size, "é🍀");
    print(text_byte_len("é🍀"));
    print(end);
    print(buffer[2]);
    print(write_bytes("выход.bin", buffer, end));
}
"#);
    assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stderr));
    assert_eq!(String::from_utf8_lossy(&output.stdout).lines().collect::<Vec<_>>(), ["6", "8", "195", "true"]);
    assert_eq!(fs::read(scratch.0.join("выход.bin")).unwrap(), [0, 255, 195, 169, 240, 159, 141, 128]);
}

#[test]
fn byte_buffer_reports_import_bounds_and_file_errors() {
    let scratch = Scratch::new("errors");
    fs::write(scratch.0.join("input.bin"), [1, 2]).unwrap();
    fs::write(scratch.0.join("out.bin"), b"unchanged").unwrap();
    for (source, expected) in [
        ("fn main() { print(text_byte_len(\"x\")); }", "требует import"),
        ("import \"text\";\nfn main() { print(text_copy_bytes([0], 1, \"x\")); }", "недостаточно места"),
        ("import \"text\";\nfn main() { print(text_copy_bytes([0], -1, \"\")); }", "недостаточно места"),
        ("import \"fs\";\nfn main() { print(read_bytes_into(\"input.bin\", [0])); }", "недостаточно места"),
        ("import \"fs\";\nfn main() { print(read_bytes_into(\"missing.bin\", [0])); }", "missing.bin"),
        ("import \"fs\";\nfn main() { print(write_bytes(\"out.bin\", [256], 1)); }", "0..255"),
        ("import \"fs\";\nfn main() { print(write_bytes(\"out.bin\", [0], 2)); }", "длина вне"),
        ("import \"text\";\nfn main() { let b = alloc_array(1); free(b); print(text_copy_bytes(b, 0, \"x\")); }", "освобождённому массиву"),
    ] {
        let output = scratch.run(source);
        let stderr = String::from_utf8_lossy(&output.stderr);
        assert!(!output.status.success() && stderr.contains(expected), "{source}: {stderr}");
    }
    assert_eq!(fs::read(scratch.0.join("out.bin")).unwrap(), b"unchanged");
}
