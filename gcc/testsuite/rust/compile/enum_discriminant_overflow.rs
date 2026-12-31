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

#[cfg(target_pointer_width = "64")]
enum IsizeNormal {
    A = 9223372036854775806,
    B = 2147483647, // i32 max
    C,
}

#[cfg(target_pointer_width = "32")]
enum IsizeNormal {
    A = 2147483646,
    B,
}

enum IsizeOverflow {
    #[cfg(target_pointer_width = "64")]
    A = 9223372036854775807, // i64 max

    #[cfg(target_pointer_width = "32")]
    A = 2147483647, // i32 max

    B, // { dg-error "enum discriminant overflowed .E0370." }
}

fn main() {}
