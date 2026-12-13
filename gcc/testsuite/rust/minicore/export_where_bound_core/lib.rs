#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

#[lang = "sized"]
trait Sized {}

#[lang = "mut_ptr"]
impl<T> *mut T {
    pub unsafe fn write<T>(self, _val: T)
    where
        T: Sized,
    {}
}
