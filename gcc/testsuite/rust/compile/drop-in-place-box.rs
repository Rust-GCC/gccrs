#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

#[lang = "sized"]
pub trait Sized {}

#[lang = "drop"]
pub trait Drop {
    fn drop(&mut self);
}

#[lang = "drop_in_place"]
pub unsafe fn drop_in_place<T: ?Sized>(_to_drop: *mut T) {}
// { dg-message "sorry, unimplemented: dropping a .Box. in .drop_in_place. is not supported yet" "" { target *-*-* } .-1 }

#[lang = "owned_box"]
pub struct Box<T> {
    pointer: *mut T,
}

impl<T> Drop for Box<T> {
    fn drop(&mut self) {}
}

pub unsafe fn drop_box(object: *mut Box<i32>) {
    drop_in_place(object);
}
