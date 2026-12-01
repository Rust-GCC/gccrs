#![feature(no_core)]
#![no_core]

// &s is &&str, so a bare string literal pattern (&str) must not match it.

fn f(s: &str) -> i32 {
    match &s {
        "foo" => 0, // { dg-error "mismatched types" }
        _ => 1,
    }
}
