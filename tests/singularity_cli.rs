use std::{fs, path::PathBuf, process::{Command, Output}};

struct Project(PathBuf);

impl Project {
    fn new(case: &str) -> Self {
        let path = std::env::temp_dir().join(format!("singularity-{case}-{}", std::process::id()));
        fs::create_dir(&path).unwrap();
        Self(path)
    }

    fn write(&self, name: &str, content: &str) { fs::write(self.0.join(name), content).unwrap(); }

    fn rn(&self, arguments: &[&str]) -> Output {
        Command::new(env!("CARGO_BIN_EXE_rn")).current_dir(&self.0).args(arguments).output().unwrap()
    }
}

impl Drop for Project {
    fn drop(&mut self) { let _ = fs::remove_dir_all(&self.0); }
}

#[test]
fn maps_lexical_errors_in_nested_imports_to_original_file_and_column() {
    let project = Project::new("import");
    project.write("main.rn", "import \"outer.rh\";\nfn main() {}\n");
    project.write("outer.rh", "import \"bad.rh\";\n");
    project.write("bad.rh", "// this comment stays on line 1\nlet x = @;\n");
    let output = project.rn(&["check", "main.rn"]);
    let diagnostic = String::from_utf8_lossy(&output.stderr);
    assert_eq!(output.status.code(), Some(1), "{diagnostic}");
    assert!(diagnostic.contains("bad.rh:2:9:"), "{diagnostic}");
    assert!(diagnostic.contains("2 | let x = @;\n    |         ^"), "{diagnostic}");
}

#[test]
fn keeps_entry_line_numbers_after_imports_and_for_backend_commands() {
    let project = Project::new("entry");
    project.write("api.rh", "fn f() -> i64 { return 1; }\n");
    project.write("main.rn", "import \"api.rh\";\n\nfn main() {\n    print(missing);\n}\n");
    for mode in ["check", "emit-asm", "build"] {
        let output = project.rn(&[mode, "main.rn"]);
        let diagnostic = String::from_utf8_lossy(&output.stderr);
        assert_eq!(output.status.code(), Some(1), "{diagnostic}");
        assert!(diagnostic.contains("main.rn:4:") && diagnostic.contains("print(missing)"), "{diagnostic}");
    }
}

#[test]
fn malformed_end_of_file_and_excessive_nesting_are_diagnostics_not_panics() {
    let project = Project::new("malformed");
    for source in ["fn main() { print(\n".to_owned(), "fn main(a:\n".to_owned(),
                    format!("fn main() {{ {} {} }}", "{".repeat(300), "}".repeat(300)),
                    format!("fn main() {{ print({}1{}); }}", "(".repeat(300), ")".repeat(300))] {
        project.write("main.rn", &source);
        let output = project.rn(&["check", "main.rn"]);
        let diagnostic = String::from_utf8_lossy(&output.stderr);
        assert_eq!(output.status.code(), Some(1), "{diagnostic}");
        assert!(diagnostic.contains("main.rn:") && !diagnostic.contains("panicked"), "{diagnostic}");
    }
}

#[test]
fn removed_vm_modes_have_actionable_errors() {
    let project = Project::new("retired-options");
    for (flag, alternative) in [("--android", "singularity-android-apk.sh"), ("--ran-parser", "singularity check"), ("--ran-lexer", "singularity check")] {
        let output = project.rn(&["build", "main.rn", flag]);
        assert_eq!(output.status.code(), Some(2));
        assert!(String::from_utf8_lossy(&output.stderr).contains(alternative));
    }
    let output = project.rn(&["new", "demo", "--template", "game"]);
    assert!(!output.status.success());
    assert!(!project.0.join("demo").exists());
}

#[test]
fn run_builds_a_native_child_preserves_arguments_and_returns_its_status() {
    let project = Project::new("native-run");
    project.write("main.rn", r#"import "process";
import "fs";
fn main() {
    let buffer = alloc_array(64);
    defer free(buffer);
    let length = argument_into(0, buffer);
    print(length);
    print(argument_into(1, buffer));
    print(write_bytes("cwd-marker", buffer, length));
}
"#);
    let output = project.rn(&["run", "main.rn", "--check-leaks", "--", "a b", ""]);
    assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stderr));
    assert_eq!(String::from_utf8_lossy(&output.stdout).lines().collect::<Vec<_>>(), ["3", "0", "true"]);
    assert_eq!(fs::read(project.0.join("cwd-marker")).unwrap(), b"a b");
    project.write("main.rn", "fn main() { let leaked = alloc_array(1); }");
    let output = project.rn(&["run", "main.rn", "--check-leaks"]);
    assert_eq!(output.status.code(), Some(1));
    assert!(String::from_utf8_lossy(&output.stderr).contains("Ran leak detector: 1"));
    assert!(!project.0.join("main").exists() && !project.0.join("main.exe").exists());
}

#[test]
fn removed_gui_and_json_modes_do_not_fall_back_to_a_vm() {
    let project = Project::new("no-vm-fallback");
    project.write("main.rn", r#"fn main() { game("old", "test/old.rn"); }"#);
    let output = project.rn(&["run", "main.rn"]);
    assert!(!output.status.success() && output.stdout.is_empty());
    assert!(String::from_utf8_lossy(&output.stderr).contains("legacy VM host removed"));
    project.write("main.rn", "import \"json\";\nfn main() {}\n");
    let output = project.rn(&["check", "main.rn"]);
    assert!(!output.status.success());
    assert!(String::from_utf8_lossy(&output.stderr).contains("модуль json удалён"));
}

#[test]
fn run_fails_closed_when_the_native_compiler_is_unavailable() {
    let project = Project::new("no-native-compiler");
    project.write("main.rn", "fn main() { print(42); }\n");
    let output = Command::new(env!("CARGO_BIN_EXE_rn"))
        .current_dir(&project.0)
        .env("CC", project.0.join("unavailable-c-compiler"))
        .args(["run", "main.rn"]).output().unwrap();
    assert_eq!(output.status.code(), Some(1));
    assert!(output.stdout.is_empty());
    assert!(String::from_utf8_lossy(&output.stderr).contains("не удалось запустить C-компилятор"));
}
