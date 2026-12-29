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

// there is nothing to drop in these, so they don't need the fat pointer
pub unsafe fn drop_slice(slice: *mut [i32]) {
    drop_in_place(slice);
}

pub unsafe fn drop_str(string: *mut str) {
    drop_in_place(string);
}
