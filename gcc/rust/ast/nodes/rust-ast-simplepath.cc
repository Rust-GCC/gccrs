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

#include "rust-ast-simplepath.h"

namespace Rust {
namespace AST {

SimplePathSegment::SimplePathSegment (std::string segment_name,
				      location_t locus)
  : segment_name (std::move (segment_name)), locus (locus),
    node_id (Analysis::Mappings::get ().get_next_node_id ())
{}

bool
SimplePathSegment::is_error () const
{
  return segment_name.empty ();
}

SimplePathSegment
SimplePathSegment::create_error ()
{
  return SimplePathSegment (std::string (""), UNDEF_LOCATION);
}

std::string
SimplePathSegment::as_string () const
{
  return segment_name;
}

const std::string &
SimplePathSegment::get_segment_name () const
{
  return segment_name;
}

bool
SimplePathSegment::is_super_path_seg () const
{
  return as_string () == Values::Keywords::SUPER;
}
bool
SimplePathSegment::is_crate_path_seg () const
{
  return as_string () == Values::Keywords::CRATE;
}
bool
SimplePathSegment::is_lower_self_seg () const
{
  return as_string () == Values::Keywords::SELF;
}
bool
SimplePathSegment::is_big_self () const
{
  return as_string () == Values::Keywords::SELF_ALIAS;
}

SimplePath::SimplePath (std::vector<SimplePathSegment> path_segments,
			bool has_opening_scope_resolution, location_t locus)
  : RawPath (std::move (path_segments), has_opening_scope_resolution),
    locus (locus), node_id (Analysis::Mappings::get ().get_next_node_id ())
{}

SimplePath::SimplePath (Identifier ident)
  : RawPath ({SimplePathSegment (ident.as_string (), ident.get_locus ())},
	     false),
    locus (ident.get_locus ()),
    node_id (Analysis::Mappings::get ().get_next_node_id ())
{}

SimplePath
SimplePath::create_empty ()
{
  return SimplePath (std::vector<SimplePathSegment> ());
}

const std::string
SimplePath::as_string () const
{
  std::string path;
  if (opening_scope_resolution)
    path = "::";

  // crappy hack because doing proper for loop would be more code
  bool first_time = true;
  for (const auto &segment : segments)
    {
      if (first_time)
	{
	  path += segment.as_string ();
	  first_time = false;
	}
      else
	{
	  path += "::" + segment.as_string ();
	}

      // DEBUG: remove later. Checks for path error.
      if (segment.is_error ())
	{
	  rust_debug ("segment in path is error - this should've been filtered "
		      "out. first segment "
		      "was '%s'",
		      segments.at (0).as_string ().c_str ());
	}
    }

  return path;
}

bool
SimplePath::operator== (const std::string &rhs) const
{
  return !opening_scope_resolution && segments.size () == 1
	 && segments[0].as_string () == rhs;
}

SimplePath
SimplePath::from_str (std::string str, location_t locus)
{
  std::vector<AST::SimplePathSegment> single_segments
    = {AST::SimplePathSegment (std::move (str), locus)};
  return SimplePath (std::move (single_segments), false, locus);
}

} // namespace AST
} // namespace Rust
