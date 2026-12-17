// { dg-additional-options "-frust-borrowcheck" }
#![feature(no_core)]
#![no_core]

struct A {
    i: i32,
}

fn use_after_move() {
    let a = A { i: 1 };
    unsafe {
        let b = a;
        let c = a; // { dg-error "use of moved value" }
    }
}

fn moved_out_of_block() {
    let a = A { i: 1 };
    let b = unsafe { a };
    let c = a; // { dg-error "use of moved value" }
}
