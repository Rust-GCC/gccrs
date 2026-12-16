// { dg-output "^drop 2\r*\ndrop 4\r*\nend\r*\n$" }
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

struct Holder {
    kept: ManuallyDrop<Droppable>,
    dropped: Droppable,
}

fn main() -> i32 {
    let mut holder = Holder {
        kept: ManuallyDrop {
            value: Droppable { value: 1 },
        },
        dropped: Droppable { value: 2 },
    };
    let mut kept = ManuallyDrop {
        value: Droppable { value: 3 },
    };
    let mut inner = ManuallyDrop {
        value: Droppable { value: 4 },
    };

    unsafe {
        drop_in_place(&mut holder as *mut Holder);
        drop_in_place(&mut kept as *mut ManuallyDrop<Droppable>);
        // what ManuallyDrop::drop does
        drop_in_place(&mut inner.value as *mut Droppable);
    }

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
