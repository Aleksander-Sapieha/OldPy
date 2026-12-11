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
 * pgenheaders.hpp (modernized from pgenheaders.h)
 * 
 * System includes and foundational declarations for the Python interpreter.
 * This header provides C++26 compatibility and replaces obsolete C idioms.
 */

#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>
#include <memory>
#include <vector>
#include <map>
#include <optional>
#include <stdexcept>
#include <atomic>
#include <functional>
#include <format>
#include <type_traits>

// C++26 version check
#if __cplusplus < 202400L
  #warning "This code is optimized for C++26 (std=c++2c). Compile with -std=c++2c"
#endif

namespace python {
namespace interpreter {

// Forward declarations
class PyObject;
class PyType;

// Smart pointer aliases for Python objects
template<typename T>
using PythonPtr = std::shared_ptr<T>;

template<typename T>
using PyObjectPtr = std::shared_ptr<T>;

// Error types
class PythonError : public std::exception {
public:
  explicit PythonError(std::string_view msg) : message_(msg) {}
  
  [[nodiscard]] const char* what() const noexcept override {
    return message_.c_str();
  }
  
private:
  std::string message_;
};

class MemoryError : public PythonError {
public:
  MemoryError() : PythonError("MemoryError: allocation failed") {}
};

class TypeError : public PythonError {
public:
  explicit TypeError(std::string_view msg)
    : PythonError(std::format("TypeError: {}", msg)) {}
};

class ValueError : public PythonError {
public:
  explicit ValueError(std::string_view msg)
    : PythonError(std::format("ValueError: {}", msg)) {}
};

class AttributeError : public PythonError {
public:
  explicit AttributeError(std::string_view msg)
    : PythonError(std::format("AttributeError: {}", msg)) {}
};

class KeyError : public PythonError {
public:
  explicit KeyError(std::string_view msg)
    : PythonError(std::format("KeyError: {}", msg)) {}
};

class IndexError : public PythonError {
public:
  explicit IndexError(std::string_view msg)
    : PythonError(std::format("IndexError: {}", msg)) {}
};

// Fatal error handling (called from interpreter internals)
[[noreturn]] void fatal_error(std::string_view message);

// Interrupt checking (platform-specific)
bool check_for_interrupt() noexcept;

} // namespace interpreter
} // namespace python
