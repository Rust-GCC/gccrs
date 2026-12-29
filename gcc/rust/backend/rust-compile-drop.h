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

#ifndef RUST_COMPILE_DROP_H
#define RUST_COMPILE_DROP_H

#include "rust-compile-base.h"
#include "rust-compile-context.h"

namespace Rust {
namespace Compile {

class CompileDrop : public HIRCompileBase
{
public:
  CompileDrop (Context *ctx);

  bool type_has_drop_impl (TyTy::BaseType *ty);

  tree build_current_scope_drop_cleanup ();

  // Compile the body of the drop_in_place lang item, which drops the value its
  // parameter points to
  void compile_drop_in_place (const std::vector<Bvariable *> &params,
			      TyTy::FnType &fn_type, location_t locus);

private:
  // Whether dropping a value of this type runs any code, either its own Drop
  // impl or the drop of something it contains
  bool type_needs_drop (TyTy::BaseType *ty);
  bool adt_needs_drop (TyTy::ADTType &adt);
  bool tuple_needs_drop (TyTy::TupleType &tuple);
  bool closure_needs_drop (TyTy::ClosureType &closure);

  tree compile_drop_call (tree place, TyTy::BaseType *ty, location_t locus);

  // Add the drop of the value at PLACE to STMTS, if it needs one
  void add_drop (std::vector<tree> &stmts, tree place, TyTy::BaseType *ty,
		 location_t locus);

  // Drop what a value contains, without running its own Drop impl
  std::vector<tree> compile_content_drops (tree place, TyTy::BaseType *ty,
					   location_t locus);
  std::vector<tree> compile_transparent_drops (tree place, TyTy::ADTType &adt,
					       location_t locus);
  std::vector<tree> compile_variant_drops (tree record,
					   TyTy::VariantDef &variant,
					   location_t locus);
  std::vector<tree> compile_tuple_drops (tree place, TyTy::TupleType &tuple,
					 location_t locus);
  std::vector<tree> compile_enum_drops (tree place, TyTy::ADTType &adt,
					location_t locus);
  std::vector<tree> compile_array_drops (tree place, TyTy::ArrayType &array,
					 location_t locus);

  void
  emit_drop_candidate_calls (const std::vector<DropCandidate> &drop_candidates);
};

} // namespace Compile
} // namespace Rust

#endif // RUST_COMPILE_DROP_H