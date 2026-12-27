// gcc/testsuite/rust/minicore/internal_path_res.rs
// { dg-additional-options "-frust-edition=2018" }

#![no_std]

#[prelude_import]
use core::prelude::rust_2021::*;

use core::{
    marker::PhantomData
};

#[doc(hidden)]
pub mod __internal {
    use core::marker::PhantomPinned;
    use core::ops::Deref;
}
