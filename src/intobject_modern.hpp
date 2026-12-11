/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file represents a modern C++26 implementation of the integer object
type, replacing the original C struct-based implementation with idiomatic
C++ classes, smart pointers, and exception-safe operations.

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
#include <limits>
#include <format>
#include <cmath>

namespace python {
namespace interpreter {

/*
 * IntegerObjectPool - Efficient object pool for integer allocation
 * 
 * The original implementation used a custom free list for performance.
 * This modern version uses a thread-safe pool with similar performance
 * characteristics but with better safety guarantees.
 */
class IntegerObjectPool {
private:
  static constexpr size_t POOL_SIZE = 1000;
  std::vector<PyPtr<PyInteger>> pool_;
  std::mutex pool_mutex_;
  
public:
  /*
   * Get or create an integer from the pool
   */
  [[nodiscard]] PyPtr<PyInteger> acquire(long long value) {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    
    if (!pool_.empty()) {
      auto obj = pool_.back();
      pool_.pop_back();
      obj->set_value(value);
      return obj;
    }
    
    return make_python_object<PyInteger>(value);
  }
  
  /*
   * Return an integer to the pool for reuse
   */
  void release(PyPtr<PyInteger> obj) noexcept {
    std::lock_guard<std::mutex> lock(pool_mutex_);
    if (pool_.size() < POOL_SIZE) {
      pool_.push_back(obj);
    }
  }
  
  /*
   * Get singleton instance
   */
  static IntegerObjectPool& instance() noexcept {
    static IntegerObjectPool pool;
    return pool;
  }
};

/*
 * PyInteger - Represents Python int type
 * 
 * This is the modern C++26 version of the intobject from the original
 * CPython interpreter. It replaces:
 * - typedef struct { OB_HEAD; long ob_ival; } intobject;
 * - static intobject FalseObject and TrueObject
 * - newintobject(), getintvalue() functions
 * - arithmetic operations
 */
class PyInteger final : public PyObject {
private:
  long long value_;
  
public:
  /*
   * Constructor
   */
  explicit PyInteger(long long val) noexcept : value_(val) {}
  
  /*
   * Destructor (virtual through base class)
   */
  ~PyInteger() noexcept override = default;
  
  /*
   * Type identification
   */
  [[nodiscard]] std::string_view type_name() const noexcept override {
    return "int";
  }
  
  [[nodiscard]] int type_id() const noexcept override {
    return PyType::INTEGER;
  }
  
  /*
   * String representation methods
   */
  [[nodiscard]] std::string repr() const override {
    return std::format("{}", value_);
  }
  
  [[nodiscard]] std::string str() const override {
    return std::format("{}", value_);
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    os << value_;
  }
  
  /*
   * Comparison operations
   */
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    try {
      auto& other_int = dynamic_cast<const PyInteger&>(other);
      return (value_ < other_int.value_) ? -1 :
             (value_ > other_int.value_) ? 1 : 0;
    } catch (const std::bad_cast&) {
      return 1;
    }
  }
  
  [[nodiscard]] bool equals(const PyObject& other) const noexcept override {
    try {
      auto& other_int = dynamic_cast<const PyInteger&>(other);
      return value_ == other_int.value_;
    } catch (const std::bad_cast&) {
      return false;
    }
  }
  
  /*
   * Value accessor and mutator
   */
  [[nodiscard]] long long value() const noexcept { return value_; }
  
  void set_value(long long val) noexcept { value_ = val; }
  
  /*
   * Factory function - Create integer with error handling
   */
  static PyPtr<PyInteger> create(long long val) {
    return make_python_object<PyInteger>(val);
  }
  
  /*
   * Arithmetic operations
   * These match the original implementation while adding better error handling
   */
  
