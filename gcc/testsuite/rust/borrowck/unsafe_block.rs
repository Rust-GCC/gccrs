// { dg-additional-options "-frust-borrowcheck" }
#![feature(no_core)]
#![no_core]

extern "C" {
    fn printf(s: *const i8, ...);
}

pub fn value() -> i32 {
    let x = unsafe { 1 };
    x
}

pub fn variadic() {
    unsafe {
        let a = "%i\n";
        let b = a as *const str;
        let c = b as *const i8;
        printf(c, 1);
    }
}
