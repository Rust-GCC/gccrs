// { dg-output "^1\r*\n102\r*\n3\r*\n$" }
// { dg-additional-options "-w" }
#![feature(no_core)]
#![feature(lang_items)]
#![feature(unboxed_closures)]
#![no_core]

extern "C" {
    fn printf(s: *const i8, ...);
}

#[lang = "sized"]
pub trait Sized {}

#[lang = "fn_once"]
pub trait FnOnce<Args> {
    #[lang = "fn_once_output"]
    type Output;

    extern "rust-call" fn call_once(self, args: Args) -> Self::Output;
}

fn print(value: i32) {
    let msg = "%d\n\0" as *const str as *const i8;
    unsafe {
        printf(msg, value);
    }
}

trait Show {
    fn show(&self);
}

struct Small {
    value: i32,
}

struct Big {
    padding: i64,
    value: i32,
}

impl Show for Small {
    fn show(&self) {
        print(self.value);
    }
}

impl Show for Big {
    fn show(&self) {
        print(self.value + 100);
    }
}

fn call<T: Show>(value: T) {
    let show = |value: T| value.show();
    show(value);
}

fn main() -> i32 {
    call(Small { value: 1 });
    call(Big { padding: 0, value: 2 });
    call(Small { value: 3 });
    0
}
