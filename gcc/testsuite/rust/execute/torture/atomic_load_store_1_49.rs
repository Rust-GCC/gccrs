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

impl Clone for u32 {
    fn clone(&self) -> Self {
        *self
    }
}

impl Copy for u32 {}

// the names core 1.49 calls in sync/atomic.rs
extern "rust-intrinsic" {
    pub fn atomic_store<T: Copy>(dst: *mut T, val: T);
    pub fn atomic_store_rel<T: Copy>(dst: *mut T, val: T);
    pub fn atomic_load<T: Copy>(src: *const T) -> T;
    pub fn atomic_load_acq<T: Copy>(src: *const T) -> T;
}

fn main() -> i32 {
    let mut x = 0u32;

    unsafe {
        atomic_store(&mut x, 1);
        if atomic_load(&x) != 1 {
            return 1;
        }

        atomic_store_rel(&mut x, 2);
        if atomic_load_acq(&x) != 2 {
            return 2;
        }
    }

    0
}
