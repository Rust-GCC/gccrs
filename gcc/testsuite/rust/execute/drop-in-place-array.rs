// { dg-output "^drop 1\r*\ndrop 2\r*\ndrop 3\r*\ndrop 4\r*\ndrop 5\r*\ndrop 6\r*\ndrop 7\r*\nend\r*\n$" }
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

struct Many {
    items: [Droppable; 3],
}

fn main() -> i32 {
    let mut many = ManuallyDrop {
        value: Many {
            items: [
                Droppable { value: 1 },
                Droppable { value: 2 },
                Droppable { value: 3 },
            ],
        },
    };
    let mut nested = ManuallyDrop {
        value: [
            [Droppable { value: 4 }, Droppable { value: 5 }],
            [Droppable { value: 6 }, Droppable { value: 7 }],
        ],
    };
    let mut none: ManuallyDrop<[Droppable; 0]> = ManuallyDrop { value: [] };

    unsafe {
        drop_in_place(&mut many.value as *mut Many);
        drop_in_place(&mut nested.value as *mut [[Droppable; 2]; 2]);
        drop_in_place(&mut none.value as *mut [Droppable; 0]);
    }

    let msg = "end\n\0" as *const str as *const i8;
    unsafe {
        printf(msg);
    }
    0
}
