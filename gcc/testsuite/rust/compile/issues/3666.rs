#![feature(no_core)]
#![no_core]

enum E { // { dg-warning "enum is never used" }
    A = {
        enum F {
    Foo { a: usize, b: usize },
    Bar(usize, usize),
}
        0
    }
}

fn main() {}