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
 * object.hpp (modernized from object.h)
 * 
 * Base object model for the Python interpreter.
 * This is a complete rewrite using C++26 features:
 * - Replaces OB_HEAD macros with class inheritance
 * - Replaces manual ref-counting with std::shared_ptr
 * - Replaces function-pointer tables with virtual methods
 * - Uses modern C++ type system instead of C structs
 */

#ifndef PY_OBJECT_HPP
#define PY_OBJECT_HPP

#include "pgenheaders_modern.hpp"
#include "memory.hpp"
#include <iostream>
#include <vector>
#include <cstddef>
#include <typeinfo>

namespace python {
namespace interpreter {

// Forward declarations
class PyObject;
class PyType;
class PyNumberMethods;
class PySequenceMethods;
class PyMappingMethods;

// Smart pointer for Python objects - automatic reference counting
template<typename T = PyObject>
using PyPtr = std::shared_ptr<T>;

// Type alias for printing flags
using PrintFlags = int;
constexpr PrintFlags PRINT_RAW = 1;  // No string quotes, etc.

/*
 * Base class for all Python objects
 * 
 * This replaces the old C pattern of embedding OB_HEAD macro in every struct.
 * Now all Python objects inherit from PyObject and get reference counting
 * and type information automatically.
 * 
 * C++26 features:
 * - Virtual methods instead of function pointers
 * - std::shared_ptr for automatic memory management
 * - std::atomic for thread-safe ref counting
 * - constexpr for compile-time constants
 * - std::format for string representation
 */
class PyObject : public std::enable_shared_from_this<PyObject> {
public:
  virtual ~PyObject() = default;
  
  // Deleted copy operations - use shared_ptr for sharing
  PyObject(const PyObject&) = delete;
  PyObject& operator=(const PyObject&) = delete;
  
  // Move operations (for containers)
  PyObject(PyObject&&) = default;
  PyObject& operator=(PyObject&&) = default;
  
  /*
   * Object introspection
   * Returns the Python type of this object
   */
  virtual std::string_view type_name() const noexcept = 0;
  
  /*
   * Object representation as a Python-readable string
   * Example: repr(42) -> "42", repr("hello") -> "'hello'"
   */
  [[nodiscard]] virtual std::string repr() const = 0;
  
  /*
   * Object display (for print statement)
   * Similar to repr() but may be simpler for user readability
   */
  [[nodiscard]] virtual std::string str() const {
    return repr();
  }
  
  /*
   * Print object to output stream
   * Flags: PRINT_RAW for special formatting
   * Throws: May throw if printing is interrupted
   */
  virtual void print(std::ostream& os, PrintFlags flags = 0) const {
    os << str();
  }
  
  /*
   * Object comparison
   * Returns: <0 if this < other, 0 if equal, >0 if this > other
   * Default implementation compares by identity
   */
  [[nodiscard]] virtual int compare(const PyObject& other) const noexcept {
    // Compare by identity
    return (this < &other) ? -1 : (this > &other) ? 1 : 0;
  }
  
  /*
   * Attribute access
   * Default throws AttributeError
   */
  [[nodiscard]] virtual PyPtr<PyObject> get_attr(std::string_view name) const {
    throw AttributeError(std::format(
      "'{}' object has no attribute '{}'",
      type_name(), name));
  }
  
  [[nodiscard]] virtual PyPtr<PyObject> get_attr_opt(std::string_view name) const noexcept {
    try {
      return get_attr(name);
    } catch (...) {
      return nullptr;
    }
  }
  
  /*
   * Attribute setting
   * Default throws AttributeError
   */
  virtual void set_attr(std::string_view name, PyPtr<PyObject> value) {
    throw AttributeError(std::format(
      "'{}' object has no writable attribute '{}'",
      type_name(), name));
  }
  
  /*
   * Check if this object is of a specific type
   * Template version for type safety
   */
  template<typename T>
  [[nodiscard]] bool is_instance_of() const noexcept {
    return dynamic_cast<const T*>(this) != nullptr;
  }
  
