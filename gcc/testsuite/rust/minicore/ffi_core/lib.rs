// { dg-additional-options "-frust-compat-version=1.64" }
#![feature(no_core)]
#![feature(lang_items)]
#![feature(fundamental)]
#![feature(rustc_attrs)]
#![feature(arbitrary_self_types)]
#![feature(optin_builtin_traits)]
#![feature(prelude_import)]
#![feature(intrinsics)]
#![feature(staged_api)]
#![no_core]

pub use clone::Clone;
pub use marker::{Copy, Sized};

#[macro_export]
macro_rules! panic {
    ($($arg:tt),*) => {
        $(
                let _ = $arg;
        )*
        $crate::panic_handler()
    };
}

#[macro_export]
#[rustc_builtin_macro]
macro_rules! assert {
    ($cond:expr $(,)?) => {{ /* compiler built-in */ }};
    ($cond:expr, $($arg:tt)+) => {{ /* compiler built-in */ }};
}

pub mod ffi {
    #[repr(u8)]
    pub enum c_void {
        __variant1,
    }

    pub type c_char = i8;
    pub type c_schar = i8;
    pub type c_uchar = u8;
    pub type c_short = i16;
    pub type c_ushort = u16;

    pub type c_int = c_int_definition::c_int;
    pub type c_uint = c_int_definition::c_uint;

    pub type c_long = c_long_definition::c_long;
    pub type c_ulong = c_long_definition::c_ulong;

    pub type c_longlong = i64;
    pub type c_ulonglong = u64;

    pub type c_float = f32;
    pub type c_double = f64;

    mod c_long_definition {
        pub(super) type c_long = i64;
        pub(super) type c_ulong = u64;
    }

    mod c_int_definition {
        pub(super) type c_int = i32;
        pub(super) type c_uint = u32;
    }

    #[lang = "CStr"]
    #[repr(transparent)]
    pub struct CStr {
        _inner: [c_char],
    }
}

#[rustc_builtin_macro]
#[macro_export]
macro_rules! concat {
    ($($e:expr),* $(,)?) => {{ /* compiler built-in */ }};
}

#[rustc_builtin_macro]
#[macro_export]
macro_rules! stringify {
    ($($t:tt)*) => {
        /* compiler built-in */
    };
}

pub const fn panic_handler() {}

pub mod mem {

    use crate::intrinsics;

    #[inline(always)]
    #[rustc_promotable]
    pub const fn size_of<T>() -> usize {
        intrinsics::size_of::<T>()
    }
}

pub mod intrinsics {

    extern "rust-intrinsic" {
        #[rustc_const_stable(feature = "const_size_of", since = "1.40.0")]
        pub fn size_of<T>() -> usize;
    }
}

pub mod marker {
    use crate::Clone;
    #[lang = "sized"]
    #[fundamental] // for Default, for example, which requires that `[T]: !Default` be evaluatable
    #[rustc_specialization_trait]
    pub trait Sized {
        // Empty.
    }

    #[lang = "copy"]
    #[rustc_unsafe_specialization_marker]
    pub trait Copy: Clone {
        // Empty.
    }
}

pub mod clone {
    use crate::Sized;
    #[lang = "clone"]
    pub trait Clone: Sized {
        #[must_use = "cloning is often expensive and is not expected to have side effects"]
        fn clone(&self) -> Self;

        /// Performs copy-assignment from `source`.
        ///
        /// `a.clone_from(&b)` is equivalent to `a = b.clone()` in functionality,
        /// but can be overridden to reuse the resources of `a` to avoid unnecessary
        /// allocations.
        #[inline]
        fn clone_from(&mut self, source: &Self) {
            *self = source.clone()
        }
    }
}

#[lang = "sync"]
pub unsafe auto trait Sync {}

pub unsafe auto trait Send {
    // empty.
}

#[lang = "structural_peq"]
pub trait StructuralPartialEq {
    // Empty.
}

#[lang = "structural_teq"]
pub trait StructuralEq {
    // Empty.
}

#[lang = "receiver"]
#[doc(hidden)]
pub trait Receiver {
    // Empty.
}

#[prelude_import]
mod prelude {
    pub use crate::assert;
    pub use crate::clone::Clone;
    pub use crate::concat;
    pub use crate::marker::{Copy, Sized};
    pub use crate::panic;
    pub use crate::stringify;
}
