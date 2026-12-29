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
// { dg-warning "values moved into a closure are not dropped by .drop_in_place. yet" "" { target *-*-* } .-1 }

#[lang = "fn_once"]
pub trait FnOnce<Args> {
    #[lang = "fn_once_output"]
    type Output;

    extern "rust-call" fn call_once(self, args: Args) -> Self::Output;
}

struct Droppable;

impl Drop for Droppable {
    fn drop(&mut self) {}
}

fn use_ref(_droppable: &Droppable) {}

unsafe fn drop_any<T>(object: *mut T) {
    drop_in_place(object);
}

fn main() {
    let captured = Droppable;
    let mut closure = move || use_ref(&captured);
    unsafe {
        drop_any(&mut closure);
    }
}
