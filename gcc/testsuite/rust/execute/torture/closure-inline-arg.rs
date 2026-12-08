// { dg-output "^7\r*\n15\r*\n10\r*\n15\r*\n30\r*\n6\r*\n107\r*\n$" }
#![feature(no_core)]
#![no_core]
#![feature(lang_items)]

extern "C" {
    fn printf(s: *const i8, ...);
}

#[lang = "sized"]
pub trait Sized {}

#[lang = "fn_once"]
pub trait FnOnce<Args> {
    #[lang = "fn_once_output"]
    type Output;

    extern "rust-call" fn call_once(self, args: Args) -> Self::Output;
}

fn print(n: i64) {
    unsafe {
        printf("%lld\n\0" as *const str as *const i8, n);
    }
}

fn run<F: FnOnce()>(f: F) {
    f();
}

fn apply<F: FnOnce(i64) -> i64>(f: F) -> i64 {
    f(5)
}

fn apply2<F: FnOnce(i64, i64) -> i64>(f: F) -> i64 {
    f(5, 2)
}

fn run2<F: FnOnce() -> i64>(f: F) -> i64 {
    f()
}

fn pick<F: FnOnce(i64) -> i64>(f: F, first: bool) -> i64 {
    if first {
        f(1)
    } else {
        f(2) + 100
    }
}

fn main() -> i32 {
    // closures passed straight in used to be called before they were compiled
    run(|| print(7));
    print(apply(|x: i64| x * 3));
    print(apply2(|x: i64, y: i64| x * y));

    let k = 3;
    print(apply(|x: i64| x * k));

    // a closure calling the same generic fn with another closure
    print(run2(|| run2(|| 6) * 5));
    print(pick(|x: i64| x * 6, true));
    print(pick(
        |x: i64| {
            let r = pick(|z: i64| z + 2, true);
            r + x * 2
        },
        false,
    ));
    0
}
