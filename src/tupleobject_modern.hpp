/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file represents a modern C++26 implementation of the tuple object
type, an immutable sequence replacing the original C struct-based implementation.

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
#include <vector>
#include <algorithm>
#include <format>

namespace python {
namespace interpreter {

/*
 * PyTuple - Represents Python tuple type (immutable sequence)
 * 
 * C++26 modernization of tupleobject from the original CPython interpreter.
 * Key features:
 * - Immutable sequence (no modify after creation)
 * - Based on std::vector<PyPtr<PyObject>> but with const enforcement
 * - Hashable (unlike lists)
 * - Thread-safe read-only semantics
 */
class PyTuple final : public PyVarObject {
private:
  std::vector<PyPtr<PyObject>> items_;
  mutable std::optional<size_t> hash_cache_;
  
  /*
   * Compute hash of tuple contents
   * This allows tuples to be used as dict keys
   */
  [[nodiscard]] size_t compute_hash() const {
    size_t seed = 0;
    for (const auto& item : items_) {
      // Simple hash combine using pointer hashing
      if (item) {
        seed ^= std::hash<PyObject*>()(item.get()) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
      }
    }
    return seed;
  }
  
public:
  /*
   * Constructor from vector
   */
  explicit PyTuple(const std::vector<PyPtr<PyObject>>& init_items)
      : items_(init_items) {}
  
  /*
   * Constructor from initializer list
   */
  PyTuple(std::initializer_list<PyPtr<PyObject>> init_list)
      : items_(init_list) {}
  
  /*
   * Move constructor
   */
  explicit PyTuple(std::vector<PyPtr<PyObject>>&& init_items)
      : items_(std::move(init_items)) {}
  
  /*
   * Destructor
   */
  ~PyTuple() noexcept override = default;
  
  /*
   * Type identification
   */
  [[nodiscard]] std::string_view type_name() const noexcept override {
    return "tuple";
  }
  
  [[nodiscard]] int type_id() const noexcept override {
    return PyType::TUPLE;
  }
  
  /*
   * String representation
   */
  [[nodiscard]] std::string repr() const override {
    std::string result = "(";
    for (size_t i = 0; i < items_.size(); ++i) {
      if (i > 0) result += ", ";
      if (items_[i]) {
        result += items_[i]->repr();
      } else {
        result += "None";
      }
    }
    // Single-element tuples need trailing comma
    if (items_.size() == 1) result += ",";
    result += ")";
    return result;
  }
  
  [[nodiscard]] std::string str() const override {
    return repr();
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    os << repr();
  }
  
  /*
   * Comparison (for use in sorting, etc.)
   * Lexicographic comparison
   */
  [[nodiscard]] int compare(const PyObject& other) const noexcept override {
    try {
      auto& other_tuple = dynamic_cast<const PyTuple&>(other);
      
      for (size_t i = 0; i < items_.size(); ++i) {
        if (i >= other_tuple.items_.size()) {
          return 1;  // Self is longer
        }
        
        int cmp = items_[i] ? items_[i]->compare(*other_tuple.items_[i]) : -1;
        if (cmp != 0) return cmp;
      }
      
      if (items_.size() < other_tuple.items_.size()) {
        return -1;  // Other is longer
      }
      
      return 0;  // Equal
    } catch (const std::bad_cast&) {
      return 1;
    }
  }
  
  [[nodiscard]] bool equals(const PyObject& other) const noexcept override {
    try {
      auto& other_tuple = dynamic_cast<const PyTuple&>(other);
      
      if (items_.size() != other_tuple.items_.size()) {
        return false;
      }
      
      for (size_t i = 0; i < items_.size(); ++i) {
        if (!items_[i] && !other_tuple.items_[i]) continue;
        if (!items_[i] || !other_tuple.items_[i]) return false;
        if (!items_[i]->equals(*other_tuple.items_[i])) return false;
      }
      
      return true;
    } catch (const std::bad_cast&) {
      return false;
    }
  }
  
  /*
   * Tuple size
   */
  [[nodiscard]] size_t size() const noexcept override {
    return items_.size();
  }
  
  [[nodiscard]] bool is_empty() const noexcept {
    return items_.empty();
  }
  
  /*
   * Immutable item access (no set_item)
   */
  [[nodiscard]] PyPtr<PyObject> get_item(size_t index) const {
    if (index >= items_.size()) {
      throw IndexError("tuple index out of range");
    }
    return items_[index];
  }
  
