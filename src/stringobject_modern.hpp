/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file represents a modern C++26 implementation of the string object
type, replacing the original C struct-based implementation.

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

#pragma once

#include "object_modern.hpp"
#include "objimpl_modern.hpp"
#include <string>
#include <string_view>
#include <format>
#include <algorithm>
#include <cctype>

namespace python {
namespace interpreter {

/*
 * String Interning Pool
 * 
 * Python interning of strings ensures that identical string literals
 * refer to the same object in memory. This modern version uses a
 * thread-safe unordered_map to track interned strings.
 */
class StringInternPool {
private:
  std::unordered_map<std::string, PyPtr<PyString>> pool_;
  mutable std::shared_mutex pool_mutex_;
  
public:
  /*
   * Intern a string - return existing or create new
   */
  [[nodiscard]] PyPtr<PyString> intern(std::string_view str) {
    {
      std::shared_lock<std::shared_mutex> lock(pool_mutex_);
      auto it = pool_.find(std::string(str));
      if (it != pool_.end()) {
        return it->second;
      }
    }
    
    std::unique_lock<std::shared_mutex> lock(pool_mutex_);
    auto it = pool_.find(std::string(str));
    if (it != pool_.end()) {
      return it->second;
    }
    
    auto new_str = make_python_object<PyString>(str);
    pool_[std::string(str)] = new_str;
    return new_str;
  }
  
  /*
   * Get singleton instance
   */
  static StringInternPool& instance() noexcept {
    static StringInternPool pool;
    return pool;
  }
  
  /*
   * Clear the pool (rarely used, mainly for cleanup)
   */
  void clear() noexcept {
    std::unique_lock<std::shared_mutex> lock(pool_mutex_);
    pool_.clear();
  }
};

/*
 * PyString - Represents Python str type
 * 
 * C++26 modernization of stringobject from the original CPython interpreter.
 * Key improvements:
 * - Uses std::string internally instead of char[]
 * - Automatic memory management (no manual malloc/free)
 * - Thread-safe string interning
 * - Unicode-ready (can extend for multi-byte)
 */
class PyString final : public PyVarObject {
private:
  std::string value_;
  
public:
  /*
   * Constructor from string_view
   */
  explicit PyString(std::string_view str = "") : value_(str) {}
  
  /*
   * Constructor from std::string
   */
  explicit PyString(const std::string& str) : value_(str) {}
  
  /*
   * Move constructor
   */
  explicit PyString(std::string&& str) : value_(std::move(str)) {}
  
  /*
   * Destructor
   */
  ~PyString() noexcept override = default;
  
  /*
   * Type identification
   */
  [[nodiscard]] std::string_view type_name() const noexcept override {
    return "str";
  }
  
  [[nodiscard]] int type_id() const noexcept override {
    return PyType::STRING;
  }
  
  /*
   * String representation (with quotes)
   */
  [[nodiscard]] std::string repr() const override {
    // Python repr shows quotes and escapes special characters
    return std::format("'{}'", value_);
  }
  
  /*
   * String conversion (without quotes)
   */
  [[nodiscard]] std::string str() const override {
    return value_;
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    if (flags & PRINT_RAW) {
      os << value_;
    } else {
      os << "'" << value_ << "'";
    }
  }
  
  /*
   * Comparison operations
   */
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    try {
      auto& other_str = dynamic_cast<const PyString&>(other);
      int cmp = value_.compare(other_str.value_);
      return (cmp < 0) ? -1 : (cmp > 0) ? 1 : 0;
    } catch (const std::bad_cast&) {
      return 1;
    }
  }
  
  [[nodiscard]] bool equals(const PyObject& other) const noexcept override {
    try {
      auto& other_str = dynamic_cast<const PyString&>(other);
      return value_ == other_str.value_;
    } catch (const std::bad_cast&) {
      return false;
    }
  }
  
  /*
   * Value accessor and size
   */
  [[nodiscard]] std::string_view value() const noexcept { 
    return value_; 
  }
  
  [[nodiscard]] size_t size() const noexcept override { 
    return value_.size(); 
  }
  
  [[nodiscard]] bool is_empty() const noexcept { 
    return value_.empty(); 
  }
  
  /*
   * Factory function
   */
  static PyPtr<PyString> create(std::string_view str) {
    return make_python_object<PyString>(str);
  }
  
  /*
   * Factory for interned strings
   */
  static PyPtr<PyString> intern(std::string_view str) {
    return StringInternPool::instance().intern(str);
  }
  
  /*
   * String concatenation
   */
  [[nodiscard]] PyPtr<PyObject> concat(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot concatenate None");
    
    auto* other_str = dynamic_cast<const PyString*>(other.get());
    if (!other_str) {
      throw TypeError(std::format(
        "can only concatenate str (not \"{}\") to str",
        other->type_name()));
    }
    
    return create(std::string(value_) + std::string(other_str->value_));
  }
  
