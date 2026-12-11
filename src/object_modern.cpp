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
 * object_modern.cpp
 * Implementation of core object functionality from object_modern.hpp
 */

#include "object_modern.hpp"
#include <iostream>
#include <memory>

namespace python {
namespace interpreter {

/*
 * PyType implementation
 */

std::string PyType::repr() const {
  return std::format("<type '{}'>", name_);
}

bool PyType::is_subclass_of(const PyType& other) const noexcept {
  // Check if 'this' is a subclass of 'other'
  for (auto* current = const_cast<PyType*>(this);
       current != nullptr;
       current = current->base_type_.get()) {
    if (current == &other) {
      return true;
    }
    if (current->base_type_ == nullptr) {
      break;
    }
  }
  return false;
}

bool PyType::is_instance(const PyObject& obj) const noexcept {
  // Simple implementation: check if object's type matches
  // In a full implementation, would also check base types
  return obj.type_name() == name_;
}

/*
 * PyNone implementation
 */

PyPtr<PyNone> PyNone::instance() {
  static auto none_instance = std::make_shared<PyNone>();
  return none_instance;
}

/*
 * Global None object (Python's null)
 * This replaces the old extern object NoObject pattern
 */
static PyPtr<PyNone> _none_instance = nullptr;

PyPtr<PyNone> get_none() {
  if (!_none_instance) {
    _none_instance = PyNone::instance();
  }
  return _none_instance;
}

} // namespace interpreter
} // namespace python
