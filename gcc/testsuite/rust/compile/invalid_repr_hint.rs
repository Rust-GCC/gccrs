#![feature(no_core)]
#![no_core]

#[repr(InvalidRepr)] // { dg-error "unrecognized representation hint" }
struct Foo {
    x: i32,
}

#[repr(align)] // { dg-error "invalid .repr.align.. attribute: .align. needs an argument" }
struct Bar {
    x: i32,
}

#[repr(align(3))] // { dg-error "invalid .repr.align.. attribute: not a power of two" }
struct Baz {}

#[repr(packed(3))] // { dg-error "invalid .repr.packed.. attribute: not a power of two" }
struct Qux {}

#[repr(u8)]
struct Quxx { // { dg-error "integer representation cannot be used on structs" }
    x: i32,
}

#[repr(packed, align(4))]
struct Corge { x: u8 } // { dg-error "type has conflicting packed and align representation hints" }
