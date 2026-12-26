#![feature(no_core)]
#![no_core]

fn main() {
    let a: i32 = 123;
    let b = a as char; // { dg-error "only .u8. can be cast as .char., not .i32." }
}