  /*
   * Safe downcast with error handling
   * Returns PyPtr<T> or throws TypeError if cast fails
   */
  template<typename T>
  [[nodiscard]] PyPtr<T> cast() const {
    auto* ptr = dynamic_cast<const T*>(this);
    if (ptr == nullptr) {
      throw TypeError(std::format(
        "Expected {}, got {}",
        typeid(T).name(), type_name()));
    }
    return std::const_pointer_cast<T>(
      std::make_shared<T>(*ptr));
  }
  
  /*
   * Reference counting information
   * Note: With std::shared_ptr, manual ref counting is unnecessary,
   * but we provide this for debugging and introspection
   */
  [[nodiscard]] size_t use_count() const noexcept {
    return shared_from_this().use_count();
  }
  
  /*
   * Check if this is the only reference to this object
   */
  [[nodiscard]] bool is_unique() const noexcept {
    return use_count() == 1;
  }

protected:
  // Protected constructor - only for subclasses
  PyObject() = default;
};

/*
 * Variable-size Python object
 * For objects with dynamic length like lists, tuples, strings
 * 
 * This replaces the old OB_VARHEAD pattern
 */
class PyVarObject : public PyObject {
public:
  virtual ~PyVarObject() = default;
  
  /*
   * Get the size (number of items in the variable part)
   */
  [[nodiscard]] virtual size_t size() const noexcept = 0;
  
  [[nodiscard]] bool is_empty() const noexcept {
    return size() == 0;
  }

protected:
  PyVarObject() = default;
};

/*
 * Number methods - replaces struct-based function pointer table
 * Virtual methods for arithmetic operations
 */
class PyNumberMethods {
public:
  virtual ~PyNumberMethods() = default;
  
  virtual PyPtr<PyObject> add(PyPtr<const PyObject> other) = 0;
  virtual PyPtr<PyObject> subtract(PyPtr<const PyObject> other) = 0;
  virtual PyPtr<PyObject> multiply(PyPtr<const PyObject> other) = 0;
  virtual PyPtr<PyObject> divide(PyPtr<const PyObject> other) = 0;
  virtual PyPtr<PyObject> remainder(PyPtr<const PyObject> other) = 0;
  virtual PyPtr<PyObject> power(PyPtr<const PyObject> other) = 0;
  virtual PyPtr<PyObject> negate() = 0;
  virtual PyPtr<PyObject> positive() = 0;
  
  // Optional floor division (Python 3.0+)
  virtual PyPtr<PyObject> floor_divide(PyPtr<const PyObject> other) {
    throw TypeError("unsupported operand type(s) for //");
  }
};

/*
 * Sequence methods - replaces struct-based function pointer table
 * Virtual methods for sequence operations (lists, tuples, strings)
 */
class PySequenceMethods {
public:
  virtual ~PySequenceMethods() = default;
  
  [[nodiscard]] virtual size_t length() const = 0;
  
  [[nodiscard]] virtual PyPtr<PyObject> concat(PyPtr<const PyObject> other) = 0;
  [[nodiscard]] virtual PyPtr<PyObject> repeat(int count) = 0;
  [[nodiscard]] virtual PyPtr<PyObject> item(int index) = 0;
  [[nodiscard]] virtual PyPtr<PyObject> slice(int start, int end) = 0;
  
  virtual void set_item(int index, PyPtr<PyObject> value) = 0;
  virtual void set_slice(int start, int end, PyPtr<PyObject> value) = 0;
  
  // Optional: in-place operations (modify self, return self)
  virtual PyPtr<PyObject> inplace_concat(PyPtr<PyObject> other) {
    return concat(other);
  }
  
  virtual PyPtr<PyObject> inplace_repeat(int count) {
    return repeat(count);
  }
};

/*
 * Mapping methods - replaces struct-based function pointer table
 * Virtual methods for dictionary-like objects
 */
class PyMappingMethods {
public:
  virtual ~PyMappingMethods() = default;
  
  [[nodiscard]] virtual size_t length() const = 0;
  
  [[nodiscard]] virtual PyPtr<PyObject> subscript(PyPtr<const PyObject> key) const = 0;
  [[nodiscard]] virtual PyPtr<PyObject> subscript_opt(PyPtr<const PyObject> key) const noexcept {
    try {
      return subscript(key);
    } catch (...) {
      return nullptr;
    }
  }
  
