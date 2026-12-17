// { dg-output "^drop 1\r*\ndrop 2\r*\ndrop 3\r*\ndrop 4\r*\ndrop 5\r*\ndrop outer\r*\ndrop 6\r*\ndrop 7\r*\ndrop 8\r*\ndrop 9\r*\ndrop 10\r*\ndrop 11\r*\ndrop 12\r*\nend\r*\n$" }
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
#[allow(unconditional_recursion)]
pub unsafe fn drop_in_place<T: ?Sized>(to_drop: *mut T) {
    // replaced by the drop glue of T
    drop_in_place(to_drop)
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

enum Choice {
    One(Droppable),
    Two(Droppable, Droppable),
    Empty,
}

struct Many {
    items: [Droppable; 3],
}

unsafe fn drop_through<T>(ptr: *mut T) {
    drop_in_place(ptr);
}

fn main() -> i32 {
    // the 1-tuples keep the values from also being dropped at the end of main
    let mut single = (Droppable { value: 1 },);
    let mut pair = Pair {
        first: Droppable { value: 2 },
        plain: 0,
        second: Droppable { value: 3 },
    };
    let mut nested = (Droppable { value: 4 }, 0, (Droppable { value: 5 },));
    let mut outer = (Outer {
        inner: Droppable { value: 6 },
    },);
    let mut two = Choice::Two(Droppable { value: 7 }, Droppable { value: 8 });
    let mut one = Choice::One(Droppable { value: 9 });
    let mut empty = Choice::Empty;
    let mut many = Many {
        items: [
            Droppable { value: 10 },
            Droppable { value: 11 },
            Droppable { value: 12 },
        ],
    };
    let mut plain = 0;

    unsafe {
        drop_in_place(&mut single.0 as *mut Droppable);
        drop_in_place(&mut pair as *mut Pair);
        drop_in_place(&mut nested as *mut (Droppable, i32, (Droppable,)));
        drop_in_place(&mut outer.0 as *mut Outer);
        drop_in_place(&mut two as *mut Choice);
        drop_through(&mut one as *mut Choice);
        drop_in_place(&mut empty as *mut Choice);
        drop_in_place(&mut many as *mut Many);
        drop_in_place(&mut plain as *mut i32);
    }

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
