// { dg-output "^inner\r*\nouter\r*\nouter\r*\n$" }
// { dg-additional-options "-w" }
#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

extern "C" {
    fn printf(s: *const i8, ...);
}

#[lang = "sized"]
pub trait Sized {}

#[lang = "drop"]
pub trait Drop {
    fn drop(&mut self);
}

struct Inner;
struct Outer;

impl Drop for Inner {
    fn drop(&mut self) {
        unsafe {
            printf("inner\n\0" as *const str as *const i8);
        }
    }
}

impl Drop for Outer {
    fn drop(&mut self) {
        unsafe {
            printf("outer\n\0" as *const str as *const i8);
        }
    }
}

// `return` without a semicolon at the end of a block used to be dropped
fn early(c: bool) -> i32 {
    let _o = Outer;
    if c {
        let _i = Inner;
        return 1
    }
    7
}

fn unit_early(x: &mut i32, c: bool) {
    if c {
        *x = 1;
        return
    }
    *x = 7;
}

fn in_loop(c: bool) -> i32 {
    let x = loop {
        if c {
            return 1
        }
        break 4;
    };
    x
}

fn main() -> i32 {
    if early(true) != 1 {
        return 1;
    }
    if early(false) != 7 {
        return 2;
    }

    let mut x = 0;
    unit_early(&mut x, true);
    if x != 1 {
        return 3;
    }
    unit_early(&mut x, false);
    if x != 7 {
        return 4;
    }

    if in_loop(true) != 1 {
        return 5;
    }
    if in_loop(false) != 4 {
        return 6;
    }

    0
}
