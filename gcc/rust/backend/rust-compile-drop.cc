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

namespace {

// Compiling a generic function binds its parameters in the type context. A drop
// can need the same function again for another type while that is going on, so
// unbind them for the inner one and put them back afterwards.
class GenericParamsGuard
{
public:
  GenericParamsGuard (Resolver::TypeCheckContext &tyctx, TyTy::FnType &fn_type)
    : tyctx (tyctx)
  {
    for (auto &param : fn_type.get_substs ())
      {
	HirId ref = param.get_param_ty ()->get_ref ();
	TyTy::BaseType *type = nullptr;
	if (tyctx.lookup_type (ref, &type))
	  {
	    previous.emplace_back (ref, type);
	    tyctx.insert_implicit_type (ref, param.get_param_ty ());
	  }
      }
  }

  ~GenericParamsGuard ()
  {
    for (auto &param : previous)
      tyctx.insert_implicit_type (param.first, param.second);
  }

private:
  Resolver::TypeCheckContext &tyctx;
  std::vector<std::pair<HirId, TyTy::BaseType *>> previous;
};

// ARG with its own entry in the type context. The type of a field can keep the
// ref of the parameter it replaced, which may mean another type by now.
TyTy::BaseType *
with_own_ref (Resolver::TypeCheckContext &tyctx, TyTy::BaseType *arg)
{
  // what was inferred is only recorded in the type context
  if (arg->is<TyTy::InferType> ())
    arg = TyTy::TyVar (arg->get_ref ()).get_tyty ();

  TyTy::BaseType *copy = arg->destructure ()->clone ();
  copy->set_ref (Analysis::Mappings::get ().get_next_hir_id ());
  tyctx.insert_implicit_type (copy->get_ref (), copy);
  return copy;
}

TyTy::FnType *
substitute (TyTy::FnType &fn_type, std::vector<TyTy::SubstitutionArg> args,
	    location_t locus)
{
  TyTy::SubstitutionArgumentMappings mappings (
    std::move (args), {}, fn_type.get_substitution_arguments ().get_regions (),
    locus);
  return fn_type.handle_substitions (mappings);
}

} // namespace

CompileDrop::CompileDrop (Context *ctx) : HIRCompileBase (ctx) {}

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

static void
sorry_unsized (TyTy::BaseType *ty, location_t locus)
{
  rust_sorry_at (
    locus, "%<drop_in_place%> on the unsized type %qs is not supported yet",
    ty->get_name ().c_str ());
}

bool
CompileDrop::adt_needs_drop (TyTy::ADTType &adt)
{
  // the fields of a union or a ManuallyDrop are never dropped
  auto manually_drop
    = ctx->get_mappings ().lookup_lang_item (LangItem::Kind::MANUALLY_DROP);
  if (adt.is_union () || manually_drop == adt.get_id ())
    return false;

  if (adt.is_box ())
    return true;

  for (auto variant : adt.get_variants ())
    {
      for (auto field : variant->get_fields ())
	{
	  if (type_needs_drop (field->get_field_type ()))
	    return true;
	}
    }
  return false;
}

bool
CompileDrop::tuple_needs_drop (TyTy::TupleType &tuple)
{
  for (size_t i = 0; i < tuple.num_fields (); i++)
    {
      if (type_needs_drop (tuple.get_field (i)))
	return true;
    }
  return false;
}

