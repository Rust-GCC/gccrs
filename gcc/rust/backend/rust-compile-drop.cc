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
#include "rust-bir-drop-analysis.h"
#include "rust-hir-path-probe-impl-trait.h"
#include "rust-hir-trait-reference.h"
#include "rust-hir-type-bounds.h"
#include "rust-lang-item.h"
#include "rust-tyty.h"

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

// Find the Drop trait, look for the drop method, and build the function call.
tree
CompileDrop::compile_drop_call (Bvariable *var, TyTy::BaseType *ty,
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

  tree var_expr = Backend::var_expression (var, locus);
  tree var_addr = HIRCompileBase::address_expression (var_expr, locus);

  return Backend::call_expression (fn_addr, {var_addr}, nullptr, locus);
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

      tree drop_call = compile_drop_call (var, ty, it->locus);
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
