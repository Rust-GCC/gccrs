#![feature(no_core)]
#![no_core]

#![feature(intrinsics)]

#![feature(lang_items)]
#[lang = "sized"]
pub trait Sized {}

#[lang = "clone"]
pub trait Clone: Sized {
    fn clone(&self) -> Self;
}

#[lang = "copy"]
pub trait Copy: Clone {}

macro_rules! impl_copy {
    ($($t:ty)*) => {
        $(
            impl Clone for $t {
                fn clone(&self) -> Self {
                    *self
                }
            }
            impl Copy for $t {}
        )*
    }
}

impl_copy! { i8 i16 i32 i64 isize }

extern "rust-intrinsic" {
    pub fn atomic_load_seqcst<T: Copy>(src: *const T) -> T;
    pub fn atomic_xadd<T: Copy>(dst: *mut T, val: T) -> T;
    pub fn atomic_xsub<T: Copy>(dst: *mut T, val: T) -> T;
    pub fn atomic_and<T: Copy>(dst: *mut T, val: T) -> T;
    pub fn atomic_nand<T: Copy>(dst: *mut T, val: T) -> T;
    pub fn atomic_or<T: Copy>(dst: *mut T, val: T) -> T;
    pub fn atomic_xor<T: Copy>(dst: *mut T, val: T) -> T;
}

fn main() -> i32 {
    unsafe {
        let mut a = -5i32;
        if atomic_xadd(&mut a, 3) != -5 || a != -2 {
            return 1;
        }
        if atomic_xsub(&mut a, -4) != -2 || a != 2 {
            return 2;
        }
        if atomic_and(&mut a, -1) != 2 || a != 2 {
            return 3;
        }
        if atomic_or(&mut a, -8) != 2 || a != -6 {
            return 4;
        }
        if atomic_xor(&mut a, -1) != -6 || a != 5 {
            return 5;
        }
        if atomic_nand(&mut a, 3) != 5 || a != -2 {
            return 6;
        }

        let mut b = 127i8;
        if atomic_xadd(&mut b, 1) != 127 || b != -128 {
            return 7;
        }
        if atomic_load_seqcst(&b) != -128 {
            return 8;
        }

        let c = -32768i16;
        if atomic_load_seqcst(&c) != -32768 {
            return 9;
        }

        let mut d = -7i64;
        if atomic_xsub(&mut d, 1) != -7 || atomic_load_seqcst(&d) != -8 {
            return 10;
        }

        let mut e = -1isize;
        if atomic_xadd(&mut e, 1) != -1 || atomic_load_seqcst(&e) != 0 {
            return 11;
        }
    }

    0
}
