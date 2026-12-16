// { dg-output "^1\r*\n2\r*\n$" }
#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

extern "C" {
    fn printf(s: *const i8, ...);
}

#[lang = "sized"]
pub trait Sized {}

trait Foo {
    fn foo(&self) -> i32;
}

trait Bar {
    fn bar(&self) -> i32;
}

struct S;

impl Foo for S {
    fn foo(&self) -> i32 {
        1
    }
}

impl Bar for S {
    fn bar(&self) -> i32 {
        2
    }
}

fn show(value: i32) {
    let msg = "%d\n\0" as *const str as *const i8;
    unsafe {
        printf(msg, value);
    }
}

// needs one instance for dyn Foo and another one for dyn Bar
fn same<T: ?Sized>(value: &T) -> &T {
    value
}

fn main() -> i32 {
    let s = S;
    let foo: &dyn Foo = &s;
    let bar: &dyn Bar = &s;

    let foo: &dyn Foo = same(foo);
    let bar: &dyn Bar = same(bar);
    let foo: &dyn Foo = same(foo);

    show(foo.foo());
    show(bar.bar());
    0
}
