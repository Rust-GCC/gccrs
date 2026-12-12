#![feature(no_core)]
#![no_core]

#[repr(i32)]
enum Foo {} // { dg-error "unsupported representation for zero-variant enum" }
trait NewTrait {}
impl NewTrait for Foo {}