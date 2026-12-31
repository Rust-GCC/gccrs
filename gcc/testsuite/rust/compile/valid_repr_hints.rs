// { dg-additional-options "-w" }

#![feature(no_core, lang_items)]
#![no_core]

#[repr(C, align(8))]
struct Foo {
    x: i32
}

#[repr(packed)]
struct Bar {
    x: i32
}

#[repr(i32)]
enum Baz {
    Foo
}

#[repr(packed)]
struct Qux {
        x: i32
}

