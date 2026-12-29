// { dg-output "^drop 1\r*\ndrop 2\r*\ndrop 3\r*\ndrop 4\r*\ndrop 5\r*\ndrop outer\r*\ndrop 6\r*\ndrop 7\r*\nend\r*\n$" }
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

struct Pair {
    first: Droppable,
    plain: i32,
    second: Droppable,
}

// its own drop runs before its fields are dropped
struct Outer {
    inner: Droppable,
}

impl Drop for Outer {
    fn drop(&mut self) {
        let msg = "drop outer\n\0" as *const str as *const i8;
        unsafe {
            printf(msg);
        }
    }
}

unsafe fn drop_through<T>(ptr: *mut T) {
    drop_in_place(ptr);
}

fn main() -> i32 {
    let mut single = ManuallyDrop {
        value: Droppable { value: 1 },
    };
    let mut pair = ManuallyDrop {
        value: Pair {
            first: Droppable { value: 2 },
            plain: 0,
            second: Droppable { value: 3 },
        },
    };
    let mut nested = ManuallyDrop {
        value: (Droppable { value: 4 }, 0, (Droppable { value: 5 },)),
    };
    let mut outer = ManuallyDrop {
        value: Outer {
            inner: Droppable { value: 6 },
        },
    };
    let mut generic = ManuallyDrop {
        value: Droppable { value: 7 },
    };
    let mut plain = 0;

    unsafe {
        drop_in_place(&mut single.value as *mut Droppable);
        drop_in_place(&mut pair.value as *mut Pair);
        drop_in_place(&mut nested.value as *mut (Droppable, i32, (Droppable,)));
        drop_in_place(&mut outer.value as *mut Outer);
        drop_through(&mut generic.value as *mut Droppable);
        drop_in_place(&mut plain as *mut i32);
    }

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
