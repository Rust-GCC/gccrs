// gcc/testsuite/rust/minicore/internal_path_res_core/lib.rs
// { dg-additional-options "-frust-edition=2018" }

#![feature(no_core)]
#![feature(lang_items)]
#![no_core]

pub mod prelude {
    pub mod rust_2021 {
        
    }
}

pub mod marker {
    pub struct PhantomPinned;

    #[lang = "sized"]
    pub trait Sized {}

    #[lang = "phantom_data"]
    pub struct PhantomData<T>;
}

pub mod ops {
    pub trait Deref {}
}