  /*
   * String repetition
   */
  [[nodiscard]] PyPtr<PyObject> repeat(long count) const {
    if (count <= 0) return create("");
    
    std::string result;
    result.reserve(value_.size() * count);
    for (long i = 0; i < count; ++i) {
      result.append(value_);
    }
    return create(result);
  }
  
  /*
   * Character access by index
   */
  [[nodiscard]] PyPtr<PyObject> item(long index) const {
    // Normalize negative indices
    if (index < 0) {
      index = static_cast<long>(value_.size()) + index;
    }
    
    if (index < 0 || index >= static_cast<long>(value_.size())) {
      throw IndexError("string index out of range");
    }
    
    return create(std::string(1, value_[index]));
  }
  
  /*
   * String slicing
   */
  [[nodiscard]] PyPtr<PyObject> slice(long start, long end) const {
    size_t size = value_.size();
    
    // Normalize start
    if (start < 0) start = std::max(0L, static_cast<long>(size) + start);
    if (start > static_cast<long>(size)) start = size;
    if (start < 0) start = 0;
    
    // Normalize end
    if (end < 0) end = std::max(0L, static_cast<long>(size) + end);
    if (end > static_cast<long>(size)) end = size;
    if (end < 0) end = 0;
    
    // Ensure start <= end
    if (start > end) start = end;
    
    return create(value_.substr(start, end - start));
  }
  
  /*
   * String length
   */
  [[nodiscard]] long length() const noexcept {
    return static_cast<long>(value_.size());
  }
  
  /*
   * Find substring
   * Returns index or -1 if not found
   */
  [[nodiscard]] long find(std::string_view substr, 
                          long start = 0, 
                          long end = -1) const noexcept {
    if (end == -1) end = value_.size();
    if (end < start) return -1;
    if (start < 0) start = 0;
    if (static_cast<size_t>(end) > value_.size()) end = value_.size();
    
    size_t pos = value_.find(substr, start);
    if (pos == std::string::npos || pos >= static_cast<size_t>(end)) {
      return -1;
    }
    return static_cast<long>(pos);
  }
  
  /*
   * Find substring (reverse)
   * Returns index or -1 if not found
   */
  [[nodiscard]] long rfind(std::string_view substr,
                           long start = -1,
                           long end = -1) const noexcept {
    if (start == -1) start = value_.size();
    if (end == -1) end = 0;
    if (end > start) return -1;
    
    size_t pos = value_.rfind(substr, start);
    if (pos == std::string::npos || static_cast<long>(pos) < end) {
      return -1;
    }
    return static_cast<long>(pos);
  }
  
  /*
   * Check if string starts with prefix
   */
  [[nodiscard]] bool starts_with(std::string_view prefix) const noexcept {
    return value_.compare(0, prefix.size(), prefix) == 0;
  }
  
  /*
   * Check if string ends with suffix
   */
  [[nodiscard]] bool ends_with(std::string_view suffix) const noexcept {
    if (suffix.size() > value_.size()) return false;
    return value_.compare(value_.size() - suffix.size(), 
                          suffix.size(), suffix) == 0;
  }
  
  /*
   * Convert to uppercase
   */
  [[nodiscard]] PyPtr<PyObject> upper() const {
    std::string result = value_;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    return create(result);
  }
  
  /*
   * Convert to lowercase
   */
  [[nodiscard]] PyPtr<PyObject> lower() const {
    std::string result = value_;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return create(result);
  }
  
  /*
   * Strip whitespace from both ends
   */
  [[nodiscard]] PyPtr<PyObject> strip() const {
    auto start = value_.find_first_not_of(" \t\n\r\f\v");
    if (start == std::string::npos) return create("");
    
    auto end = value_.find_last_not_of(" \t\n\r\f\v");
    return create(value_.substr(start, end - start + 1));
  }
  
  /*
   * Check if all characters are alphanumeric
   */
  [[nodiscard]] bool is_alnum() const noexcept {
    return !value_.empty() &&
           std::all_of(value_.begin(), value_.end(),
                       [](unsigned char c) { return std::isalnum(c); });
  }
  
  /*
   * Check if all characters are alphabetic
   */
  [[nodiscard]] bool is_alpha() const noexcept {
    return !value_.empty() &&
           std::all_of(value_.begin(), value_.end(),
                       [](unsigned char c) { return std::isalpha(c); });
  }
  
  /*
   * Check if all characters are digits
   */
  [[nodiscard]] bool is_digit() const noexcept {
    return !value_.empty() &&
           std::all_of(value_.begin(), value_.end(),
                       [](unsigned char c) { return std::isdigit(c); });
  }
  
  /*
   * Check if all characters are spaces
   */
  [[nodiscard]] bool is_space() const noexcept {
    return !value_.empty() &&
           std::all_of(value_.begin(), value_.end(),
                       [](unsigned char c) { return std::isspace(c); });
  }
};

} // namespace interpreter
} // namespace python
