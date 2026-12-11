/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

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

/*
 * pgenheaders_modern.cpp
 * Implementation of core functionality from pgenheaders_modern.hpp
 */

#include "pgenheaders_modern.hpp"
#include <cstdlib>
#include <cstddef>

namespace python {
namespace interpreter {

/*
 * Fatal error handler
 * This is called when an unrecoverable error occurs in the interpreter
 */
[[noreturn]] void fatal_error(std::string_view message) {
  std::cerr << "FATAL ERROR: " << message << std::endl;
  std::abort();
}

/*
 * Interrupt checking
 * Platform-specific implementation
 * This is a stub - real implementation would check signal handlers
 */
bool check_for_interrupt() noexcept {
  // Stub implementation
  // In a real interpreter, this would check for Ctrl-C or other signals
  return false;
}

} // namespace interpreter
} // namespace python
