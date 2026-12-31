#![feature(no_core)]
#![no_core]

// { dg-options "-w" }

fn f (s: &str) -> i32 {
    match &s {
        &"foo" => 0,
        _ => 1
    }
}