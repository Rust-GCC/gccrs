#![feature(no_core)]
#![no_core]

// { dg-options "-w" }

// Borrowing a &str must produce &&str, with deref coercion back to &str
// where a &str is expected.

fn take(s: &str) {}

fn test(s: &str) {
    let a: &str = "TEST 1";
    let b: &str = &"TEST 2";
    let c: &&str = &s;
    let d: &&str = &"TEST 3";
    let e: &str = &*s;
    let f: &str = c;

    take(&s);
    take(c);

    match c {
        &"foo" => {},
        &&_ => {},
    }
}