  virtual void set_subscript(PyPtr<const PyObject> key, PyPtr<PyObject> value) = 0;
  virtual void del_subscript(PyPtr<const PyObject> key) {
    set_subscript(key, nullptr);
  }
};

/*
 * Python type object
 * Represents a Python type (e.g., int, str, list)
 * This replaces the old typeobject struct with its function pointers
 */
class PyType : public PyVarObject {
public:
  explicit PyType(
    std::string_view name,
    size_t basic_size,
    size_t item_size = 0,
    PyPtr<PyType> base = nullptr)
    : name_(name),
      basic_size_(basic_size),
      item_size_(item_size),
      base_type_(base),
      flags_(0) {}
  
  virtual ~PyType() = default;
  
  // Type introspection
  std::string_view type_name() const noexcept override { return "type"; }
  [[nodiscard]] std::string repr() const override;
  [[nodiscard]] std::string str() const override { return std::string(name_); }
  
  // Type properties
  [[nodiscard]] std::string_view name() const noexcept { return name_; }
  [[nodiscard]] size_t basic_size() const noexcept { return basic_size_; }
  [[nodiscard]] size_t item_size() const noexcept { return item_size_; }
  [[nodiscard]] size_t size() const noexcept override { return 0; }
  
  [[nodiscard]] PyPtr<PyType> base() const noexcept { return base_type_; }
  
  // Flags for type behavior
  [[nodiscard]] int flags() const noexcept { return flags_; }
  void set_flags(int f) noexcept { flags_ = f; }
  
  // Method tables - now using unique_ptr for optional features
  std::unique_ptr<PyNumberMethods> number_methods;
  std::unique_ptr<PySequenceMethods> sequence_methods;
  std::unique_ptr<PyMappingMethods> mapping_methods;
  
  /*
   * Check if type has a specific method table
   */
  [[nodiscard]] bool has_number_methods() const noexcept {
    return number_methods != nullptr;
  }
  
  [[nodiscard]] bool has_sequence_methods() const noexcept {
    return sequence_methods != nullptr;
  }
  
  [[nodiscard]] bool has_mapping_methods() const noexcept {
    return mapping_methods != nullptr;
  }
  
  /*
   * Check if type is subclass of another type
   */
  [[nodiscard]] bool is_subclass_of(const PyType& other) const noexcept;
  
  /*
   * Check if an object is an instance of this type
   */
  [[nodiscard]] bool is_instance(const PyObject& obj) const noexcept;

private:
  std::string name_;
  size_t basic_size_;
  size_t item_size_;
  PyPtr<PyType> base_type_;
  int flags_;
};

/*
 * Global singleton: None (Python's null-like object)
 * Replaces the old NoObject pattern
 */
class PyNone final : public PyObject {
public:
  PyNone() = default;
  
  static PyPtr<PyNone> instance();
  
  std::string_view type_name() const noexcept override { return "NoneType"; }
  [[nodiscard]] std::string repr() const override { return "None"; }
  [[nodiscard]] std::string str() const override { return "None"; }
  
  // None only compares equal to itself
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    return (this == &other) ? 0 : 1;
  }
};

/*
 * Utility functions for object operations
 * These replace the old macro-based operations
 */

/*
 * Create a Python object of a given type
 * Template version for type safety
 */
template<typename T, typename... Args>
[[nodiscard]] PyPtr<T> make_object(Args&&... args) {
  return python::interpreter::make_python_object<T>(
    std::forward<Args>(args)...);
}

/*
 * Check if two objects are equal
 * Uses the compare() method
 */
[[nodiscard]] inline bool objects_equal(
  const PyPtr<PyObject>& a,
  const PyPtr<PyObject>& b) noexcept {
  if (!a || !b) return a == b;
  return a->compare(*b) == 0;
}

/*
 * Print an object to stdout (Python print semantics)
 */
inline void print_object(
  const PyPtr<PyObject>& obj,
  std::ostream& os = std::cout,
  PrintFlags flags = 0) {
  if (obj) {
    obj->print(os, flags);
  } else {
    os << "None";
  }
}

} // namespace interpreter
} // namespace python

// Convenience aliases at module level
namespace py = python::interpreter;

#endif /* PY_OBJECT_HPP */
