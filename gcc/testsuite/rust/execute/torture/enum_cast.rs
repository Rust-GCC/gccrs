#![feature(no_core)]
#![no_core]
#![feature(arbitrary_enum_discriminant)]

enum Enum1 {
    Foo,
    Bar,
    Baz,
}

fn enum1() -> isize {
    let _0 = Enum1::Foo as isize;
    let _1 = Enum1::Bar as isize;
    let _2 = Enum1::Baz as isize;

    _0 + (1 - _1) + (2 - _2)
}

// ------------------------------------------

enum Fieldless {
    Tuple(),
    Struct {},
    Unit,
}

fn fieldless() -> isize {
    let _0 = Fieldless::Tuple() as isize;
    let _1 = Fieldless::Struct {} as isize;
    let _2 = Fieldless::Unit as isize;

    _0 + (1 - _1) + (2 - _2)
}

// ------------------------------------------

#[repr(u8)]
enum FieldlessWithDiscriminants {
    First = 10,
    Tuple(),
    Second = 20,
    Struct {},
    Unit,
}

fn fieldless_with_discriminants() -> isize {
    let _10 = FieldlessWithDiscriminants::First as u8;
    let _11 = FieldlessWithDiscriminants::Tuple() as u8;
    let _20 = FieldlessWithDiscriminants::Second as u8;
    let _21 = FieldlessWithDiscriminants::Struct {} as u8;
    let _22 = FieldlessWithDiscriminants::Unit as u8;

    ((10 - _10) + (11 - _11) + (20 - _20) + (21 - _21) + (22 - _22)) as isize
}

// ------------------------------------------

#[repr(u8)]
enum Enum2 {
    Unit,
    Tuple(bool),
    Struct { _a: bool },
}

impl Enum2 {
    fn discriminant(&self) -> u8 {
        unsafe { *(self as *const Self as *const u8) }
    }
}

fn enum2() -> isize {
    let unit_like = Enum2::Unit;
    let tuple_like = Enum2::Tuple(true);
    let struct_like = Enum2::Struct { _a: false };

    (unit_like.discriminant() + (1 - tuple_like.discriminant()) + (2 - struct_like.discriminant()))
        as isize
}

// -----------------------------------------

const CONST_CAST: isize = Fieldless::Struct {} as isize;

// -----------------------------------------

fn main() -> i32 {
    ((1 - CONST_CAST) + enum1() + enum2() + fieldless() + fieldless_with_discriminants()) as i32
}