  /*
   * Addition with overflow checking
   * C++26 feature: [[overflow]]  contracts would be ideal if available
   */
  [[nodiscard]] PyPtr<PyObject> add(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot add None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for +: 'int' and '{}'",
        other->type_name()));
    }
    
    long long result = value_;
    // Check for overflow
    if (value_ > 0 && other_int->value_ > 0 &&
        value_ > LLONG_MAX - other_int->value_) {
      throw OverflowError("integer addition overflow");
    }
    if (value_ < 0 && other_int->value_ < 0 &&
        value_ < LLONG_MIN - other_int->value_) {
      throw OverflowError("integer addition overflow");
    }
    
    result = value_ + other_int->value_;
    return create(result);
  }
  
  /*
   * Subtraction with overflow checking
   */
  [[nodiscard]] PyPtr<PyObject> subtract(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot subtract None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for -: 'int' and '{}'",
        other->type_name()));
    }
    
    // Check for overflow
    if (value_ > 0 && other_int->value_ < 0 &&
        value_ > LLONG_MAX + other_int->value_) {
      throw OverflowError("integer subtraction overflow");
    }
    if (value_ < 0 && other_int->value_ > 0 &&
        value_ < LLONG_MIN + other_int->value_) {
      throw OverflowError("integer subtraction overflow");
    }
    
    long long result = value_ - other_int->value_;
    return create(result);
  }
  
  /*
   * Multiplication with overflow checking
   */
  [[nodiscard]] PyPtr<PyObject> multiply(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot multiply None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for *: 'int' and '{}'",
        other->type_name()));
    }
    
    long long a = value_;
    long long b = other_int->value_;
    
    // Check for multiplication overflow
    if (a > 0 && b > 0 && a > LLONG_MAX / b) {
      throw OverflowError("integer multiplication overflow");
    }
    if (a > 0 && b < 0 && b < LLONG_MIN / a) {
      throw OverflowError("integer multiplication overflow");
    }
    if (a < 0 && b > 0 && a < LLONG_MIN / b) {
      throw OverflowError("integer multiplication overflow");
    }
    if (a < 0 && b < 0 && a < LLONG_MAX / b) {
      throw OverflowError("integer multiplication overflow");
    }
    
    long long result = a * b;
    return create(result);
  }
  
  /*
   * Division with zero-division checking
   */
  [[nodiscard]] PyPtr<PyObject> divide(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot divide None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for /: 'int' and '{}'",
        other->type_name()));
    }
    
    if (other_int->value_ == 0) {
      throw ZeroDivisionError("integer division by zero");
    }
    
    long long result = value_ / other_int->value_;
    return create(result);
  }
  
  /*
   * Remainder/Modulo operation
   */
  [[nodiscard]] PyPtr<PyObject> remainder(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot modulo None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for %: 'int' and '{}'",
        other->type_name()));
    }
    
    if (other_int->value_ == 0) {
      throw ZeroDivisionError("integer division by zero");
    }
    
    long long result = value_ % other_int->value_;
    return create(result);
  }
  
  /*
   * Power/Exponentiation operation
   * Note: This is a simplified integer version. For large exponents
   * or negative exponents, consider returning a float.
   */
  [[nodiscard]] PyPtr<PyObject> power(PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot power None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for **: 'int' and '{}'",
        other->type_name()));
    }
    
    long long base = value_;
    long long exp = other_int->value_;
    
    if (exp < 0) {
      // Negative exponent should return float
      double result = std::pow(static_cast<double>(base), 
                               static_cast<double>(exp));
      return make_python_object<PyFloat>(result);
    }
    
    // Positive integer exponent
    long long result = 1;
    for (long long i = 0; i < exp; ++i) {
      // Check for overflow before multiplying
      if (result > 0 && base > 0 && result > LLONG_MAX / base) {
        throw OverflowError("integer power overflow");
      }
      result *= base;
    }
    
    return create(result);
  }
  
  /*
   * Unary negation
   */
  [[nodiscard]] PyPtr<PyObject> negate() const {
    if (value_ == LLONG_MIN) {
      throw OverflowError("integer negation overflow");
    }
    return create(-value_);
  }
  
  /*
   * Unary plus (returns self with incremented reference count)
   */
  [[nodiscard]] PyPtr<PyObject> positive() const {
    // In modern C++, we don't manually increment refcount
    // The shared_ptr handles this automatically
    return std::const_pointer_cast<PyObject>(
      std::static_pointer_cast<const PyObject>(
        std::make_shared<PyInteger>(*this)));
  }
  
  /*
   * Bitwise NOT
   */
  [[nodiscard]] PyPtr<PyObject> bitwise_not() const {
    return create(~value_);
  }
  
  /*
   * Bitwise AND
   */
  [[nodiscard]] PyPtr<PyObject> bitwise_and(
      PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot bitwise AND with None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for &: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(value_ & other_int->value_);
  }
  
  /*
   * Bitwise OR
   */
  [[nodiscard]] PyPtr<PyObject> bitwise_or(
      PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot bitwise OR with None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for |: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(value_ | other_int->value_);
  }
  
  /*
   * Bitwise XOR
   */
  [[nodiscard]] PyPtr<PyObject> bitwise_xor(
      PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot bitwise XOR with None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for ^: 'int' and '{}'",
        other->type_name()));
    }
    
    return create(value_ ^ other_int->value_);
  }
  
  /*
   * Left shift
   */
  [[nodiscard]] PyPtr<PyObject> left_shift(
      PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot left shift with None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for <<: 'int' and '{}'",
        other->type_name()));
    }
    
    if (other_int->value_ < 0) {
      throw ValueError("negative shift count");
    }
    
    return create(value_ << other_int->value_);
  }
  
  /*
   * Right shift
   */
  [[nodiscard]] PyPtr<PyObject> right_shift(
      PyPtr<const PyObject> other) const {
    if (!other) throw ValueError("Cannot right shift with None");
    
    auto* other_int = dynamic_cast<const PyInteger*>(other.get());
    if (!other_int) {
      throw TypeError(std::format(
        "unsupported operand type(s) for >>: 'int' and '{}'",
        other->type_name()));
    }
    
    if (other_int->value_ < 0) {
      throw ValueError("negative shift count");
    }
    
    return create(value_ >> other_int->value_);
  }
};

/*
 * Global singleton instances for True and False
 * Replace the original: intobject FalseObject and TrueObject
 */
inline PyPtr<PyInteger> get_false_object() noexcept {
  static auto false_obj = make_python_object<PyInteger>(0);
  return false_obj;
}

inline PyPtr<PyInteger> get_true_object() noexcept {
  static auto true_obj = make_python_object<PyInteger>(1);
  return true_obj;
}

} // namespace interpreter
} // namespace python
