#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

#[lang = "sized"]
pub trait Sized {}

#[lang = "drop_in_place"]
pub unsafe fn drop_in_place<T>(_to_drop: T) {}
// { dg-error ".drop_in_place. must be generic over one type and take a raw pointer to it" "" { target *-*-* } .-1 }

pub fn call() {
    unsafe {
        drop_in_place(1);
    }
}
