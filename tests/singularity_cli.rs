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
    for options in [vec!["check", "main.rn"], vec!["check", "main.rn", "--ran-parser"]] {
        let output = project.rn(&options);
        let diagnostic = String::from_utf8_lossy(&output.stderr);
        assert_eq!(output.status.code(), Some(1), "{diagnostic}");
        assert!(diagnostic.contains("bad.rh:2:9:"), "{diagnostic}");
        assert!(diagnostic.contains("2 | let x = @;\n    |         ^"), "{diagnostic}");
    }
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
        for args in [&["check", "main.rn"][..], &["check", "main.rn", "--ran-parser"]] {
            let output = project.rn(args);
            let diagnostic = String::from_utf8_lossy(&output.stderr);
            assert_eq!(output.status.code(), Some(1), "{diagnostic}");
            assert!(diagnostic.contains("main.rn:") && !diagnostic.contains("panicked"), "{diagnostic}");
        }
    }
}

#[test]
fn rejects_desktop_backend_override_for_android() {
    let project = Project::new("android-option");
    project.write("main.rn", "fn main() {}\n");
    let output = project.rn(&["build", "main.rn", "--android", "--backend", "native"]);
    assert_eq!(output.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&output.stderr).contains("только для настольного build"));
}

#[cfg(unix)]
#[test]
fn android_driver_accepts_gradle_from_ci_without_a_wrapper() {
    use std::os::unix::fs::PermissionsExt;
    let project = Project::new("android-gradle");
    project.write("main.rn", "fn main() {}\n");
    project.write("fake-gradle", "#!/bin/sh\nprintf '%s\\n' \"$@\"\nexit 23\n");
    let gradle = project.0.join("fake-gradle");
    fs::set_permissions(&gradle, fs::Permissions::from_mode(0o700)).unwrap();
    let output = Command::new(env!("CARGO_BIN_EXE_rn"))
        .current_dir(&project.0)
        .env("GRADLE", &gradle)
        .env("ANDROID_SDK_ROOT", &project.0)
        .args(["build", "main.rn", "--android", "-o", "should-not-exist.apk"])
        .output().unwrap();
    assert_eq!(output.status.code(), Some(1));
    let stdout = String::from_utf8_lossy(&output.stdout);
    assert!(stdout.contains(":app:assembleDebug\n") && stdout.contains("-PranEntry="), "{stdout}");
    assert!(String::from_utf8_lossy(&output.stderr).contains("кодом 23"));
    assert!(!project.0.join("should-not-exist.apk").exists());
}
