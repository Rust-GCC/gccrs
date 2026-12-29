// { dg-output "^drop own\r*\nend\r*\n$" }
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

union Plain {
    inner: ManuallyDrop<Droppable>,
    number: i32,
}

union Own {
    inner: ManuallyDrop<Droppable>,
    number: i32,
}

impl Drop for Own {
    fn drop(&mut self) {
        let msg = "drop own\n\0" as *const str as *const i8;
        unsafe {
            printf(msg);
        }
    }
}

fn main() -> i32 {
    let mut plain = ManuallyDrop {
        value: Plain { number: 1 },
    };
    let mut own = ManuallyDrop {
        value: Own { number: 2 },
    };
    // only the union's own drop runs, never the drop of a field
    unsafe {
        drop_in_place(&mut plain.value as *mut Plain);
        drop_in_place(&mut own.value as *mut Own);
    }

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
