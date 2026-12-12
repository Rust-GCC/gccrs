#![feature(no_core)]
#![no_core]

enum E { // { dg-warning "enum is never used" }
    A = {
        enum E { B }
        0
    }
}

fn main() {}