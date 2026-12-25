#![feature(no_core, lang_items)]
#![no_core]

#[lang = "sized"]
pub trait Sized {}

enum E {
    A(i32),
    B(i32),
    C(i32, i32),
    D,
}

fn f(e: E) -> i32 {
    match e {
        E::A(x) | E::B(x) => x,
        E::C(a, b) | E::C(b, a) => a - b,
        E::D => 100,
    }
}

fn three(e: E) -> i32 {
    match e {
        E::A(x) | E::B(x) | E::C(_, x) => x,
        E::D => 7,
    }
}

fn nested(t: (E, i32)) -> i32 {
    match t {
        (E::A(x) | E::B(x), y) | (E::C(y, x), _) => x * 10 + y,
        (E::D, _) => 0,
    }
}

fn reff(e: &E) -> i32 {
    match e {
        &E::A(x) | &E::B(x) => x,
        _ => 0,
    }
}

fn main() -> i32 {
    if f(E::A(5)) != 5 { return 1; }
    if f(E::B(6)) != 6 { return 2; }
    if f(E::C(9, 4)) != 5 { return 3; }
    if f(E::D) != 100 { return 4; }
    if three(E::A(1)) != 1 { return 5; }
    if three(E::B(2)) != 2 { return 6; }
    if three(E::C(8, 3)) != 3 { return 7; }
    if nested((E::A(4), 2)) != 42 { return 8; }
    if nested((E::B(5), 3)) != 53 { return 9; }
    if nested((E::C(1, 6), 9)) != 61 { return 10; }
    if reff(&E::B(11)) != 11 { return 11; }
    0
}
