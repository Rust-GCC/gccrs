// { dg-output "^drop 1\r*\ndrop 2\r*\ndrop 3\r*\ndrop 4\r*\ndrop loud\r*\ndrop 5\r*\ndrop loud\r*\ndrop quiet\r*\nend\r*\n$" }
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

enum Choice {
    One(Droppable),
    Two(Droppable, Droppable),
    Named { plain: i32, inner: Droppable },
    Plain(i32),
    Empty,
}

// its own drop runs before the fields of the active variant are dropped
enum Loud {
    Full(Droppable),
    Empty,
}

impl Drop for Loud {
    fn drop(&mut self) {
        let msg = "drop loud\n\0" as *const str as *const i8;
        unsafe {
            printf(msg);
        }
    }
}

// has nothing to drop besides itself
enum Quiet {
    Only,
}

impl Drop for Quiet {
    fn drop(&mut self) {
        let msg = "drop quiet\n\0" as *const str as *const i8;
        unsafe {
            printf(msg);
        }
    }
}

fn main() -> i32 {
    let mut two = ManuallyDrop {
        value: Choice::Two(Droppable { value: 1 }, Droppable { value: 2 }),
    };
    let mut one = ManuallyDrop {
        value: Choice::One(Droppable { value: 3 }),
    };
    let mut named = ManuallyDrop {
        value: Choice::Named {
            plain: 0,
            inner: Droppable { value: 4 },
        },
    };
    let mut plain = ManuallyDrop {
        value: Choice::Plain(0),
    };
    let mut empty = ManuallyDrop {
        value: Choice::Empty,
    };
    let mut loud = ManuallyDrop {
        value: Loud::Full(Droppable { value: 5 }),
    };
    let mut loud_empty = ManuallyDrop {
        value: Loud::Empty,
    };
    let mut quiet = ManuallyDrop {
        value: Quiet::Only,
    };

    unsafe {
        drop_in_place(&mut two.value as *mut Choice);
        drop_in_place(&mut one.value as *mut Choice);
        drop_in_place(&mut named.value as *mut Choice);
        drop_in_place(&mut plain.value as *mut Choice);
        drop_in_place(&mut empty.value as *mut Choice);
        drop_in_place(&mut loud.value as *mut Loud);
        drop_in_place(&mut loud_empty.value as *mut Loud);
        drop_in_place(&mut quiet.value as *mut Quiet);
    }

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
