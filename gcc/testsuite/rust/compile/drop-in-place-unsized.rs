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
// { dg-message "sorry, unimplemented: .drop_in_place. on the unsized type ..Droppable" "" { target *-*-* } .-1 }
// { dg-message "sorry, unimplemented: .drop_in_place. on the unsized type .dyn .Trait" "" { target *-*-* } .-2 }
// { dg-message "sorry, unimplemented: .drop_in_place. on the unsized type .SliceTail." "" { target *-*-* } .-3 }
// { dg-message "sorry, unimplemented: .drop_in_place. on the unsized type .DynTail." "" { target *-*-* } .-4 }
// { dg-message "sorry, unimplemented: .drop_in_place. on the unsized type .StrTail." "" { target *-*-* } .-5 }
// { dg-message "sorry, unimplemented: .drop_in_place. on the unsized type ..Pair" "" { target *-*-* } .-6 }

struct Droppable;

impl Drop for Droppable {
    fn drop(&mut self) {}
}

trait Trait {}

struct Pair {
    first: Droppable,
    second: Droppable,
}

struct SliceTail {
    first: Droppable,
    rest: [Droppable],
}

struct DynTail {
    first: Droppable,
    rest: dyn Trait,
}

struct StrTail {
    first: Droppable,
    rest: str,
}

pub unsafe fn drop_slice(slice: *mut [Droppable]) {
    drop_in_place(slice);
}

pub unsafe fn drop_dyn(object: *mut dyn Trait) {
    drop_in_place(object);
}

pub unsafe fn drop_slice_tail(tail: *mut SliceTail) {
    drop_in_place(tail);
}

pub unsafe fn drop_dyn_tail(tail: *mut DynTail) {
    drop_in_place(tail);
}

pub unsafe fn drop_str_tail(tail: *mut StrTail) {
    drop_in_place(tail);
}

pub unsafe fn drop_tuple_tail(tail: *mut (i32, [Pair])) {
    drop_in_place(tail);
}
