//! What the tests of this crate share that the generated `common` module does not hold: a
//! real process over examples/io_probe.rs, and values that count what is done to them.
#![allow(dead_code)]

pub mod counting;

use std::io::Write;
use std::path::PathBuf;
use std::process::{Command, Stdio};
use std::sync::OnceLock;

/// What a run of the probe gave back.
pub struct Run {
    pub stdout: Vec<u8>,
    pub stderr: String,
    pub code: Option<i32>,
}

impl Run {
    pub fn out(&self) -> String {
        String::from_utf8(self.stdout.clone()).expect("the probe printed UTF-8")
    }

    pub fn lines(&self) -> Vec<String> {
        self.out().lines().map(str::to_string).collect()
    }

    /// The process ended normally and printed exactly `expected`.
    #[track_caller]
    pub fn assert_ok(&self, expected: &str) {
        assert_eq!(self.code, Some(0), "stderr: {}", self.stderr);
        assert_eq!(self.out(), expected);
    }

    /// A panic: exit status 101 (not a signal, not 0), with `needle` in the message.
    #[track_caller]
    pub fn assert_panic(&self, needle: &str) {
        assert_eq!(self.code, Some(101), "stderr: {}", self.stderr);
        assert!(
            self.stderr.contains(needle),
            "wanted {needle:?} in the panic message, got: {}",
            self.stderr
        );
    }
}

fn probe() -> PathBuf {
    // `cargo test --test x` builds no example, and `cargo test` a current one. Cargo is also
    // the one that knows where the example lands: the test binary's own directory moved in
    // Cargo's build-directory layout, so the path is read from the build's JSON messages.
    static PROBE: OnceLock<PathBuf> = OnceLock::new();
    PROBE
        .get_or_init(|| {
            let cargo = std::env::var_os("CARGO").unwrap_or_else(|| "cargo".into());
            let output = Command::new(cargo)
                .args(["build", "--quiet", "--example", "io_probe"])
                .arg("--message-format=json")
                .current_dir(env!("CARGO_MANIFEST_DIR"))
                .stderr(Stdio::inherit())
                .output()
                .expect("cargo builds the probe");
            assert!(output.status.success(), "the probe failed to build");
            let messages = String::from_utf8(output.stdout).expect("cargo printed UTF-8");
            executable(&messages).expect("cargo named the probe's executable")
        })
        .clone()
}

/// The `executable` of the `io_probe` artifact among cargo's JSON messages, one per line.
fn executable(messages: &str) -> Option<PathBuf> {
    const KEY: &str = "\"executable\":\"";
    let line = messages
        .lines()
        .find(|line| line.contains("\"name\":\"io_probe\"") && line.contains(KEY))?;
    let rest = &line[line.find(KEY)? + KEY.len()..];
    let mut path = String::new();
    let mut chars = rest.chars();
    while let Some(c) = chars.next() {
        match c {
            '"' => return Some(PathBuf::from(path)),
            // The two escapes a path can hold: a backslash and a quote.
            '\\' => path.push(chars.next()?),
            _ => path.push(c),
        }
    }
    None
}

/// Runs a scenario with `stdin` on a pipe, closed after it.
pub fn run(scenario: &str, stdin: &[u8]) -> Run {
    let mut child = Command::new(probe())
        .arg(scenario)
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .expect("the probe starts");
    let mut pipe = child.stdin.take().expect("a stdin pipe");
    let input = stdin.to_vec();
    // A thread, since a large input fills the pipe while the child's output fills another. A
    // child that stops reading early breaks this pipe, which is its own business.
    let writer = std::thread::spawn(move || {
        let _ = pipe.write_all(&input);
    });
    let output = child.wait_with_output().expect("the probe finishes");
    writer.join().expect("the writer ends");
    Run {
        stdout: output.stdout,
        stderr: String::from_utf8_lossy(&output.stderr).into_owned(),
        code: output.status.code(),
    }
}

/// Runs a scenario whose stdout is closed before it is given its first token, so that it
/// writes into a broken pipe.
pub fn run_into_broken_pipe(scenario: &str) -> Run {
    let mut child = Command::new(probe())
        .arg(scenario)
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .expect("the probe starts");
    drop(child.stdout.take());
    let mut pipe = child.stdin.take().expect("a stdin pipe");
    pipe.write_all(b"go\n").expect("the probe reads");
    drop(pipe);
    let output = child.wait_with_output().expect("the probe finishes");
    Run {
        stdout: output.stdout,
        stderr: String::from_utf8_lossy(&output.stderr).into_owned(),
        code: output.status.code(),
    }
}
