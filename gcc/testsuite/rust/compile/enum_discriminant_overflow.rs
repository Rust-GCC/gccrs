#![feature(no_core)]
#![no_core]

#[repr(u8)]
enum Foo {
    A = 256, // { dg-error "integer overflows the respective type .u8." }
}

#[repr(u8)]
enum Bar {
    A = 100 + 200, // { dg-error {attempt to compute .100 \+ 200., which would overflow \[E0080\]} }
}

#[repr(u8)]
enum Baz {
    A = 255,
    B, // { dg-error "enum discriminant overflowed .E0370." }
}

#[repr(i8)]
enum Qux {
    A = 127,
    B, // { dg-error "enum discriminant overflowed .E0370." }
}

#[repr(u64)]
enum Wi64 {
    A = 18446744073709551615,
    B, // { dg-error "enum discriminant overflowed .E0370." }
}

#[repr(u64)]
enum Wi64_1 {
    A = 18446744073709551616, // { dg-error "integer overflows the respective type .u64." }
}

#[repr(u128)]
enum Wi128 {
    A = 184467640737095516120,
}

fn main() {}
