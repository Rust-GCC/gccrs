// { dg-output "^1\r*\n2\r*\n1\r*\n2\r*\n1\r*\n2\r*\n1\r*\n2\r*\n1\r*\n2\r*\n$" }
// { dg-additional-options "-w" }
#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

extern "C" {
    fn printf(s: *const i8, ...);
}

#[lang = "sized"]
pub trait Sized {}

fn print(value: i32) {
    let msg = "%d\n\0" as *const str as *const i8;
    unsafe {
        printf(msg, value);
    }
}

trait Id {
    fn id() -> i32;
}

mod first {
    pub struct Same {}
}

mod second {
    pub struct Same {}
}

impl Id for first::Same {
    fn id() -> i32 {
        1
    }
}

impl Id for second::Same {
    fn id() -> i32 {
        2
    }
}

impl<'a> Id for &'a first::Same {
    fn id() -> i32 {
        1
    }
}

impl<'a> Id for &'a second::Same {
    fn id() -> i32 {
        2
    }
}

impl Id for *const first::Same {
    fn id() -> i32 {
        1
    }
}

impl Id for *const second::Same {
    fn id() -> i32 {
        2
    }
}

impl Id for (first::Same, i32) {
    fn id() -> i32 {
        1
    }
}

impl Id for (second::Same, i32) {
    fn id() -> i32 {
        2
    }
}

impl Id for [first::Same; 2] {
    fn id() -> i32 {
        1
    }
}

impl Id for [second::Same; 2] {
    fn id() -> i32 {
        2
    }
}

fn id<T: Id>() -> i32 {
    T::id()
}

fn nested<T: Id>() -> i32 {
    id::<T>()
}

fn main() -> i32 {
    print(nested::<first::Same>());
    print(nested::<second::Same>());
    print(nested::<&first::Same>());
    print(nested::<&second::Same>());
    print(nested::<*const first::Same>());
    print(nested::<*const second::Same>());
    print(nested::<(first::Same, i32)>());
    print(nested::<(second::Same, i32)>());
    print(nested::<[first::Same; 2]>());
    print(nested::<[second::Same; 2]>());
    0
}
