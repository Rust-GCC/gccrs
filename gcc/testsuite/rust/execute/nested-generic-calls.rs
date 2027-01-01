// { dg-output "^1\r*\n102\r*\n1\r*\n3\r*\n104\r*\n5\r*\n106\r*\n107\r*\n8\r*\n$" }
// { dg-additional-options "-w" }
#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

extern "C" {
    fn printf(s: *const i8, ...);
}

#[lang = "sized"]
pub trait Sized {}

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

struct Wrapper<T> {
    inner: T,
}

impl<T: Show> Show for Wrapper<T> {
    fn show(&self) {
        self.inner.show();
    }
}

fn show<T: Show>(value: &T) {
    value.show();
}

fn nested<T: Show>(value: &T) {
    show(value);
}

fn explicit<T: Show>(value: &T) {
    show::<T>(value);
}

fn both<T: Show, U: Show>(first: &T, second: &U) {
    first.show();
    second.show();
}

fn swapped<T: Show, U: Show>(first: &T, second: &U) {
    both(second, first);
}

fn main() -> i32 {
    // every instance has to call its own instance of show
    nested(&Small { value: 1 });
    nested(&Big { padding: 0, value: 2 });
    nested(&Small { value: 1 });

    explicit(&Small { value: 3 });
    explicit(&Big { padding: 0, value: 4 });

    nested(&Wrapper { inner: Small { value: 5 } });
    nested(&Wrapper {
        inner: Big { padding: 0, value: 6 },
    });

    swapped(&Small { value: 8 }, &Big { padding: 0, value: 7 });
    0
}
