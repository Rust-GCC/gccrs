#![feature(no_core)]
#![no_core]
enum E { // { dg-warning "enum is never used" }
    A(i32),
}
fn _f((E::A(x), y): (E, i32)) {}
fn main() {
    let (E::A(x), y): (E, i32);
}
