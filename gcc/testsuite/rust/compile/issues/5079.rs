#![feature(no_core, lang_items)]
#![no_core]

#[lang = "sized"]
trait Sized {}

trait Foo<T: ?Sized> {
    fn foo(self, _target: &T);
}

struct Bar;

impl<T> Foo<[T]> for Bar {
    fn foo(self, _target: &[T]) {}
}

impl Foo<str> for Bar {
    fn foo(self, _target: &str) {}
}

fn main() {
    let bar = Bar;

    bar.foo("something");
}