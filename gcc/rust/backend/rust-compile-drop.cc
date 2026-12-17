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

#include "rust-compile-drop.h"
#include "rust-compile-drop-builder.h"
#include "rust-compile-base.h"
#include "rust-compile-context.h"
#include "rust-compile-implitem.h"
#include "rust-compile-expr.h"
#include "rust-compile-type.h"
#include "rust-bir-drop-analysis.h"
#include "rust-hir-path-probe-impl-trait.h"
#include "rust-hir-trait-reference.h"
#include "rust-hir-type-bounds.h"
#include "rust-lang-item.h"
#include "rust-tyty.h"
#include "fold-const.h"

namespace Rust {
namespace Compile {

CompileDrop::CompileDrop (Context *ctx) : ctx (ctx) {}

bool
CompileDrop::type_has_drop_impl (TyTy::BaseType *ty)
{
  auto drop_lang_item
    = ctx->get_mappings ().lookup_lang_item (LangItem::Kind::DROP);

  if (!drop_lang_item.has_value ())
    return false;

  DefId drop_id = drop_lang_item.value ();

  auto candidates = Resolver::TypeBoundsProbe::Probe (ty);
  for (auto &candidate : candidates)
    {
      Resolver::TraitReference *trait_ref = candidate.first;
      if (trait_ref != nullptr && trait_ref->get_defid () == drop_id)
	return true;
    }

  return false;
}

bool
CompileDrop::type_needs_drop (TyTy::BaseType *ty)
{
  ty = ty->destructure ();
  if (type_has_drop_impl (ty))
    return true;

  if (auto adt = ty->try_as<TyTy::ADTType> ())
    {
      // the fields of a union or a ManuallyDrop are never dropped
      auto manually_drop
	= ctx->get_mappings ().lookup_lang_item (LangItem::Kind::MANUALLY_DROP);
      if (adt->is_union () || manually_drop == adt->get_id ())
	return false;

      for (auto variant : adt->get_variants ())
	for (auto field : variant->get_fields ())
	  if (type_needs_drop (field->get_field_type ()))
	    return true;
    }
  else if (auto tuple = ty->try_as<TyTy::TupleType> ())
    {
      for (size_t i = 0; i < tuple->num_fields (); i++)
	if (type_needs_drop (tuple->get_field (i)))
	  return true;
    }
  else if (auto array = ty->try_as<TyTy::ArrayType> ())
    return type_needs_drop (array->get_element_type ());

  return false;
}

// Drop the value at PLACE like rustc's drop glue: run its own Drop impl, then
// drop what it contains in declaration order.  NULL_TREE if nothing to do.
tree
CompileDrop::compile_drop_glue (tree place, TyTy::BaseType *ty,
				location_t locus)
{
  ty = ty->destructure ();
  if (!type_needs_drop (ty))
    return NULL_TREE;

  std::vector<tree> stmts;
  if (type_has_drop_impl (ty))
    {
      tree call = compile_drop_call (place, ty, locus);
      if (call != NULL_TREE)
	stmts.push_back (convert_to_void (call, ICV_STATEMENT));
    }

  auto drop_fields = [&] (tree record, TyTy::VariantDef &variant) {
    std::vector<tree> drops;
    for (size_t i = 0; i < variant.num_fields (); i++)
      {
	tree field = Backend::struct_field_expression (record, i, locus);
	tree drop = compile_drop_glue (
	  field, variant.get_field_at_index (i)->get_field_type (), locus);
	if (drop != NULL_TREE)
	  drops.push_back (drop);
      }
    return drops;
  };

  if (auto adt = ty->try_as<TyTy::ADTType> ())
    {
      if (adt->is_enum ())
	{
	  // an enum is { discriminant, union of variants }, so only drop the
	  // fields of the variant that is set
	  tree discriminant
	    = Backend::struct_field_expression (place, 0, locus);
	  tree payload = Backend::struct_field_expression (place, 1, locus);
	  tree chain = NULL_TREE;
	  for (size_t v = adt->get_variants ().size (); v-- > 0;)
	    {
	      TyTy::VariantDef *variant = adt->get_variants ().at (v);
	      auto drops = drop_fields (
		Backend::struct_field_expression (payload, v, locus), *variant);
	      if (drops.empty ())
		continue;

	      tree value
		= CompileExpr::Compile (variant->get_discriminant (), ctx);
	      tree is_variant
		= Backend::comparison_expression (ComparisonOperator::EQUAL,
						  discriminant, value, locus);
	      chain = Backend::if_statement (ctx->peek_fn ().fndecl, is_variant,
					     Backend::statement_list (drops),
					     chain, locus);
	    }
	  if (chain != NULL_TREE)
	    stmts.push_back (chain);
	}
      else if (!adt->is_union ())
	{
	  auto drops = drop_fields (place, *adt->get_variants ().at (0));
	  stmts.insert (stmts.end (), drops.begin (), drops.end ());
	}
    }
  else if (auto tuple = ty->try_as<TyTy::TupleType> ())
    {
      for (size_t i = 0; i < tuple->num_fields (); i++)
	{
	  tree drop
	    = compile_drop_glue (Backend::struct_field_expression (place, i,
								   locus),
				 tuple->get_field (i), locus);
	  if (drop != NULL_TREE)
	    stmts.push_back (drop);
	}
    }
  else if (auto array = ty->try_as<TyTy::ArrayType> ())
    {
      // for (i = 0; i < len; i++) drop (place[i])
      tree length
	= array_type_nelts_top (TyTyResolveCompile::compile (ctx, array));
      tree index_decl = NULL_TREE;
      Bvariable *index
	= Backend::temporary_variable (ctx->peek_fn ().fndecl, NULL_TREE,
				       sizetype, size_zero_node, false, locus,
				       &index_decl);
      tree index_expr = index->get_tree (locus);
      tree at_end = fold_build2_loc (locus, GE_EXPR, boolean_type_node,
				     index_expr, length);
      tree element = Backend::array_index_expression (place, index_expr, locus);
      tree next = Backend::assignment_statement (
	index_expr,
	fold_build2_loc (locus, PLUS_EXPR, sizetype, index_expr, size_one_node),
	locus);
      tree body = Backend::statement_list (
	{Backend::exit_expression (at_end, locus),
	 compile_drop_glue (element, array->get_element_type (), locus), next});
      stmts.push_back (index_decl);
      stmts.push_back (Backend::loop_expression (body, locus));
    }

  if (stmts.empty ())
    return NULL_TREE;

  return Backend::statement_list (stmts);
}

tree
CompileDrop::compile_drop_in_place (Bvariable *to_drop,
				    TyTy::BaseType *pointer_ty,
				    location_t locus)
{
  auto pointer = pointer_ty->destructure ()->try_as<TyTy::PointerType> ();
  rust_assert (pointer != nullptr);
  TyTy::BaseType *pointee = pointer->get_base ()->destructure ();

  // these need the length or vtable from the fat pointer
  bool is_dyn = pointee->get_kind () == TyTy::TypeKind::DYNAMIC;
  bool is_slice
    = pointee->get_kind () == TyTy::TypeKind::SLICE
      && type_needs_drop (pointee->as<TyTy::SliceType> ()->get_element_type ());
  if (is_dyn)
    {
      rust_sorry_at (
	locus, "%<drop_in_place%> on a trait object is not supported yet");
      return NULL_TREE;
    }
  if (is_slice)
    {
      rust_sorry_at (locus,
		     "%<drop_in_place%> on a slice is not supported yet");
      return NULL_TREE;
    }

  tree place = build_fold_indirect_ref_loc (locus, to_drop->get_tree (locus));
  return compile_drop_glue (place, pointee, locus);
}

// Find the Drop trait, look for the drop method, and build the function call.
tree
CompileDrop::compile_drop_call (tree place, TyTy::BaseType *ty,
				location_t locus)
{
  auto drop_lang = ctx->get_mappings ().lookup_lang_item (LangItem::Kind::DROP);
  if (!drop_lang.has_value ())
    return NULL_TREE;

  Resolver::TraitReference *drop_ref = nullptr;
  bool ok
    = ctx->get_tyctx ()->lookup_trait_reference (drop_lang.value (), &drop_ref);
  if (!ok)
    return NULL_TREE;

  HIR::PathIdentSegment segment ("drop");
  auto candidates
    = Resolver::PathProbeImplTrait::Probe (ty->get_root (), segment, drop_ref);

  rust_assert (candidates.size () == 1);

  auto &candidate = *candidates.begin ();
  rust_assert (candidate.is_impl_candidate ());
  rust_assert (candidate.ty->get_kind () == TyTy::TypeKind::FNDEF);

  auto *fn_type = static_cast<TyTy::FnType *> (candidate.ty);
  tree fn_addr
    = CompileInherentImplItem::Compile (candidate.item.impl.impl_item, ctx,
					fn_type, locus);

  tree place_addr = HIRCompileBase::address_expression (place, locus);

  return Backend::call_expression (fn_addr, {place_addr}, nullptr, locus);
}

tree
CompileDrop::build_current_scope_drop_cleanup ()
{
  std::vector<tree> drop_stmts;

  DropBuilder drop_builder (*ctx);
  auto drop_candidates = drop_builder.peek_block_drop_candidates ();

  for (auto it = drop_candidates.rbegin (); it != drop_candidates.rend (); ++it)
    {
      if (BIR::DropAnalysis::get ().is_definitely_dead (it->hirid))
	continue;

      TyTy::BaseType *ty = nullptr;
      Bvariable *var = nullptr;

      bool ok = ctx->get_tyctx ()->lookup_type (it->hirid, &ty);
      rust_assert (ok);

      ok = ctx->lookup_var_decl (it->hirid, &var);
      rust_assert (ok);

      tree drop_call
	= compile_drop_call (Backend::var_expression (var, it->locus), ty,
			     it->locus);
      if (drop_call != NULL_TREE)
	{
	  tree drop_stmt = convert_to_void (drop_call, ICV_STATEMENT);
	  Bvariable *flag = nullptr;
	  if (ctx->lookup_drop_flag (it->hirid, &flag))
	    {
	      tree condition = Backend::var_expression (flag, it->locus);
	      tree clear = drop_builder.drop_flag_assignment (it->hirid, false,
							      it->locus);
	      tree guarded_drop = Backend::statement_list ({clear, drop_stmt});
	      drop_stmt
		= Backend::if_statement (ctx->peek_fn ().fndecl, condition,
					 guarded_drop, NULL_TREE, it->locus);
	    }
	  drop_stmts.push_back (drop_stmt);
	}
    }

  if (drop_stmts.empty ())
    return NULL_TREE;

  return Backend::statement_list (drop_stmts);
}

} // namespace Compile
} // namespace Rust
