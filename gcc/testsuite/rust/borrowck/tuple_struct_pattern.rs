// { dg-additional-options "-frust-borrowcheck -w" }
#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

#[lang = "sized"]
pub trait Sized {}

struct Wrapper<'a>(&'a i32);

fn unwrap<'a>(Wrapper(inner): Wrapper<'a>) -> &'a i32 {
    inner
}
