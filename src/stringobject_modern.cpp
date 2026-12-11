/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file contains the implementation of the modernized string object.
See stringobject_modern.hpp for the class definition and detailed comments.

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the names of Stichting Mathematisch
Centrum or CWI not be used in advertising or publicity pertaining to
distribution of the software without specific, written prior permission.

STICHTING MATHEMATISCH CENTRUM DISCLAIMS ALL WARRANTIES WITH REGARD TO
THIS SOFTWARE, INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND
FITNESS, IN NO EVENT SHALL STICHTING MATHEMATISCH CENTRUM BE LIABLE
FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT
OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

******************************************************************/

#include "stringobject_modern.hpp"

namespace python {
namespace interpreter {

// Most functionality is in the header as inline methods
// See stringobject_modern.hpp for implementation details

} // namespace interpreter
} // namespace python

// Compile-time checks
static_assert(std::is_move_constructible_v<
  python::interpreter::PyString>,
  "PyString must be move constructible");

static_assert(std::is_destructible_v<
  python::interpreter::PyString>,
  "PyString must be destructible");
