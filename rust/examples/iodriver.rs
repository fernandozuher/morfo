//! Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers.

fn quoted(s: &str) -> String {
    let mut out = String::from("\"");
    for ch in s.chars() {
        if "%\",[]{}:".contains(ch) || (ch as u32) < 0x20 || ch == '\u{7f}' {
            out.push_str(&format!("%{:02X}", ch as u32));
        } else {
            out.push(ch);
        }
    }
    out.push('"');
    out
}

fn join<T: std::fmt::Display>(values: &[T]) -> String {
    let parts: Vec<String> = values.iter().map(ToString::to_string).collect();
    format!("[{}]", parts.join(","))
}

fn run(op: &str) {
    match op {
        "int" => println!("{}", morfo::read::<i32>()),
        "long" => println!("{}", morfo::read::<i64>()),
        "float" => println!("~{}", morfo::read::<f64>()),
        "str" => println!("{}", quoted(&morfo::read::<String>())),
        "ln_ints" => println!("{}", join(&morfo::read_ln::<Vec<i32>, i32>())),
        "ln_strs" => {
            let values: Vec<String> = morfo::read_ln::<Vec<String>, String>()
                .iter()
                .map(|s| quoted(s))
                .collect();
            println!("[{}]", values.join(","));
        }
        "skip" => morfo::skip_input(),
        "skip_ln" => morfo::skip_input_ln(),
        _ => {
            if let Some(n) = op.strip_prefix("ints:") {
                println!(
                    "{}",
                    join(&morfo::read_n::<Vec<i32>, i32>(n.parse().unwrap()))
                );
            } else if let Some(n) = op.strip_prefix("skip_n:") {
                morfo::skip_input_n(n.parse().unwrap());
            }
        }
    }
}

fn main() {
    std::panic::set_hook(Box::new(|_| {}));
    let ops: Vec<String> = std::env::args().skip(1).collect();
    if std::panic::catch_unwind(|| ops.iter().for_each(|op| run(op))).is_err() {
        println!("!");
    }
}
