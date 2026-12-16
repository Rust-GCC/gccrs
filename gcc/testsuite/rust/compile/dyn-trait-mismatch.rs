#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

#[lang = "sized"]
pub trait Sized {}

trait Foo {}
trait Bar {}

fn takes_bar(bar: &dyn Bar) {}

fn pass_foo(foo: &dyn Foo) {
    takes_bar(foo);
    // { dg-error "bounds not satisfied for dyn .Foo<Self>. .Bar. is not satisfied .E0277." "" { target *-*-* } .-1 }
}
