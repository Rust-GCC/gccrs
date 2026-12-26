#![feature(no_core)]
#![no_core]

enum Fieldless {
    Unit,
    Tuple(),
    Struct {},
}

enum WithPayload {
    Unit,
    Tuple(i32),
    Struct { a: i32 },
}

enum Empty {}

struct A {
    a: i32,
}

struct B(i32);

union C {
    c: i32,
}

fn check_empty(e: Empty) {
    let _ = e as isize;
    let _ = e as f32; // { dg-error "casting .Empty. as .f32. is invalid" }
    let _ = e as char; // { dg-error "only .u8. can be cast as .char., not .Empty." }
    let _ = e as bool; // { dg-error "cannot cast as .bool." }
    let _ = e as *const u8; // { dg-error "casting .Empty. as .*const u8. is invalid" }
}

fn main() {
    let _ = Fieldless::Unit as isize;
    let _ = Fieldless::Tuple() as usize;
    let _ = Fieldless::Struct {} as u8;

    let _ = Fieldless::Unit as f64; // { dg-error "casting .Fieldless. as .f64. is invalid" }
    let _ = Fieldless::Unit as char; // { dg-error "only .u8. can be cast as .char., not .Fieldless." }
    let _ = Fieldless::Unit as bool; // { dg-error "cannot cast as .bool." }
    let _ = Fieldless::Unit as *const i32; // { dg-error "casting .Fieldless. as .*const i32. is invalid" }

    let _ = WithPayload::Unit as isize; // { dg-error "non-primitive cast: .WithPayload. as .isize." }
    let _ = WithPayload::Tuple(1) as isize; // { dg-error "non-primitive cast: .WithPayload. as .isize." }
    let _ = WithPayload::Struct { a: 1 } as isize; // { dg-error "non-primitive cast: .WithPayload. as .isize." }
    let _ = WithPayload::Struct { a: 1 } as char; // { dg-error "non-primitive cast: .WithPayload. as .char." }

    let _ = A { a: 12 } as i32; // { dg-error "non-primitive cast: .A. as .i32." }
    let _ = B(12) as i32; // { dg-error "non-primitive cast: .B. as .i32." }
    let _ = C { c: 12 } as i32; // { dg-error "non-primitive cast: .C. as .i32." }
}
