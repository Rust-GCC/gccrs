#![feature(no_core)]
#![no_core]

fn main() {
    let a: i32 = 123;
    let u = a as bool; // { dg-error "cannot cast as .bool." }
}
