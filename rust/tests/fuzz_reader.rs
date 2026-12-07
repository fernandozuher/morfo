//! A seeded byte-mutation loop over the readers, through a real process: the answer each run
//! must give comes from a small reference tokenizer written here, not from the reader.
//!
//!     cargo test --test fuzz_reader -- --ignored --nocapture
//!
//! It costs thousands of process launches, so it is not part of the ordinary run.

mod support;

use support::{Run, run};

const SEED: u64 = 0x6d6f_7266_6f21;
const ROUNDS: u64 = 400;

const CORPUS: [&[u8]; 6] = [
    b"3\n1 2 3\n",
    b"-5 +7 00 2147483647 -2147483648",
    b"a b\tc\r\nd  e\n\n f\n",
    b"1 2\r\n3 4\r\n",
    b"\xc3\xa9 \xe2\x82\xac\n",
    b"\n\n\t 42\n",
];

const INTERESTING: [u8; 20] = [
    0x00, 0xff, 0x80, 0xc0, 0xc2, 0xe2, 0xed, 0xf4, b' ', b'\t', b'\n', b'\r', b'-', b'+', b'0',
    b'9', b'e', b'.', 0x0b, 0x0c,
];

struct Rng(u64);

impl Rng {
    fn next(&mut self) -> u64 {
        self.0 ^= self.0 << 13;
        self.0 ^= self.0 >> 7;
        self.0 ^= self.0 << 17;
        self.0
    }

    fn below(&mut self, n: usize) -> usize {
        (self.next() % n as u64) as usize
    }
}

fn mutated(rng: &mut Rng) -> Vec<u8> {
    let mut data = CORPUS[rng.below(CORPUS.len())].to_vec();
    for _ in 0..=rng.below(5) {
        let place = rng.below(data.len() + 1);
        match rng.below(5) {
            0 if place < data.len() => data[place] = INTERESTING[rng.below(INTERESTING.len())],
            1 => data.insert(place, INTERESTING[rng.below(INTERESTING.len())]),
            2 if place < data.len() => {
                data.remove(place);
            }
            3 => {
                let chunk = data[place..].to_vec();
                data.extend(chunk);
            }
            _ => data.truncate(place),
        }
    }
    data
}

const TOKEN_ENDS: &[u8] = b"\t\r\n ";

/// Each token the readers should hand out, and whether its bytes were UTF-8.
fn reference_tokens(data: &[u8]) -> Vec<Result<String, ()>> {
    data.split(|b| TOKEN_ENDS.contains(b))
        .filter(|t| !t.is_empty())
        .map(|t| String::from_utf8(t.to_vec()).map_err(|_| ()))
        .collect()
}

#[derive(Debug)]
struct Lines {
    lines: Vec<Vec<String>>,
    /// Whether a line with bytes that are not UTF-8 stopped the reading.
    stopped_by_invalid: bool,
}

fn reference_lines(data: &[u8]) -> Lines {
    let mut lines = Vec::new();
    for raw in data.split(|b| *b == b'\n') {
        let Ok(text) = std::str::from_utf8(raw) else {
            return Lines {
                lines,
                stopped_by_invalid: true,
            };
        };
        let tokens: Vec<String> = text.split_whitespace().map(str::to_string).collect();
        if !tokens.is_empty() {
            lines.push(tokens);
        }
    }
    Lines {
        lines,
        stopped_by_invalid: false,
    }
}

fn describe(round: u64, data: &[u8], got: &Run) -> String {
    format!(
        "seed {SEED:#x} round {round} input {data:?}: exit {:?}, out {:?}, err {}",
        got.code,
        String::from_utf8_lossy(&got.stdout),
        got.stderr
    )
}

fn ended_clean(got: &Run) -> bool {
    matches!(got.code, Some(0 | 101))
}

#[test]
#[ignore = "thousands of process launches; run by hand"]
fn tokens_match_the_reference() {
    let mut rng = Rng(SEED);
    for round in 0..ROUNDS {
        let data = mutated(&mut rng);
        let got = run("fuzz_tokens", &data);
        let info = describe(round, &data, &got);
        assert_eq!(got.code, Some(101), "{info}");
        let mut expected = String::new();
        let mut invalid = false;
        for token in reference_tokens(&data) {
            match token {
                Ok(text) => expected.push_str(&format!("{text:?}\n")),
                Err(()) => {
                    invalid = true;
                    break;
                }
            }
        }
        assert_eq!(String::from_utf8_lossy(&got.stdout), expected, "{info}");
        assert_eq!(!got.stderr.contains("end of input"), invalid, "{info}");
    }
}

#[test]
#[ignore = "thousands of process launches; run by hand"]
fn integers_match_the_reference() {
    let mut rng = Rng(SEED.rotate_left(13));
    for round in 0..ROUNDS {
        let data = mutated(&mut rng);
        let got = run("fuzz_ints", &data);
        let info = describe(round, &data, &got);
        assert_eq!(got.code, Some(101), "{info}");
        let mut expected = String::new();
        for token in reference_tokens(&data) {
            match token.map(|t| t.parse::<i32>()) {
                Ok(Ok(v)) => expected.push_str(&format!("{v}\n")),
                _ => break,
            }
        }
        assert_eq!(String::from_utf8_lossy(&got.stdout), expected, "{info}");
    }
}

#[test]
#[ignore = "thousands of process launches; run by hand"]
fn lines_match_the_reference() {
    let mut rng = Rng(SEED.rotate_left(27));
    for round in 0..ROUNDS {
        let data = mutated(&mut rng);
        let got = run("fuzz_lines", &data);
        let info = describe(round, &data, &got);
        assert_eq!(got.code, Some(101), "{info}");
        let reference = reference_lines(&data);
        let mut expected = String::new();
        for tokens in &reference.lines {
            expected.push_str(&format!("{tokens:?}\n"));
        }
        assert_eq!(String::from_utf8_lossy(&got.stdout), expected, "{info}");
        let wanted = if reference.stopped_by_invalid {
            "failed to read from stdin"
        } else {
            "end of input"
        };
        assert!(got.stderr.contains(wanted), "{info}");
    }
}

#[test]
#[ignore = "thousands of process launches; run by hand"]
fn any_mixed_program_ends_cleanly() {
    let mut rng = Rng(SEED.rotate_left(41));
    for round in 0..ROUNDS {
        let data = mutated(&mut rng);
        let got = run(&format!("fuzz:{}", rng.next()), &data);
        assert!(ended_clean(&got), "{}", describe(round, &data, &got));
    }
}
