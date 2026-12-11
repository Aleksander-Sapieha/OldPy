/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file represents a modern C++26 implementation of the float object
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
#include <cmath>
#include <limits>
#include <iomanip>
#include <sstream>
#include <format>
#include <cctype>

namespace python {
namespace interpreter {

/*
 * PyFloat - Represents Python float type
 * 
 * C++26 modernization of floatobject from the original CPython interpreter.
 * This replaces:
 * - typedef struct { OB_HEAD; double ob_fval; } floatobject;
 * - newfloatobject(), getfloatvalue() functions
 * - Floating-point arithmetic operations
 */
class PyFloat final : public PyObject {
private:
  double value_;
  
  /*
   * Helper to format float for repr/str
   * Ensures output looks like a float (contains . or e)
   */
  static std::string format_float(double val) {
    std::ostringstream oss;
    oss << std::setprecision(12) << val;
    std::string result = oss.str();
    
    // Check if result looks like a float
    // If it's all digits, add .0
    bool has_decimal = false;
    bool has_exponent = false;
    
    for (char c : result) {
      if (c == '.' || c == ',') has_decimal = true;
      if (c == 'e' || c == 'E') has_exponent = true;
    }
    
    if (!has_decimal && !has_exponent && result != "inf" && 
        result != "-inf" && result != "nan") {
      result += ".0";
    }
    
    return result;
  }
  
public:
  /*
   * Constructor
   */
  explicit PyFloat(double val) noexcept : value_(val) {}
  
  /*
   * Destructor
   */
  ~PyFloat() noexcept override = default;
  
  /*
   * Type identification
   */
  [[nodiscard]] std::string_view type_name() const noexcept override {
    return "float";
  }
  
  [[nodiscard]] int type_id() const noexcept override {
    return PyType::FLOAT;
  }
  
  /*
   * String representation
   */
  [[nodiscard]] std::string repr() const override {
    return format_float(value_);
  }
  
  [[nodiscard]] std::string str() const override {
    return format_float(value_);
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    os << format_float(value_);
  }
  
  /*
   * Comparison operations
   */
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    try {
      auto& other_float = dynamic_cast<const PyFloat&>(other);
      double diff = value_ - other_float.value_;
      
      // Handle NaN specially (NaN is not equal to anything, including itself)
      if (std::isnan(value_) || std::isnan(other_float.value_)) {
        return 1;  // Not equal
      }
      
      return (diff < 0) ? -1 : (diff > 0) ? 1 : 0;
    } catch (const std::bad_cast&) {
      return 1;
    }
  }
  
  [[nodiscard]] bool equals(const PyObject& other) const noexcept override {
    try {
      auto& other_float = dynamic_cast<const PyFloat&>(other);
      // NaN != NaN in Python float comparison
      if (std::isnan(value_) || std::isnan(other_float.value_)) {
        return false;
      }
      return value_ == other_float.value_;
    } catch (const std::bad_cast&) {
      return false;
    }
  }
  
  /*
   * Value accessor and mutator
   */
  [[nodiscard]] double value() const noexcept { return value_; }
  
  void set_value(double val) noexcept { value_ = val; }
  
  /*
   * Factory function
   */
  static PyPtr<PyFloat> create(double val) {
    return make_python_object<PyFloat>(val);
  }
  
  /*
   * Arithmetic operations
   */
  
  /*
   * Addition
   */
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
  
  /*
   * Subtraction
   */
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
  
  /*
   * Multiplication
   */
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
  
  /*
   * Division
   */
  [[nodiscard]] PyPtr<PyObject> divide(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot divide None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for /: 'float' and '{}'",
        other->type_name()));
    }
    
    if (other_float->value_ == 0.0) {
      throw ZeroDivisionError("float division by zero");
    }
    
    return create(value_ / other_float->value_);
  }
  
  /*
   * Remainder/Modulo using fmod
   */
  [[nodiscard]] PyPtr<PyObject> remainder(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot modulo None");
    
    auto* other_float = dynamic_cast<const PyFloat*>(other.get());
    if (!other_float) {
      throw TypeError(std::format(
        "unsupported operand type(s) for %: 'float' and '{}'",
        other->type_name()));
    }
    
    if (other_float->value_ == 0.0) {
      throw ZeroDivisionError("float modulo by zero");
    }
    
    double rem = std::fmod(value_, other_float->value_);
    return create(rem);
  }
  
  /*
   * Power/Exponentiation
   */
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
  
  /*
   * Unary negation
   */
  [[nodiscard]] PyPtr<PyObject> negate() const {
    return create(-value_);
  }
  
  /*
   * Unary plus
   */
  [[nodiscard]] PyPtr<PyObject> positive() const {
    return std::const_pointer_cast<PyObject>(
      std::static_pointer_cast<const PyObject>(
        std::make_shared<PyFloat>(*this)));
  }
  
  /*
   * Conversion to integer (truncation)
   */
  [[nodiscard]] long to_long() const {
    if (!std::isfinite(value_)) {
      throw OverflowError("cannot convert non-finite float to integer");
    }
    if (value_ < static_cast<double>(LLONG_MIN) ||
        value_ > static_cast<double>(LLONG_MAX)) {
      throw OverflowError("float too large to convert to int");
    }
    return static_cast<long long>(value_);
  }
  
  /*
   * Check if value is an integer
   */
  [[nodiscard]] bool is_integer() const noexcept {
    return std::isfinite(value_) && value_ == std::floor(value_);
  }
  
  /*
   * Check for special values
   */
  [[nodiscard]] bool is_nan() const noexcept {
    return std::isnan(value_);
  }
  
  [[nodiscard]] bool is_inf() const noexcept {
    return std::isinf(value_);
  }
  
  [[nodiscard]] bool is_finite() const noexcept {
    return std::isfinite(value_);
  }
};

} // namespace interpreter
} // namespace python
