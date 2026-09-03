// Copyright (C) 2026 Free Software Foundation, Inc.

// This file is part of GCC.

// GCC is free software; you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 3, or (at your option) any later
// version.

// GCC is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
// for more details.

// You should have received a copy of the GNU General Public License
// along with GCC; see the file COPYING3.  If not see
// <http://www.gnu.org/licenses/>.

#ifndef RUST_FEATURE_STABILITY_H
#define RUST_FEATURE_STABILITY_H

#include "rust-system.h"
#include "stdbackport/optional"
#include "rust-attribute-values.h"

namespace Rust {

enum class Stability
{
  STABLE,
  UNSTABLE,

};

inline gcc::optional<Stability>
stability_of_attr (const std::string &attr_name)
{
  if (attr_name == Values::Attributes::STABLE)
    return Stability::STABLE;
  else if (attr_name == Values::Attributes::UNSTABLE)
    return Stability::UNSTABLE;
  else if (attr_name == Values::Attributes::RUSTC_CONST_STABLE)
    return Stability::STABLE;
  else if (attr_name == Values::Attributes::RUSTC_CONST_UNSTABLE)
    return Stability::UNSTABLE;

  return gcc::nullopt;
}

} // namespace Rust
#endif
