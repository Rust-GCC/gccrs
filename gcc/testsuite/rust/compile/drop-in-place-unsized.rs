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
pub unsafe fn drop_in_place<T: ?Sized>(to_drop: *mut T) {}
// { dg-message "sorry, unimplemented: .drop_in_place. on a slice is not supported yet" "" { target *-*-* } .-1 }
// { dg-message "sorry, unimplemented: .drop_in_place. on a trait object is not supported yet" "" { target *-*-* } .-2 }

struct Droppable;

impl Drop for Droppable {
    fn drop(&mut self) {}
}

trait Trait {}

impl Trait for Droppable {}

pub unsafe fn drop_slice(slice: *mut [Droppable]) {
    drop_in_place(slice);
}

pub unsafe fn drop_dyn(object: *mut dyn Trait) {
    drop_in_place(object);
}
