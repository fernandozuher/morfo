//! Runs the shared case files of tests/shared/cases against a function; the
//! format is in tests/shared/model.py.
#![allow(dead_code)]

use std::collections::HashMap;
use std::panic::{self, AssertUnwindSafe};
use std::path::{Path, PathBuf};

pub struct Row {
    fields: Vec<String>,
}

fn inside(field: &str) -> &str {
    &field[1..field.len() - 1]
}

fn split(field: &str) -> Vec<&str> {
    let inner = inside(field);
    if inner.is_empty() {
        Vec::new()
    } else {
        inner.split(',').collect()
    }
}

fn number(text: &str) -> f64 {
    match text {
        "nan" => f64::NAN,
        "inf" => f64::INFINITY,
        "-inf" => f64::NEG_INFINITY,
        _ => text.parse().unwrap(),
    }
}

fn unescape(s: &str) -> String {
    let bytes = s.as_bytes();
    let mut out = Vec::with_capacity(bytes.len());
    let mut i = 0;
    while i < bytes.len() {
        if bytes[i] == b'%' {
            let hex = std::str::from_utf8(&bytes[i + 1..i + 3]).unwrap();
            out.push(u8::from_str_radix(hex, 16).unwrap());
            i += 3;
        } else {
            out.push(bytes[i]);
            i += 1;
        }
    }
    String::from_utf8(out).unwrap()
}

impl Row {
    fn field(&self, i: usize) -> &str {
        &self.fields[3 + i]
    }
    pub fn integer(&self, i: usize) -> i64 {
        self.field(i).parse().unwrap()
    }
    pub fn float(&self, i: usize) -> f64 {
        number(self.field(i))
    }
    pub fn ints(&self, i: usize) -> Vec<i64> {
        split(self.field(i))
            .iter()
            .map(|s| s.parse().unwrap())
            .collect()
    }
    pub fn floats(&self, i: usize) -> Vec<f64> {
        split(self.field(i)).iter().map(|s| number(s)).collect()
    }
    pub fn str(&self, i: usize) -> String {
        unescape(inside(self.field(i)))
    }
    pub fn strs(&self, i: usize) -> Vec<String> {
        split(self.field(i))
            .iter()
            .map(|s| unescape(inside(s)))
            .collect()
    }
    pub fn nints(&self, i: usize) -> Vec<Option<i64>> {
        split(self.field(i))
            .iter()
            .map(|s| {
                if *s == "null" {
                    None
                } else {
                    Some(s.parse().unwrap())
                }
            })
            .collect()
    }
}

pub fn key3(x: i64) -> i64 {
    x.abs() % 3
}

pub fn map_of(keys: &[i64], values: &[i64]) -> HashMap<i64, i64> {
    keys.iter().copied().zip(values.iter().copied()).collect()
}

pub trait Render {
    fn text(&self) -> String;
}

macro_rules! render_int {
    ($($t:ty),*) => {$(impl Render for $t {
        fn text(&self) -> String {
            self.to_string()
        }
    })*};
}
render_int!(i32, i64, u32, u64, usize);

impl Render for bool {
    fn text(&self) -> String {
        self.to_string()
    }
}

impl Render for String {
    fn text(&self) -> String {
        let mut out = String::from("\"");
        for ch in self.chars() {
            if "%\",[]{}:".contains(ch) || (ch as u32) < 0x20 || ch == '\u{7f}' {
                out.push_str(&format!("%{:02X}", ch as u32));
            } else {
                out.push(ch);
            }
        }
        out.push('"');
        out
    }
}

impl<T: Render> Render for Vec<T> {
    fn text(&self) -> String {
        let parts: Vec<String> = self.iter().map(Render::text).collect();
        format!("[{}]", parts.join(","))
    }
}

impl<A: Render, B: Render> Render for (A, B) {
    fn text(&self) -> String {
        format!("[{},{}]", self.0.text(), self.1.text())
    }
}

impl<T: Render> Render for Option<T> {
    fn text(&self) -> String {
        self.as_ref()
            .map_or_else(|| "null".to_string(), Render::text)
    }
}

impl<K: Render + Ord + Clone + std::hash::Hash, V: Render> Render for HashMap<K, V> {
    fn text(&self) -> String {
        let mut keys: Vec<K> = self.keys().cloned().collect();
        keys.sort();
        let parts: Vec<String> = keys
            .iter()
            .map(|k| format!("{}:{}", k.text(), self[k].text()))
            .collect();
        format!("{{{}}}", parts.join(","))
    }
}

pub fn render<T: Render + ?Sized>(value: &T) -> String {
    value.text()
}

fn cases_dir() -> PathBuf {
    let mut dir = Path::new(env!("CARGO_MANIFEST_DIR"));
    loop {
        let candidate = dir.join("tests/shared/cases");
        if candidate.is_dir() {
            return candidate;
        }
        dir = dir.parent().expect("tests/shared/cases not found");
    }
}

fn numbers_equal(a: &str, b: &str) -> bool {
    let (x, y) = (number(a), number(b));
    if x.is_nan() || y.is_nan() {
        return x.is_nan() && y.is_nan();
    }
    x == y && x.is_sign_negative() == y.is_sign_negative()
}

fn tokens(s: &str) -> Vec<&str> {
    s.trim_start_matches('~')
        .split(['[', ']', ','])
        .filter(|t| !t.is_empty())
        .collect()
}

fn matches(actual: &str, expected: &str) -> bool {
    if !actual.contains('~') && !expected.contains('~') {
        return actual == expected;
    }
    let (a, b) = (tokens(actual), tokens(expected));
    a.len() == b.len() && a.iter().zip(&b).all(|(x, y)| numbers_equal(x, y))
}

pub fn run(name: &str, f: fn(&Row) -> String) {
    let content = std::fs::read_to_string(cases_dir().join(format!("{name}.txt"))).unwrap();
    let mut failures = Vec::new();
    let quiet = panic::take_hook();
    panic::set_hook(Box::new(|_| {}));
    for line in content.lines() {
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        let fields: Vec<String> = line.split('\t').map(str::to_string).collect();
        if fields[1] != "*" && !fields[1].split(',').any(|p| p == "rs") {
            continue;
        }
        let expected = fields[fields.len() - 1].clone();
        let row = Row { fields };
        let actual =
            panic::catch_unwind(AssertUnwindSafe(|| f(&row))).unwrap_or_else(|_| "!".to_string());
        if !matches(&actual, &expected) {
            failures.push(format!(
                "case {} concern \"{}\": expected {expected}, got {actual}",
                row.fields[0], row.fields[2]
            ));
        }
    }
    panic::set_hook(quiet);
    assert!(
        failures.is_empty(),
        "{}",
        failures.into_iter().take(20).collect::<Vec<_>>().join("\n")
    );
}
