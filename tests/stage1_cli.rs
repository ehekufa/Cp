use std::process::Command;

#[test]
fn experimental_frontends_run_a_program_with_the_builtin_c_ffi() {
    for flag in ["--ran-lexer", "--ran-parser"] {
        let output = Command::new(env!("CARGO_BIN_EXE_rn"))
            .current_dir(env!("CARGO_MANIFEST_DIR"))
            .args(["run", "examples/ffi_strlen.rn", flag])
            .output()
            .expect("run rn");
        assert!(output.status.success(), "{flag}: {}", String::from_utf8_lossy(&output.stderr));
        assert_eq!(String::from_utf8_lossy(&output.stdout).trim_end(), "7", "{flag}");
    }
}

#[test]
fn experimental_parser_preserves_function_and_block_execution() {
    let run = |flag: Option<&str>| {
        let output = Command::new(env!("CARGO_BIN_EXE_rn"))
            .current_dir(env!("CARGO_MANIFEST_DIR"))
            .args(["run", "--check-leaks", "examples/backend_language_features.rn"])
            .args(flag)
            .output()
            .expect("run rn");
        assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stderr));
        output.stdout
    };
    let bootstrap = run(None);
    assert!(!bootstrap.is_empty());
    assert_eq!(run(Some("--ran-parser")), bootstrap);
}

#[test]
fn experimental_statement_parser_runs_loops_calls_types_and_returns() {
    let source = r#"
struct Counter { limit: i64, }
enum ResultCount { Answer(i64,), Empty, }
let offset = 1;
fn count() -> i64 {
    let mut mut = alloc_array(1);
    defer { free(mut); }
    mut[0] = 0;
    let config = Counter { limit: 4 };
    for (let mut i = 0; i < config.limit; i = i + offset) { mut[0] = mut[0] + offset; }
    let result = ResultCount::Answer(mut[0]);
    return match result { ResultCount::Answer(n) => n, ResultCount::Empty => 0 };
}
fn announce(a: i64, b: i64) { print(a + b); }
fn main() { announce(count(), 1); return; }
"#;
    let dir = std::env::temp_dir().join(format!("ran-stage1-statement-{}", std::process::id()));
    std::fs::create_dir_all(&dir).unwrap();
    let path = dir.join("main.rn");
    std::fs::write(&path, source).unwrap();
    let output = Command::new(env!("CARGO_BIN_EXE_rn"))
        .args(["run", "--ran-parser", "--check-leaks"])
        .arg(&path)
        .output();
    std::fs::remove_dir_all(&dir).unwrap();
    let output = output.expect("run rn");
    assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stderr));
    assert_eq!(String::from_utf8_lossy(&output.stdout).trim_end(), "5");
}

#[test]
fn experimental_parser_runs_nested_matches_with_struct_literals() {
    for flag in [None, Some("--ran-parser")] {
        let output = Command::new(env!("CARGO_BIN_EXE_rn"))
            .current_dir(env!("CARGO_MANIFEST_DIR"))
            .args(["run", "examples/bootstrap_match.rn"])
            .args(flag)
            .output()
            .expect("run rn");
        let stdout = String::from_utf8(output.stdout).unwrap();
        assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stderr));
        assert_eq!(stdout.lines().collect::<Vec<_>>(), ["12", "on", "true"]);
    }
}