// A closure captures every local in scope by reference for now, so this doesn't
// know which ones it owns.
bool
CompileDrop::closure_needs_drop (TyTy::ClosureType &closure)
{
  for (NodeId capture : closure.get_captures ())
    {
      auto hirid = ctx->get_mappings ().lookup_node_to_hir (capture);
      rust_assert (hirid.has_value ());

      TyTy::BaseType *capture_ty = nullptr;
      bool ok = ctx->get_tyctx ()->lookup_type (hirid.value (), &capture_ty);
      rust_assert (ok);

      if (type_needs_drop (capture_ty))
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

  switch (ty->get_kind ())
    {
    case TyTy::TypeKind::ADT:
      return adt_needs_drop (*ty->as<TyTy::ADTType> ());
    case TyTy::TypeKind::TUPLE:
      return tuple_needs_drop (*ty->as<TyTy::TupleType> ());
    case TyTy::TypeKind::ARRAY:
      return type_needs_drop (ty->as<TyTy::ArrayType> ()->get_element_type ());
    case TyTy::TypeKind::SLICE:
      return type_needs_drop (ty->as<TyTy::SliceType> ()->get_element_type ());
    case TyTy::TypeKind::CLOSURE:
      return closure_needs_drop (*ty->as<TyTy::ClosureType> ());
    case TyTy::TypeKind::DYNAMIC:
      // the type behind a trait object is unknown, so it may need a drop
      return true;
    default:
      return false;
    }
}

// Drop a part of a value by calling drop_in_place for its type, so there is one
// function per type like in rustc.
void
CompileDrop::add_drop (std::vector<tree> &stmts, tree place, TyTy::BaseType *ty,
		       location_t locus)
{
  ty = ty->destructure ();
  if (!type_needs_drop (ty))
    return;

  // a tuple can end in an unsized type without being behind a fat pointer
  if (ty->is_unsized ())
    {
      sorry_unsized (ty, locus);
      return;
    }

  auto &mappings = ctx->get_mappings ();
  DefId id = mappings.get_lang_item (LangItem::Kind::DROP_IN_PLACE, locus);
  HIR::Item *item = mappings.lookup_defid (id).value ();
  TyTy::BaseType *generic = nullptr;
  bool ok = ctx->get_tyctx ()->lookup_type (item->get_mappings ().get_hirid (),
					    &generic);
  rust_assert (ok);

  GenericParamsGuard guard (*ctx->get_tyctx (), *generic->as<TyTy::FnType> ());
  auto fn_type = generic->as<TyTy::FnType> ();
  fn_type = substitute (*fn_type,
			{{&fn_type->get_substs ().at (0),
			  with_own_ref (*ctx->get_tyctx (), ty)}},
			locus);

  tree fn_addr = CompileItem::compile (item, ctx, fn_type, locus);
  tree call
    = Backend::call_expression (fn_addr, {address_expression (place, locus)},
				nullptr, locus);
  stmts.push_back (convert_to_void (call, ICV_STATEMENT));
}

std::vector<tree>
CompileDrop::compile_content_drops (tree place, TyTy::BaseType *ty,
				    location_t locus)
{
  switch (ty->get_kind ())
    {
    case TyTy::TypeKind::ADT:
      {
	auto &adt = *ty->as<TyTy::ADTType> ();
	if (adt.is_union ())
	  return {};
	if (adt.get_repr_options ().repr_kind
	    == TyTy::ADTType::ReprKind::TRANSPARENT)
	  return compile_transparent_drops (place, adt, locus);
	if (adt.is_enum ())
	  return compile_enum_drops (place, adt, locus);
	return compile_variant_drops (place, *adt.get_variants ().at (0),
				      locus);
      }
    case TyTy::TypeKind::TUPLE:
      return compile_tuple_drops (place, *ty->as<TyTy::TupleType> (), locus);
    case TyTy::TypeKind::ARRAY:
      return compile_array_drops (place, *ty->as<TyTy::ArrayType> (), locus);
    default:
      return {};
    }
}

// A transparent type is compiled to its only field that isn't zero sized, so
// there is no record to access and every field is at the address of PLACE.
std::vector<tree>
CompileDrop::compile_transparent_drops (tree place, TyTy::ADTType &adt,
					location_t locus)
{
  std::vector<tree> stmts;
  for (auto field : adt.get_variants ().at (0)->get_fields ())
    {
      TyTy::BaseType *field_ty = field->get_field_type ();
      tree field_ptr_type
	= build_pointer_type (TyTyResolveCompile::compile (ctx, field_ty));
      tree field_addr = address_expression (place, locus, field_ptr_type);
      tree field_place = indirect_expression (field_addr, locus);
      add_drop (stmts, field_place, field_ty, locus);
    }
  return stmts;
}

std::vector<tree>
CompileDrop::compile_variant_drops (tree record, TyTy::VariantDef &variant,
				    location_t locus)
{
  std::vector<tree> stmts;
  for (size_t i = 0; i < variant.num_fields (); i++)
    {
      tree field = Backend::struct_field_expression (record, i, locus);
      TyTy::BaseType *field_ty
	= variant.get_field_at_index (i)->get_field_type ();
      add_drop (stmts, field, field_ty, locus);
    }
  return stmts;
}

std::vector<tree>
CompileDrop::compile_tuple_drops (tree place, TyTy::TupleType &tuple,
				  location_t locus)
{
  std::vector<tree> stmts;
  for (size_t i = 0; i < tuple.num_fields (); i++)
    {
      tree field = Backend::struct_field_expression (place, i, locus);
      add_drop (stmts, field, tuple.get_field (i), locus);
    }
  return stmts;
}

// Only the variant that is set can be dropped, so this generates:
//
// if (discriminant == A) { drop the fields of A }
// else if (discriminant == B) { drop the fields of B }
std::vector<tree>
CompileDrop::compile_enum_drops (tree place, TyTy::ADTType &adt,
				 location_t locus)
{
  // an enum is compiled to { discriminant, union of variants }
  tree discriminant = Backend::struct_field_expression (place, 0, locus);
  tree payload = Backend::struct_field_expression (place, 1, locus);

  // each if is the else branch of the previous one, so start from the last
  tree chain = NULL_TREE;
  for (size_t i = adt.get_variants ().size (); i-- > 0;)
    {
      TyTy::VariantDef &variant = *adt.get_variants ().at (i);
      tree record = Backend::struct_field_expression (payload, i, locus);
      std::vector<tree> drops = compile_variant_drops (record, variant, locus);
      if (drops.empty ())
	continue;

      tree value = compile_enum_discriminant (&variant);
      tree is_variant
	= Backend::comparison_expression (ComparisonOperator::EQUAL,
					  discriminant, value, locus);
      chain
	= Backend::if_statement (ctx->peek_fn ().fndecl, is_variant,
				 Backend::statement_list (drops), chain, locus);
    }

  // an enum with its own Drop impl may have nothing to drop in its variants
  if (chain == NULL_TREE)
    return {};

  return {chain};
}

// Generates:
//
// index = 0;
// loop { if (index >= length) break; drop place[index]; index = index + 1; }
std::vector<tree>
CompileDrop::compile_array_drops (tree place, TyTy::ArrayType &array,
				  location_t locus)
{
  tree length
    = array_type_nelts_top (TyTyResolveCompile::compile (ctx, &array));

  // index = 0
  tree index_decl = NULL_TREE;
  Bvariable *index_var
    = Backend::temporary_variable (ctx->peek_fn ().fndecl, NULL_TREE, sizetype,
				   size_zero_node, false, locus, &index_decl);
  tree index = index_var->get_tree (locus);

  // if (index >= length) break
  tree at_end
    = fold_build2_loc (locus, GE_EXPR, boolean_type_node, index, length);
  std::vector<tree> body = {Backend::exit_expression (at_end, locus)};

  // drop place[index]
  tree element = Backend::array_index_expression (place, index, locus);
  add_drop (body, element, array.get_element_type (), locus);

  // index = index + 1
  tree next
    = fold_build2_loc (locus, PLUS_EXPR, sizetype, index, size_one_node);
  body.push_back (Backend::assignment_statement (index, next, locus));

  return {index_decl,
	  Backend::loop_expression (Backend::statement_list (body), locus)};
}

// Run the type's own Drop impl, then drop what it contains in declaration
// order. This follows open_drop_for_adt in rustc:
// https://github.com/rust-lang/rust/blob/1.49.0/compiler/rustc_mir/src/util/elaborate_drops.rs#L424
void
CompileDrop::compile_drop_in_place (const std::vector<Bvariable *> &params,
				    TyTy::FnType &fn_type, location_t locus)
{
  if (params.size () != 1 || fn_type.get_num_type_params () != 1
      || !fn_type.param_at (0)
	    .get_type ()
	    ->destructure ()
	    ->is<TyTy::PointerType> ())
    {
      rust_error_at (locus, "%<drop_in_place%> must be generic over one type "
			    "and take a raw pointer to it");
      return;
    }

  auto pointer = fn_type.param_at (0)
		   .get_type ()
		   ->destructure ()
		   ->as<TyTy::PointerType> ();
  TyTy::BaseType *ty = pointer->get_base ()->destructure ();
  if (!type_needs_drop (ty))
    return;

  // this needs the length or vtable from the fat pointer
  if (ty->is_unsized ())
    {
      sorry_unsized (ty, locus);
      return;
    }

  auto adt = ty->try_as<TyTy::ADTType> ();
  if (adt != nullptr && adt->is_box ())
    {
      // the Drop impl of Box is empty, the compiler has to drop the contents
      // and free the memory
      rust_sorry_at (locus, "dropping a %<Box%> in %<drop_in_place%> is not "
			    "supported yet");
      return;
    }
  if (ty->is<TyTy::ClosureType> ())
    {
      rust_warning_at (locus, 0,
		       "values moved into a closure are not dropped by "
		       "%<drop_in_place%> yet");
      return;
    }

  tree place = indirect_expression (params[0]->get_tree (locus), locus);
  if (type_has_drop_impl (ty))
    {
      tree call = compile_drop_call (place, ty, locus);
      if (call != NULL_TREE)
	ctx->add_statement (convert_to_void (call, ICV_STATEMENT));
    }

  for (tree stmt : compile_content_drops (place, ty, locus))
    ctx->add_statement (stmt);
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
  GenericParamsGuard guard (*ctx->get_tyctx (), *fn_type);
  if (fn_type->has_substitutions_defined ())
    {
      // a Drop impl always covers the whole generic type, so each of its
      // parameters is one of the arguments of the type
      auto self = fn_type->get_self_type ()->as<TyTy::ReferenceType> ();
      auto &params = self->get_base ()->get_subst_argument_mappings ();
      auto &args = ty->get_subst_argument_mappings ();
      rust_assert (params.size () == args.size ());

      std::vector<TyTy::SubstitutionArg> mappings;
      for (auto &impl_param : fn_type->get_substs ())
	{
	  for (size_t i = 0; i < params.size (); i++)
	    {
	      auto param = params.get_mappings ().at (i).get_tyty ();
	      if (param->get_name () == impl_param.get_param_ty ()->get_name ())
		mappings.emplace_back (
		  &impl_param,
		  with_own_ref (*ctx->get_tyctx (),
				args.get_mappings ().at (i).get_tyty ()));
	    }
	}
      rust_assert (mappings.size () == fn_type->get_num_substitutions ());
      fn_type = substitute (*fn_type, std::move (mappings), locus);
    }

  tree fn_addr
    = CompileInherentImplItem::Compile (candidate.item.impl.impl_item, ctx,
					fn_type, locus);

  tree place_addr = address_expression (place, locus);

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
