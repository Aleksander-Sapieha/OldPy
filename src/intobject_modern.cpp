/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file contains the implementation of the modernized integer object.
See intobject_modern.hpp for the class definition and detailed comments.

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

#include "intobject_modern.hpp"
#include <iostream>

namespace python {
namespace interpreter {

// Instantiate static members if needed
// All methods are inline or header-only for optimal performance

/*
 * Note: Most functionality is in the header as inline methods for
 * the following reasons:
 * 1. Small, simple operations benefit from inlining
 * 2. Template instantiation requires definitions in header
 * 3. Modern C++ allows header-only libraries
 * 4. Compiler can optimize better with visibility into implementation
 * 
 * Performance-critical functions like arithmetic operations should be
 * inlined, while complex functionality could be moved here if needed.
 */

} // namespace interpreter
} // namespace python

// Compile-time check that PyInteger is properly sized
static_assert(std::is_move_constructible_v<
  python::interpreter::PyInteger>,
  "PyInteger must be move constructible");

static_assert(std::is_destructible_v<
  python::interpreter::PyInteger>,
  "PyInteger must be destructible");
