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
 * objimpl.hpp (modernized from objimpl.h)
 * 
 * Additional macros and utilities for implementing new object types.
 * This is designed to work with the modernized object.hpp.
 * 
 * Key replacements:
 * - NEWOBJ(type, typeobj) -> make_object<Type>(args)
 * - NEWVAROBJ(type, typeobj, n) -> make_varobj<Type>(n)
 * - Direct member access via public accessors
 */

#ifndef PY_OBJIMPL_HPP
#define PY_OBJIMPL_HPP

#include "object_modern.hpp"
#include "memory.hpp"
#include <vector>
#include <cstring>
#include <cmath>
#include <algorithm>

namespace python {
namespace interpreter {

/*
 * Container template for implementing variable-size objects
 * This replaces the old pattern of embedding arrays in structs
 * 
 * Example usage:
 *   class PyList : public VarObjectContainer<PyPtr<PyObject>> { ... };
 */
template<typename ItemType>
class VarObjectContainer : public PyVarObject {
protected:
  std::vector<ItemType, PythonObjectAllocator<ItemType>> items_;
  
public:
  virtual ~VarObjectContainer() = default;
  
  /*
   * Item access
   */
  [[nodiscard]] const ItemType& get_item(size_t index) const {
    if (index >= items_.size()) {
      throw IndexError(std::format(
        "index {} out of range [0, {})",
        index, items_.size()));
    }
    return items_[index];
  }
  
  [[nodiscard]] ItemType& get_item_mut(size_t index) {
    if (index >= items_.size()) {
      throw IndexError(std::format(
        "index {} out of range [0, {})",
        index, items_.size()));
    }
    return items_[index];
  }
  
  void set_item(size_t index, ItemType value) {
    if (index >= items_.size()) {
      throw IndexError(std::format(
        "index {} out of range [0, {})",
        index, items_.size()));
    }
    items_[index] = value;
  }
  
  [[nodiscard]] size_t size() const noexcept override {
    return items_.size();
  }
  
  [[nodiscard]] bool is_empty() const noexcept {
    return items_.empty();
  }
  
  void append(ItemType item) {
    items_.push_back(item);
  }
  
  [[nodiscard]] std::vector<ItemType, PythonObjectAllocator<ItemType>>&
  items() noexcept {
    return items_;
  }
  
  [[nodiscard]] const std::vector<ItemType, PythonObjectAllocator<ItemType>>&
  items() const noexcept {
    return items_;
  }

protected:
  VarObjectContainer() = default;
  
  explicit VarObjectContainer(size_t initial_size) {
    items_.resize(initial_size);
  }
  
  explicit VarObjectContainer(const std::vector<ItemType>& initial) {
    items_ = initial;
  }
};

/*
 * Factory helper for creating Python objects of a known type
 * Returns PyPtr with automatic memory management
 * 
 * C++26 concept-based version for type safety
 */

// Concept: T is a PyObject subclass
template<typename T>
concept PythonObjectType = std::is_base_of_v<PyObject, T>;

/*
 * Create a new Python object instance
 * Usage: auto obj = new_py_object<PyInteger>(42);
 * 
 * Note: Contracts require -fcontracts flag
 * [[pre: true]]
 * [[post: return_value != nullptr]]
 */
template<PythonObjectType T, typename... Args>
[[nodiscard]] PyPtr<T> new_py_object(Args&&... args) {
  return make_python_object<T>(std::forward<Args>(args)...);
}

/*
 * Create a variable-size Python object
 * Usage: auto list = new_py_varobj<PyList>(10);  // 10 items
 * 
 * Note: Contracts require -fcontracts flag
 * [[pre: size < 1000000]]  // Sanity check
 * [[post: return_value != nullptr && return_value->size() == size]]
 */
template<typename T>
  requires std::is_base_of_v<PyVarObject, T>
[[nodiscard]] PyPtr<T> new_py_varobj(size_t size) {
  if (size > 1000000) {
    throw ValueError("Object size too large");
  }
  auto result = make_python_object<T>(size);
  if (!result || result->size() != size) {
    throw MemoryError();
  }
  return result;
}

/*
 * String conversion helpers
 * These help convert between C++ std::string and Python strings
 */

class StringConversion {
public:
  /*
   * C string to std::string (with error checking)
   */
  [[nodiscard]] static std::string from_c_string(const char* str) {
    if (str == nullptr) {
      throw ValueError("Cannot convert null pointer to string");
    }
    return std::string(str);
  }
  
  /*
   * C string with length to std::string
   */
  [[nodiscard]] static std::string from_c_string(const char* str, size_t len) {
    if (str == nullptr && len > 0) {
      throw ValueError("Cannot convert null pointer with length > 0");
    }
    return str == nullptr ? std::string() : std::string(str, len);
  }
  
