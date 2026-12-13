#![no_std]

pub fn foo() {
    let mut a = 15;
    let mut a = &mut a;
    let mut a = a as *mut i32;

    unsafe { a.write(14) }
}
