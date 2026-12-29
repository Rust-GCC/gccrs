// { dg-output "^drop 1\r*\ndrop 2\r*\nend\r*\n$" }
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

#[lang = "drop_in_place"]
pub unsafe fn drop_in_place<T: ?Sized>(_to_drop: *mut T) {}

// keeps the values from also being dropped at the end of main
#[lang = "manually_drop"]
pub struct ManuallyDrop<T: ?Sized> {
    value: T,
}

struct Droppable {
    value: i32,
}

impl Drop for Droppable {
    fn drop(&mut self) {
        let msg = "drop %d\n\0" as *const str as *const i8;
        unsafe {
            printf(msg, self.value);
        }
    }
}

#[repr(transparent)]
struct Wrapper {
    inner: Droppable,
}

struct Outer {
    wrapper: Wrapper,
    last: Droppable,
}

fn main() -> i32 {
    let mut outer = ManuallyDrop {
        value: Outer {
            wrapper: Wrapper {
                inner: Droppable { value: 1 },
            },
            last: Droppable { value: 2 },
        },
    };

    unsafe {
        drop_in_place(&mut outer.value as *mut Outer);
    }

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
