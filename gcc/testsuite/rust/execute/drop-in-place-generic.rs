// { dg-output "^own 1\r*\nown 2\r*\ndrop 3\r*\nown 4\r*\ndrop 5\r*\ndrop 6\r*\n$" }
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

struct Generic<T> {
    id: i32,
    value: T,
}

impl<U> Drop for Generic<U> {
    fn drop(&mut self) {
        let msg = "own %d\n\0" as *const str as *const i8;
        unsafe {
            printf(msg, self.id);
        }
    }
}

struct Outer {
    nested: Generic<Generic<Droppable>>,
    plain: Generic<bool>,
    last: (Droppable, Droppable),
}

fn main() -> i32 {
    let mut outer = ManuallyDrop {
        value: Outer {
            nested: Generic {
                id: 1,
                value: Generic {
                    id: 2,
                    value: Droppable { value: 3 },
                },
            },
            plain: Generic { id: 4, value: true },
            last: (Droppable { value: 5 }, Droppable { value: 6 }),
        },
    };
    unsafe {
        drop_in_place(&mut outer.value as *mut Outer);
    }
    0
}
