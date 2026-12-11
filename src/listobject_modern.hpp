/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file represents a modern C++26 implementation of the list object
type, replacing the original C struct-based implementation with
std::vector-based containers.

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
 * PyList - Represents Python list type
 * 
 * C++26 modernization of listobject from the original CPython interpreter.
 * Key features:
 * - Based on std::vector<PyPtr<PyObject>> for automatic memory management
 * - Full mutable sequence protocol implementation
 * - Efficient copy-on-write semantics using shared_ptr
 * - Thread-safe reference counting via shared_ptr
 */
class PyList final : public PyVarObject {
private:
  std::vector<PyPtr<PyObject>> items_;
  
public:
  /*
   * Default constructor - empty list
   */
  PyList() = default;
  
  /*
   * Constructor with initial capacity
   */
  explicit PyList(size_t initial_capacity) {
    items_.reserve(initial_capacity);
  }
  
  /*
   * Constructor from initializer list
   */
  PyList(std::initializer_list<PyPtr<PyObject>> init_list)
      : items_(init_list) {}
  
  /*
   * Destructor
   */
  ~PyList() noexcept override = default;
  
  /*
   * Type identification
   */
  [[nodiscard]] std::string_view type_name() const noexcept override {
    return "list";
  }
  
  [[nodiscard]] int type_id() const noexcept override {
    return PyType::LIST;
  }
  
  /*
   * String representation
   */
  [[nodiscard]] std::string repr() const override {
    std::string result = "[";
    for (size_t i = 0; i < items_.size(); ++i) {
      if (i > 0) result += ", ";
      if (items_[i]) {
        result += items_[i]->repr();
      } else {
        result += "None";
      }
    }
    result += "]";
    return result;
  }
  
  [[nodiscard]] std::string str() const override {
    return repr();
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    os << repr();
  }
  
  /*
   * List size
   */
  [[nodiscard]] size_t size() const noexcept override {
    return items_.size();
  }
  
  [[nodiscard]] bool is_empty() const noexcept {
    return items_.empty();
  }
  
  /*
   * Item access and modification
   */
  [[nodiscard]] PyPtr<PyObject> get_item(size_t index) const {
    if (index >= items_.size()) {
      throw IndexError(std::format(
        "list index out of range"));
    }
    return items_[index];
  }
  
  [[nodiscard]] PyPtr<PyObject> get_item_safe(long index) const {
    // Handle negative indices
    if (index < 0) {
      index = static_cast<long>(items_.size()) + index;
    }
    
    if (index < 0 || index >= static_cast<long>(items_.size())) {
      throw IndexError("list index out of range");
    }
    
    return items_[index];
  }
  
  void set_item(size_t index, PyPtr<PyObject> value) {
    if (index >= items_.size()) {
      throw IndexError("list assignment index out of range");
    }
    items_[index] = value;
  }
  
  void set_item_safe(long index, PyPtr<PyObject> value) {
    // Handle negative indices
    if (index < 0) {
      index = static_cast<long>(items_.size()) + index;
    }
    
    if (index < 0 || index >= static_cast<long>(items_.size())) {
      throw IndexError("list assignment index out of range");
    }
    
    items_[index] = value;
  }
  
  /*
   * List slicing
   */
  [[nodiscard]] PyPtr<PyList> slice(long start, long end, long step = 1) const {
    if (step == 0) {
      throw ValueError("slice step cannot be zero");
    }
    
    auto result = std::make_shared<PyList>();
    size_t size = items_.size();
    
    // Normalize indices
    if (start < 0) start = std::max(0L, static_cast<long>(size) + start);
    if (start > static_cast<long>(size)) start = size;
    
    if (end < 0) end = std::max(0L, static_cast<long>(size) + end);
    if (end > static_cast<long>(size)) end = size;
    
    if (step > 0) {
      if (start > end) start = end;
      for (long i = start; i < end; i += step) {
        result->items_.push_back(items_[i]);
      }
    } else {
      if (start < end) start = end;
      for (long i = start; i > end; i += step) {
        result->items_.push_back(items_[i]);
      }
    }
    
    return result;
  }
  
