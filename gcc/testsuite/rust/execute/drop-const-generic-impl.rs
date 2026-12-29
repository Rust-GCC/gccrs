// { dg-output "^end\r*\ndrop 2 of 4\r*\ndrop 1 of 3\r*\n$" }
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

struct Droppable<const N: usize> {
    value: i32,
}

impl<const N: usize> Drop for Droppable<N> {
    fn drop(&mut self) {
        let msg = "drop %d of %d\n\0" as *const str as *const i8;
        unsafe {
            printf(msg, self.value, N as i32);
        }
    }
}

fn main() -> i32 {
    let _a = Droppable::<3> { value: 1 };
    let _b = Droppable::<4> { value: 2 };

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
