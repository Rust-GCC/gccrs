// { dg-additional-options "-w" }
#![feature(no_core, lang_items)]
#![no_core]

// Rust-GCC/gccrs#5150: each where-clause predicate has its own lifetime binder.

#[lang = "sized"]
pub trait Sized {}

struct Erase<F>(F);

trait Foo {}
trait Bar {}

impl<F> Foo for Erase<F>
where
    for<'a> F: Bar,
    for<'a> Erase<F>: Bar,
{
}
