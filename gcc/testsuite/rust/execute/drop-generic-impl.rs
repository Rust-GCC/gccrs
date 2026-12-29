// { dg-output "^1\r*\n2\r*\n1\r*\n$" }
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

fn print(value: i32) {
    let msg = "%d\n\0" as *const str as *const i8;
    unsafe {
        printf(msg, value);
    }
}

trait Id {
    fn id(&self) -> i32;
}

impl Id for u8 {
    fn id(&self) -> i32 {
        1
    }
}

impl Id for bool {
    fn id(&self) -> i32 {
        2
    }
}

struct Generic<T: Id> {
    value: T,
}

impl<T: Id> Drop for Generic<T> {
    fn drop(&mut self) {
        print(self.value.id());
    }
}

fn main() -> i32 {
    let _first = Generic { value: 1u8 };
    let _second = Generic { value: true };
    let _third = Generic { value: 2u8 };
    0
}
