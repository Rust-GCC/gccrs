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

#ifndef RUST_AST_SIMPLEPATH_H
#define RUST_AST_SIMPLEPATH_H

#include "rust-raw-path.h"
#include "rust-mapping-common.h"
#include "rust-hir-map.h"
#include "rust-keyword-values.h"
#include "rust-ast-identifier.h"

namespace Rust {
namespace AST {

/* TODO: move applicable stuff into here or just don't include it because
 * nothing uses it A segment of a path (maybe) */
class PathSegment
{
public:
  virtual ~PathSegment () {}

  virtual std::string as_string () const = 0;

  // TODO: add visitor here?
};

// A segment of a simple path without generic or type arguments
class SimplePathSegment : public PathSegment
{
  std::string segment_name;
  location_t locus;
  NodeId node_id;

  // only allow identifiers, "super", "self", "crate", or "$crate"
public:
  // TODO: put checks in constructor to enforce this rule?
  SimplePathSegment (std::string segment_name, location_t locus);

  /* Returns whether simple path segment is in an invalid state (currently, if
   * empty). */
  bool is_error () const;

  // Creates an error SimplePathSegment
  static SimplePathSegment create_error ();

  std::string as_string () const override;

  location_t get_locus () const { return locus; }
  NodeId get_node_id () const { return node_id; }
  const std::string &get_segment_name () const;
  bool is_super_path_seg () const;
  bool is_crate_path_seg () const;
  bool is_lower_self_seg () const;
  bool is_big_self () const;
};

// A simple path without generic or type arguments
class SimplePath : public RawPath<SimplePathSegment>
{
  location_t locus;
  NodeId node_id;

public:
  explicit SimplePath (std::vector<SimplePathSegment> path_segments,
		       bool has_opening_scope_resolution = false,
		       location_t locus = UNDEF_LOCATION);

  explicit SimplePath (Identifier ident);

  // Creates an empty SimplePath.
  static SimplePath create_empty ();

  const std::string as_string () const;

  location_t get_locus () const { return locus; }
  NodeId get_node_id () const { return node_id; }

  // does this need visitor if not polymorphic? probably not

  // path-to-string comparison operator
  bool operator== (const std::string &rhs) const;

  /* Creates a single-segment SimplePath from a string. This will not check to
   * ensure that this is a valid identifier in path, so be careful. Also, this
   * will have no location data.
   * TODO have checks? */
  static SimplePath from_str (std::string str, location_t locus);
};

// path-to-string inverse comparison operator
inline bool
operator!= (const SimplePath &lhs, const std::string &rhs)
{
  return !(lhs == rhs);
}

} // namespace AST
} // namespace Rust

#endif /* ! RUST_AST_SIMPLEPATH_H */
