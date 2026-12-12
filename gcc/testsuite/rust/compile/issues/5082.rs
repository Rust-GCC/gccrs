#![feature(no_core, lang_items)]
#![no_core]

#[lang = "sized"]
pub trait Sized {}

enum Option<T> { // { dg-warning "enum is never used" }
    None,
    Some(T),
}
fn check_tuple(x: Option<(u32, u32)>) {
    // { dg-warning "function is never used: .check_tuple." "" { target *-*-* } .-1 }
    match x {
        Option::Some((a, b)) => {
            let _: u32 = a;
            let _: u32 = b;
        }
        Option::None => {}
    }
}
fn main() {}