  /*
   * std::string to C string (temporary - use with caution)
   * Returns c_str() - only valid for lifetime of string
   */
  [[nodiscard]] static const char* to_c_string(const std::string& str) {
    return str.c_str();
  }
};

/*
 * Numeric conversion and operation helpers
 */

class NumericOps {
public:
  /*
   * Safe division with zero check
   */
  [[nodiscard]] static double safe_divide(double a, double b) {
    if (b == 0.0) {
      throw ValueError("division by zero");
    }
    return a / b;
  }
  
  [[nodiscard]] static long safe_divide(long a, long b) {
    if (b == 0) {
      throw ValueError("integer division or modulo by zero");
    }
    return a / b;
  }
  
  /*
   * Safe modulo with zero check
   */
  [[nodiscard]] static long safe_modulo(long a, long b) {
    if (b == 0) {
      throw ValueError("integer division or modulo by zero");
    }
    return a % b;
  }
  
  /*
   * Safe power operation
   */
  [[nodiscard]] static double safe_power(double base, double exp) {
    // Check for invalid inputs (e.g., 0**negative)
    if (base == 0.0 && exp < 0.0) {
      throw ValueError("0.0 cannot be raised to a negative power");
    }
    return std::pow(base, exp);
  }
  
  [[nodiscard]] static long safe_power(long base, long exp) {
    if (exp < 0) {
      throw ValueError("negative exponent");
    }
    if (exp == 0) return 1;
    
    long result = 1;
    for (long i = 0; i < exp; ++i) {
      // Check for overflow
      if (result > LLONG_MAX / base) {
        throw ValueError("integer overflow in power operation");
      }
      result *= base;
    }
    return result;
  }
};

/*
 * Range checking helpers
 */

class RangeCheck {
public:
  /*
   * Convert Python index (may be negative) to actual index
   * Negative indices count from end: -1 is last, -2 is second-to-last
   */
  [[nodiscard]] static int normalize_index(int idx, size_t size) {
    if (idx < 0) {
      idx += size;
    }
    if (idx < 0 || idx >= static_cast<int>(size)) {
      throw IndexError(std::format(
        "index {} out of range for sequence of length {}",
        idx, size));
    }
    return idx;
  }
  
  /*
   * Check and normalize slice indices
   * Returns pair of (start, end) indices clamped to [0, size]
   */
  [[nodiscard]] static std::pair<size_t, size_t>
  normalize_slice(int start, int end, size_t size) {
    // Handle negative indices
    if (start < 0) start = std::max(0, (int)size + start);
    if (end < 0) end = std::max(0, (int)size + end);
    
    // Clamp to valid range
    start = std::min((int)size, std::max(0, start));
    end = std::min((int)size, std::max(0, end));
    
    // Ensure start <= end
    if (start > end) start = end;
    
    return {start, end};
  }
};

/*
 * Object comparison helpers
 * Implements comparison protocol for different types
 */

class ComparisonOps {
public:
  enum class CompResult {
    Less = -1,
    Equal = 0,
    Greater = 1
  };
  
  [[nodiscard]] static CompResult to_result(int cmp) {
    if (cmp < 0) return CompResult::Less;
    if (cmp > 0) return CompResult::Greater;
    return CompResult::Equal;
  }
  
  [[nodiscard]] static int to_int(CompResult res) {
    return static_cast<int>(res);
  }
};

/*
 * Container iteration helpers
 * Simplify implementing sequence protocol
 */

template<typename Container>
class ContainerIterationHelper {
public:
  /*
   * Apply function to each item
   */
  template<typename Func>
  static void for_each(Container& container, Func f) {
    for (auto& item : container.items()) {
      f(item);
    }
  }
  
  /*
   * Find item matching predicate
   */
  template<typename Pred>
  [[nodiscard]] static std::optional<size_t>
  find_index(const Container& container, Pred predicate) {
    const auto& items = container.items();
    auto it = std::find_if(items.begin(), items.end(), predicate);
    if (it != items.end()) {
      return std::distance(items.begin(), it);
    }
    return std::nullopt;
  }
};

/*
 * Error recovery and debugging helpers
 */

class ObjectDebug {
public:
  /*
   * Get a debug description of an object
   * Safe to call on any PyObject
   */
  [[nodiscard]] static std::string describe(const PyPtr<PyObject>& obj) {
    if (!obj) {
      return "<null>";
    }
    return std::string(obj->type_name()) + " object";
  }
  
  /*
   * Check object invariants
   * Returns true if object is in valid state
   */
  [[nodiscard]] static bool check_invariants(const PyPtr<PyObject>& obj) noexcept {
    if (!obj) return false;
    if (obj->use_count() < 1) return false;
    return true;
  }
};

} // namespace interpreter
} // namespace python

#endif /* PY_OBJIMPL_HPP */
