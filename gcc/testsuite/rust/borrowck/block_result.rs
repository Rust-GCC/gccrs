// { dg-additional-options "-frust-borrowcheck" }
#![feature(no_core)]
#![no_core]

pub fn g() {}

pub fn tail_call() {
    { g() };
    g();
}

pub fn no_tail() {
    { g(); }
    g();
}

pub fn empty() {
    {}
    g();
}

pub fn value() -> i32 {
    let x = { let y = 2; y };
    x
}

pub fn labeled() -> i32 {
    let x = 'a: { if true { break 'a 1; } 2 };
    x
}
