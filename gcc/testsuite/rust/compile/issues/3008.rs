#![feature(no_core)]
#![no_core]
#![feature(optin_builtin_traits)]

trait A {}
trait B {}
trait C {}

auto trait Aa {}
auto trait Ab {}
auto trait Ac {}

impl dyn A + B {} // { dg-error "only auto traits can be used as additional traits in a trait object .E0225." }
impl dyn A + B + C {} // { dg-error "only auto traits can be used as additional traits in a trait object .E0225." }
impl dyn 'static + {} // { dg-error "at least one trait is required for an object type .E0224." }
impl dyn Aa + Ab + Ac {} // { dg-error "no nominal type found for inherent implementation .E0118." }
impl dyn A + Aa + Ab + Ac {}
