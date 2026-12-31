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

#include "rust-hir-expr.h"
#include "rust-hir-type-check-type.h"
#include "rust-hir-type-check-expr.h"
#include "rust-hir-type-check-enumitem.h"
#include "rust-rib.h"
#include "rust-type-util.h"
#include "rust-finalized-name-resolution-context.h"
#include "rust-compile-base.h"
#include "rust-constexpr.h"

namespace Rust {
namespace Resolver {

TyTy::VariantDef *
TypeCheckEnumItem::Resolve (HIR::EnumItem &item, DiscriminantState &state)
{
  TypeCheckEnumItem resolver (state);
  switch (item.get_enum_item_kind ())
    {
    case HIR::EnumItem::EnumItemKind::Named:
      resolver.visit (static_cast<HIR::EnumItem &> (item));
      break;

    case HIR::EnumItem::EnumItemKind::Tuple:
      resolver.visit (static_cast<HIR::EnumItemTuple &> (item));
      break;

    case HIR::EnumItem::EnumItemKind::Struct:
      resolver.visit (static_cast<HIR::EnumItemStruct &> (item));
      break;
    }
  return resolver.variant;
}

TypeCheckEnumItem::TypeCheckEnumItem (DiscriminantState &state)
  : TypeCheckBase (), variant (nullptr), state (state)
{}

void
TypeCheckEnumItem::visit (HIR::EnumItem &item)
{
  auto discim_expr = discriminant_of (item);
  if (discim_expr == nullptr)
    return;

  auto &nr_ctx = Resolver2_0::FinalizedNameResolutionContext::get ();

  CanonicalPath canonical_path
    = nr_ctx.to_canonical_path (item.get_mappings ().get_nodeid (),
				Resolver2_0::Namespace::Types);

  RustIdent ident{canonical_path, item.get_locus ()};
  variant = new TyTy::VariantDef (item.get_mappings ().get_hirid (),
				  item.get_mappings ().get_defid (),
				  item.get_identifier ().as_string (), ident,
				  std::move (discim_expr));
}

void
TypeCheckEnumItem::visit (HIR::EnumItemTuple &item)
{
  auto discim_expr = discriminant_of (item);
  if (discim_expr == nullptr)
    return;

  std::vector<TyTy::StructFieldType *> fields;
  size_t idx = 0;
  for (auto &field : item.get_tuple_fields ())
    {
      TyTy::BaseType *field_type
	= TypeCheckType::Resolve (field.get_field_type ());
      TyTy::StructFieldType *ty_field
	= new TyTy::StructFieldType (field.get_mappings ().get_hirid (),
				     std::to_string (idx), field_type,
				     field.get_locus ());
      fields.push_back (ty_field);
      context->insert_type (field.get_mappings (), ty_field->get_field_type ());
      idx++;
    }

  auto &nr_ctx = Resolver2_0::FinalizedNameResolutionContext::get ();

  CanonicalPath canonical_path
    = nr_ctx.to_canonical_path (item.get_mappings ().get_nodeid (),
				Resolver2_0::Namespace::Types);

  RustIdent ident{canonical_path, item.get_locus ()};
  variant = new TyTy::VariantDef (item.get_mappings ().get_hirid (),
				  item.get_mappings ().get_defid (),
				  item.get_identifier ().as_string (), ident,
				  TyTy::VariantDef::VariantType::TUPLE,
				  std::move (discim_expr), fields);
}

void
TypeCheckEnumItem::visit (HIR::EnumItemStruct &item)
{
  auto discim_expr = discriminant_of (item);
  if (discim_expr == nullptr)
    return;

  std::vector<TyTy::StructFieldType *> fields;
  for (auto &field : item.get_struct_fields ())
    {
      TyTy::BaseType *field_type
	= TypeCheckType::Resolve (field.get_field_type ());
      TyTy::StructFieldType *ty_field
	= new TyTy::StructFieldType (field.get_mappings ().get_hirid (),
				     field.get_field_name ().as_string (),
				     field_type, field.get_locus ());
      fields.push_back (ty_field);
      context->insert_type (field.get_mappings (), ty_field->get_field_type ());
    }

  auto &nr_ctx = Resolver2_0::FinalizedNameResolutionContext::get ();

  CanonicalPath canonical_path
    = nr_ctx.to_canonical_path (item.get_mappings ().get_nodeid (),
				Resolver2_0::Namespace::Types);

  RustIdent ident{canonical_path, item.get_locus ()};
  variant = new TyTy::VariantDef (item.get_mappings ().get_hirid (),
				  item.get_mappings ().get_defid (),
				  item.get_identifier ().as_string (), ident,
				  TyTy::VariantDef::VariantType::STRUCT,
				  std::move (discim_expr), fields);
}

std::unique_ptr<HIR::Expr>
TypeCheckEnumItem::discriminant_of (HIR::EnumItem &item)
{
  rust_assert (state.repr_type != nullptr);

  std::unique_ptr<HIR::Expr> discim_expr;
  if (item.has_discriminant ())
    {
      auto &discriminant = item.get_discriminant ();
      auto discriminant_type = TypeCheckExpr::Resolve (discriminant);
      if (discriminant_type->get_kind () == TyTy::TypeKind::ERROR)
	return nullptr;

      auto unified_ty = unify_site (item.get_mappings ().get_hirid (),
				    TyTy::TyWithLocation (state.repr_type),
				    TyTy::TyWithLocation (discriminant_type),
				    item.get_locus ());

      if (unified_ty->is<TyTy::ErrorType> ())
	return nullptr;

      context->insert_type (discriminant.get_mappings (), unified_ty);

      tree discriminant_value
	= Compile::HIRCompileBase::query_compile_const_expr (
	  Compile::Context::get (), unified_ty, discriminant);
      tree folded_discriminant_expr = Compile::fold_expr (discriminant_value);

      if (error_operand_p (folded_discriminant_expr)
	  || TREE_CODE (folded_discriminant_expr) != INTEGER_CST)
	return nullptr;

      discim_expr = discriminant.clone_expr ();

      state.last_discriminant
	= wide_int::from (wi::to_wide (folded_discriminant_expr),
			  TYPE_PRECISION (state.repr_tree),
			  TYPE_SIGN (state.repr_tree));

      state.uninit_discriminant = false;
    }
  else
    {
      if (state.uninit_discriminant)
	{
	  state.last_discriminant = wi::zero (TYPE_PRECISION (state.repr_tree));
	  state.uninit_discriminant = false;
	}
      else
	{
	  auto repr_max = wi::to_wide (TYPE_MAX_VALUE (state.repr_tree));
	  if (state.last_discriminant == repr_max)
	    {
	      rust_error_at (item.get_locus (), ErrorCode::E0370,
			     "enum discriminant overflowed");

	      tree repr_min = TYPE_MIN_VALUE (state.repr_tree);
	      char min_buf[WIDE_INT_PRINT_BUFFER_SIZE];
	      print_dec (wi::to_wide (repr_min), min_buf,
			 TYPE_SIGN (state.repr_tree));

	      rust_inform (
		item.get_locus (),
		"explicitly set %<%s = %s%> if that is desired outcome",
		item.get_identifier ().as_string ().c_str (), min_buf);

	      return nullptr;
	    }
	  state.last_discriminant
	    = wi::add (state.last_discriminant,
		       wi::one (state.last_discriminant.get_precision ()));
	}

      Analysis::NodeMapping mapping (item.get_mappings ().get_crate_num (),
				     item.get_mappings ().get_nodeid (),
				     mappings.get_next_hir_id (
				       item.get_mappings ().get_crate_num ()),
				     item.get_mappings ().get_local_defid ());

      char wi_buf[WIDE_INT_PRINT_BUFFER_SIZE];
      print_dec (state.last_discriminant, wi_buf, TYPE_SIGN (state.repr_tree));

      discim_expr = std::make_unique<HIR::LiteralExpr> (
	HIR::LiteralExpr (mapping, wi_buf, HIR::Literal::LitType::INT,
			  as_coretype (state.repr_type), item.get_locus (),
			  {}));

      context->insert_type (mapping, state.repr_type);
    }

  auto exist = false;
  for (auto &pair : state.discriminant_values)
    {
      if (pair.first == state.last_discriminant)
	{
	  char wi_buf[WIDE_INT_PRINT_BUFFER_SIZE];
	  print_dec (state.last_discriminant, wi_buf,
		     TYPE_SIGN (state.repr_tree));

	  rust_error_at (discim_expr->get_locus (), ErrorCode::E0081,
			 "discriminant value %<%s%> already exists", wi_buf);
	  rust_inform (pair.second, "first use of %<%s%>", wi_buf);

	  exist = true;
	  break;
	}
    }
  if (!exist)
    state.discriminant_values.push_back (
      std::make_pair (state.last_discriminant, discim_expr->get_locus ()));

  return discim_expr;
}

PrimitiveCoreType
TypeCheckEnumItem::as_coretype (TyTy::BaseType *ty)
{
  if (ty->is<TyTy::ISizeType> ())
    return PrimitiveCoreType::CORETYPE_ISIZE;
  else if (ty->is<TyTy::USizeType> ())
    return PrimitiveCoreType::CORETYPE_USIZE;
  else if (auto int_ty = ty->try_as<TyTy::IntType> ())
    {
      switch (int_ty->get_int_kind ())
	{
	case TyTy::IntType::IntKind::I128:
	  return PrimitiveCoreType::CORETYPE_I128;
	case TyTy::IntType::IntKind::I64:
	  return PrimitiveCoreType::CORETYPE_I64;
	case TyTy::IntType::IntKind::I32:
	  return PrimitiveCoreType::CORETYPE_I32;
	case TyTy::IntType::IntKind::I16:
	  return PrimitiveCoreType::CORETYPE_I16;
	case TyTy::IntType::IntKind::I8:
	  return PrimitiveCoreType::CORETYPE_I8;
	}
    }
  else if (auto uint_ty = ty->try_as<TyTy::UintType> ())
    {
      switch (uint_ty->get_uint_kind ())
	{
	case TyTy::UintType::UintKind::U128:
	  return PrimitiveCoreType::CORETYPE_U128;
	case TyTy::UintType::UintKind::U64:
	  return PrimitiveCoreType::CORETYPE_U64;
	case TyTy::UintType::UintKind::U32:
	  return PrimitiveCoreType::CORETYPE_U32;
	case TyTy::UintType::UintKind::U16:
	  return PrimitiveCoreType::CORETYPE_U16;
	case TyTy::UintType::UintKind::U8:
	  return PrimitiveCoreType::CORETYPE_U8;
	}
    }

  rust_unreachable ();
}

} // namespace Resolver
} // namespace Rust
