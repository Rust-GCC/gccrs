// { dg-output "^drop 2\r*\ndrop 1\r*\n$" }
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

struct Droppable {
    value: i32,
}

fn main() -> i32 {
    let _a = Droppable { value: 1 };
    let _b = Droppable { value: 2 };
    0
}

impl Drop for Droppable {
    fn drop(&mut self) {
        let msg = "drop %d\n\0" as *const str as *const i8;
        unsafe {
            printf(msg, self.value);
        }
    }
}
