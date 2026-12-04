// Copyright (C) 2020-2026 Free Software Foundation, Inc.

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

#ifndef RUST_HIR_TYPE_CHECK_ENUMITEM
#define RUST_HIR_TYPE_CHECK_ENUMITEM

#include "rust-hir-type-check-base.h"

namespace Rust {
namespace Resolver {

class TypeCheckEnumItem : public TypeCheckBase
{
public:
  struct DiscriminantState
  {
    TyTy::BaseType *repr_type;
    tree repr_tree;
    wide_int last_discriminant;
    bool uninit_discriminant;
    std::vector<std::pair<wide_int, location_t>> discriminant_values;
  };

  static TyTy::VariantDef *Resolve (HIR::EnumItem &item,
				    DiscriminantState &state);

protected:
  void visit (HIR::EnumItem &item);
  void visit (HIR::EnumItemTuple &item);
  void visit (HIR::EnumItemStruct &item);

private:
  TypeCheckEnumItem (DiscriminantState &state);

  std::unique_ptr<HIR::Expr> discriminant_of (HIR::EnumItem &item);
  PrimitiveCoreType as_coretype (TyTy::BaseType *ty);

  TyTy::VariantDef *variant;
  DiscriminantState &state;
};

} // namespace Resolver
} // namespace Rust

#endif // RUST_HIR_TYPE_CHECK_ENUMITEM
