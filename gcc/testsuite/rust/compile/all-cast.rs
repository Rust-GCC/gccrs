#![feature(no_core)]
#![no_core]

fn main() {
    let x = 5;
    let x_is_nonzero = x as bool; // { dg-error "cannot cast as .bool." }

    0u32 as char; // { dg-error "only .u8. can be cast as .char., not .u32." }

    let x = &[1_usize, 2] as [usize]; // { dg-error "cast to unsized type: .& .usize; 2.. as ..usize.." }

    let a = &0u8; // Here, `x` is a `&u8`.
    let y: u32 = a as u32; // { dg-error "casting .& u8. as .u32. is invalid" }
}