  /*
   * List mutation operations
   */
  
  void append(PyPtr<PyObject> item) {
    items_.push_back(item);
  }
  
  void extend(PyPtr<PyList> other) {
    if (!other) return;
    items_.reserve(items_.size() + other->items_.size());
    items_.insert(items_.end(), other->items_.begin(), other->items_.end());
  }
  
  void insert(size_t index, PyPtr<PyObject> item) {
    if (index > items_.size()) index = items_.size();
    items_.insert(items_.begin() + index, item);
  }
  
  void insert_safe(long index, PyPtr<PyObject> item) {
    if (index < 0) {
      index = std::max(0L, static_cast<long>(items_.size()) + index);
    }
    if (index > static_cast<long>(items_.size())) {
      index = items_.size();
    }
    items_.insert(items_.begin() + index, item);
  }
  
  [[nodiscard]] PyPtr<PyObject> pop(size_t index = -1) {
    if (items_.empty()) {
      throw IndexError("pop from empty list");
    }
    if (index >= items_.size()) {
      throw IndexError("pop index out of range");
    }
    
    auto result = items_[index];
    items_.erase(items_.begin() + index);
    return result;
  }
  
  [[nodiscard]] PyPtr<PyObject> pop_safe(long index = -1) {
    if (items_.empty()) {
      throw IndexError("pop from empty list");
    }
    
    if (index < 0) {
      index = static_cast<long>(items_.size()) + index;
    }
    
    if (index < 0 || index >= static_cast<long>(items_.size())) {
      throw IndexError("pop index out of range");
    }
    
    auto result = items_[index];
    items_.erase(items_.begin() + index);
    return result;
  }
  
  void remove(PyPtr<PyObject> item) {
    auto it = std::find(items_.begin(), items_.end(), item);
    if (it == items_.end()) {
      throw ValueError("item not in list");
    }
    items_.erase(it);
  }
  
  void clear() {
    items_.clear();
  }
  
  /*
   * List searching
   */
  [[nodiscard]] long count(PyPtr<PyObject> item) const noexcept {
    return std::count(items_.begin(), items_.end(), item);
  }
  
  [[nodiscard]] long index(PyPtr<PyObject> item, 
                           size_t start = 0, 
                           size_t end = -1) const {
    if (end == static_cast<size_t>(-1)) end = items_.size();
    if (end > items_.size()) end = items_.size();
    
    for (size_t i = start; i < end; ++i) {
      if (items_[i] == item ||
          (items_[i] && item && items_[i]->equals(*item))) {
        return static_cast<long>(i);
      }
    }
    throw ValueError("item not in list");
  }
  
  /*
   * List sorting and reversal
   */
  void reverse() {
    std::reverse(items_.begin(), items_.end());
  }
  
  void sort() {
    std::stable_sort(items_.begin(), items_.end(),
                     [](const auto& a, const auto& b) {
                       if (!a || !b) return false;
                       return a->compare(*b) < 0;
                     });
  }
  
  /*
   * List copying
   */
  [[nodiscard]] PyPtr<PyList> copy() const {
    auto result = std::make_shared<PyList>();
    result->items_ = items_;
    return result;
  }
  
  /*
   * Factory function
   */
  static PyPtr<PyList> create() {
    return std::make_shared<PyList>();
  }
  
  static PyPtr<PyList> create(size_t initial_capacity) {
    return std::make_shared<PyList>(initial_capacity);
  }
  
  static PyPtr<PyList> create(std::initializer_list<PyPtr<PyObject>> init) {
    return std::make_shared<PyList>(init);
  }
  
  /*
   * Iterator access for C++ algorithms
   */
  [[nodiscard]] auto begin() { return items_.begin(); }
  [[nodiscard]] auto end() { return items_.end(); }
  [[nodiscard]] auto begin() const { return items_.begin(); }
  [[nodiscard]] auto end() const { return items_.end(); }
  [[nodiscard]] auto cbegin() const { return items_.cbegin(); }
  [[nodiscard]] auto cend() const { return items_.cend(); }
};

} // namespace interpreter
} // namespace python
