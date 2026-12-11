/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file demonstrates the modernization pattern for concrete Python types
by showing full implementations of PyInteger and PyFloat as examples.
These serve as templates for converting other object types.

******************************************************************/

/*
 * Example: PyInteger (modernized from intobject.c)
 * 
 * This demonstrates how to convert a concrete Python type from
 * the old C struct/function-pointer pattern to modern C++26
 * 
 * Key transformations:
 * - Replace struct with class inheritance
 * - Replace function pointers with virtual methods
 * - Use std::shared_ptr<> for memory management
 * - Use std::optional<> for nullable returns
 * - Replace manual ref counting with RAII
 */

#pragma once

#include "objimpl_modern.hpp"
#include <cmath>
#include <limits>
#include <iostream>

namespace python {
namespace interpreter {

/*
 * Integer object - represents Python int type
 * 
 * C++26 features used:
 * - Inherits from PyObject for automatic reference counting
 * - Virtual methods for operations
 * - std::shared_ptr for memory safety
 * - constexpr for compile-time constants
 * - Concepts for type safety
 */
class PyInteger final : public PyObject {
private:
  long long value_;
  
public:
  /*
   * Constructor with value
   */
  explicit PyInteger(long long val) : value_(val) {}
  
  /*
   * Virtual method implementations
   */
  std::string_view type_name() const noexcept override {
    return "int";
  }
  
  [[nodiscard]] std::string repr() const override {
    return std::format("{}", value_);
  }
  
  [[nodiscard]] std::string str() const override {
    return std::format("{}", value_);
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    os << value_;
  }
  
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    try {
      auto& other_int = dynamic_cast<const PyInteger&>(other);
      return (value_ < other_int.value_) ? -1 :
             (value_ > other_int.value_) ? 1 : 0;
    } catch (const std::bad_cast&) {
      // Type mismatch - cannot compare
      return 1;  // Not equal
    }
  }
  
  /*
   * Value accessor
   */
  [[nodiscard]] long long value() const noexcept { return value_; }
  
  /*
   * Factory function to create integer objects with error handling
   */
  static PyPtr<PyInteger> create(long long val) {
    return make_python_object<PyInteger>(val);
  }
  
  /*
   * Arithmetic operations using number_methods pattern
   * These can be wrapped by a PyNumberMethods class
   */
  
  [[nodiscard]] PyPtr<PyObject> add(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot add None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for +: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(value_ + other_int->value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> subtract(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot subtract None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for -: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(value_ - other_int->value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> multiply(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot multiply None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for *: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(value_ * other_int->value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> divide(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot divide None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for /: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(NumericOps::safe_divide((long)value_, (long)other_int->value_));
  }
  
  [[nodiscard]] PyPtr<PyObject> remainder(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot modulo None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for %: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(NumericOps::safe_modulo(value_, other_int->value_));
  }
  
  [[nodiscard]] PyPtr<PyObject> power(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot power None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for **: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(NumericOps::safe_power((long)value_, (long)other_int->value_));
  }
  
  [[nodiscard]] PyPtr<PyObject> negate() const {
    return create(-value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> positive() const {
    return create(value_);
  }
};

/*
 * Float object - represents Python float type
 * 
 * Similar pattern to PyInteger but uses double precision
 */
class PyFloat final : public PyObject {
private:
  double value_;
  
public:
  explicit PyFloat(double val) : value_(val) {}
  
  std::string_view type_name() const noexcept override {
    return "float";
  }
  
  [[nodiscard]] std::string repr() const override {
    return std::format("{}", value_);
  }
  
  [[nodiscard]] std::string str() const override {
    return std::format("{}", value_);
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    os << value_;
  }
  
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    try {
      auto& other_float = dynamic_cast<const PyFloat&>(other);
      return (value_ < other_float.value_) ? -1 :
             (value_ > other_float.value_) ? 1 : 0;
    } catch (const std::bad_cast&) {
      return 1;
    }
  }
  
  [[nodiscard]] double value() const noexcept { return value_; }
  
  static PyPtr<PyFloat> create(double val) {
    return make_python_object<PyFloat>(val);
  }
  
  [[nodiscard]] PyPtr<PyObject> add(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot add None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for +: 'float' and '{}'",
        other->type_name()));
    }
    
    return create(value_ + other_float->value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> subtract(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot subtract None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for -: 'float' and '{}'",
        other->type_name()));
    }
    
    return create(value_ - other_float->value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> multiply(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot multiply None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for *: 'float' and '{}'",
        other->type_name()));
    }
    
    return create(value_ * other_float->value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> divide(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot divide None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for /: 'float' and '{}'",
        other->type_name()));
    }
    
    return create(NumericOps::safe_divide(value_, other_float->value_));
  }
  
  [[nodiscard]] PyPtr<PyObject> remainder(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot modulo None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for %: 'float' and '{}'",
        other->type_name()));
    }
    
    double rem = std::fmod(value_, other_float->value_);
    return create(rem);
  }
  
  [[nodiscard]] PyPtr<PyObject> power(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot power None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for **: 'float' and '{}'",
        other->type_name()));
    }
    
    return create(std::pow(value_, other_float->value_));
  }
  
  [[nodiscard]] PyPtr<PyObject> negate() const {
    return create(-value_);
  }
  
  [[nodiscard]] PyPtr<PyObject> positive() const {
    return create(value_);
  }
};

/*
 * String object - represents Python str type
 * 
 * Uses std::string for storage instead of char[]
 */
class PyString final : public PyVarObject {
private:
  std::string value_;
  
public:
  explicit PyString(std::string_view str = "") : value_(str) {}
  
  explicit PyString(const std::string& str) : value_(str) {}
  
  std::string_view type_name() const noexcept override {
    return "str";
  }
  
  [[nodiscard]] std::string repr() const override {
    // Python repr adds quotes and escapes special characters
    return std::format("'{}'", value_);
  }
  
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
  
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    try {
      auto& other_str = dynamic_cast<const PyString&>(other);
      int cmp = value_.compare(other_str.value_);
      return (cmp < 0) ? -1 : (cmp > 0) ? 1 : 0;
    } catch (const std::bad_cast&) {
      return 1;
    }
  }
  
  [[nodiscard]] std::string_view value() const noexcept { return value_; }
  [[nodiscard]] size_t size() const noexcept override { return value_.size(); }
  
  static PyPtr<PyString> create(std::string_view str) {
    return make_python_object<PyString>(str);
  }
  
  [[nodiscard]] PyPtr<PyObject> concat(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot concatenate None");
    
    auto* other_str = dynamic_cast<const PyString*>(other.get());
    if (!other_str) {
      throw TypeError(std::format(
        "unsupported operand type(s) for +: 'str' and '{}'",
        other->type_name()));
    }
    
    return create(std::string(value_) + std::string(other_str->value_));
  }
  
  [[nodiscard]] PyPtr<PyObject> repeat(int count) const {
    if (count < 0) return create("");
    
    std::string result;
    result.reserve(value_.size() * count);
    for (int i = 0; i < count; ++i) {
      result.append(value_);
    }
    return create(result);
  }
  
  [[nodiscard]] PyPtr<PyObject> item(int index) const {
    int normalized = static_cast<int>(
      RangeCheck::normalize_index(index, value_.size()));
    return create(std::string(1, value_[normalized]));
  }
  
  [[nodiscard]] PyPtr<PyObject> slice(int start, int end) const {
    auto [s, e] = RangeCheck::normalize_slice(start, end, value_.size());
    return create(value_.substr(s, e - s));
  }
};

} // namespace interpreter
} // namespace python