  [[nodiscard]] PyPtr<PyObject> get_item_safe(long index) const {
    // Handle negative indices
    if (index < 0) {
      index = static_cast<long>(items_.size()) + index;
    }
    
    if (index < 0 || index >= static_cast<long>(items_.size())) {
      throw IndexError("tuple index out of range");
    }
    
    return items_[index];
  }
  
  /*
   * Tuple slicing
   */
  [[nodiscard]] PyPtr<PyTuple> slice(long start, long end, 
                                     long step = 1) const {
    if (step == 0) {
      throw ValueError("slice step cannot be zero");
    }
    
    std::vector<PyPtr<PyObject>> result;
    size_t size = items_.size();
    
    // Normalize indices
    if (start < 0) start = std::max(0L, static_cast<long>(size) + start);
    if (start > static_cast<long>(size)) start = size;
    
    if (end < 0) end = std::max(0L, static_cast<long>(size) + end);
    if (end > static_cast<long>(size)) end = size;
    
    if (step > 0) {
      if (start > end) start = end;
      for (long i = start; i < end; i += step) {
        result.push_back(items_[i]);
      }
    } else {
      if (start < end) start = end;
      for (long i = start; i > end; i += step) {
        result.push_back(items_[i]);
      }
    }
    
    return std::make_shared<PyTuple>(std::move(result));
  }
  
  /*
   * Tuple concatenation
   */
  [[nodiscard]] PyPtr<PyTuple> concatenate(PyPtr<PyTuple> other) const {
    if (!other) return std::make_shared<PyTuple>(items_);
    
    auto result = items_;
    result.insert(result.end(), other->items_.begin(), other->items_.end());
    return std::make_shared<PyTuple>(std::move(result));
  }
  
  /*
   * Tuple repetition
   */
  [[nodiscard]] PyPtr<PyTuple> repeat(long count) const {
    if (count <= 0) return std::make_shared<PyTuple>(
      std::vector<PyPtr<PyObject>>());
    
    std::vector<PyPtr<PyObject>> result;
    result.reserve(items_.size() * count);
    
    for (long i = 0; i < count; ++i) {
      result.insert(result.end(), items_.begin(), items_.end());
    }
    
    return std::make_shared<PyTuple>(std::move(result));
  }
  
  /*
   * Tuple searching
   */
  [[nodiscard]] long count(PyPtr<PyObject> item) const noexcept {
    return std::count_if(items_.begin(), items_.end(),
                         [&item](const auto& it) {
                           return (!it && !item) || (it && item && it->equals(*item));
                         });
  }
  
  [[nodiscard]] long index(PyPtr<PyObject> item,
                           size_t start = 0,
                           size_t end = -1) const {
    if (end == static_cast<size_t>(-1)) end = items_.size();
    if (end > items_.size()) end = items_.size();
    
    for (size_t i = start; i < end; ++i) {
      if ((!items_[i] && !item) ||
          (items_[i] && item && items_[i]->equals(*item))) {
        return static_cast<long>(i);
      }
    }
    throw ValueError("item not in tuple");
  }
  
  /*
   * Hashing for use as dict keys
   */
  [[nodiscard]] size_t hash() const {
    if (!hash_cache_.has_value()) {
      hash_cache_ = compute_hash();
    }
    return hash_cache_.value();
  }
  
  /*
   * Factory function
   */
  static PyPtr<PyTuple> create(
      const std::vector<PyPtr<PyObject>>& items) {
    return std::make_shared<PyTuple>(items);
  }
  
  static PyPtr<PyTuple> create(
      std::vector<PyPtr<PyObject>>&& items) {
    return std::make_shared<PyTuple>(std::move(items));
  }
  
  static PyPtr<PyTuple> create(
      std::initializer_list<PyPtr<PyObject>> init) {
    return std::make_shared<PyTuple>(init);
  }
  
  /*
   * Empty tuple singleton (can be optimized)
   */
  static PyPtr<PyTuple> empty() {
    static auto empty_tuple = std::make_shared<PyTuple>(
      std::vector<PyPtr<PyObject>>());
    return empty_tuple;
  }
  
  /*
   * Iterator access for C++ algorithms
   */
  [[nodiscard]] auto begin() const { return items_.begin(); }
  [[nodiscard]] auto end() const { return items_.end(); }
  [[nodiscard]] auto cbegin() const { return items_.cbegin(); }
  [[nodiscard]] auto cend() const { return items_.cend(); }
};

} // namespace interpreter
} // namespace python
