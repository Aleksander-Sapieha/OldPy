/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.
Modernized to C++26 by GitHub Copilot, 2024

                        All Rights Reserved

This file represents a modern C++26 implementation of the dictionary object
type, replacing the original C hash table with std::unordered_map.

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
#include <unordered_map>
#include <memory>
#include <format>

namespace python {
namespace interpreter {

/*
 * Custom hasher and comparator for PyObject-based keys
 * Uses pointer equality and hashing
 */
struct PyObjectHash {
  size_t operator()(const PyPtr<PyObject>& obj) const noexcept {
    return std::hash<PyObject*>()(obj.get());
  }
};

struct PyObjectEqual {
  bool operator()(const PyPtr<PyObject>& a,
                  const PyPtr<PyObject>& b) const noexcept {
    if (!a || !b) return a.get() == b.get();
    return a->equals(*b);
  }
};

/*
 * PyDict - Represents Python dict type
 * 
 * C++26 modernization of dictobject from the original CPython interpreter.
 * Key features:
 * - Based on std::unordered_map with PyObject keys and values
 * - Automatic memory management via shared_ptr
 * - Efficient hash-based lookup
 * - Support for both string and object keys
 */
class PyDict final : public PyObject {
private:
  std::unordered_map<PyPtr<PyObject>, PyPtr<PyObject>,
                     PyObjectHash, PyObjectEqual> items_;
  mutable std::shared_mutex dict_mutex_;
  
public:
  /*
   * Default constructor - empty dict
   */
  PyDict() = default;
  
  /*
   * Destructor
   */
  ~PyDict() noexcept override = default;
  
  /*
   * Type identification
   */
  [[nodiscard]] std::string_view type_name() const noexcept override {
    return "dict";
  }
  
  [[nodiscard]] int type_id() const noexcept override {
    return PyType::DICT;
  }
  
  /*
   * String representation
   */
  [[nodiscard]] std::string repr() const override {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    
    std::string result = "{";
    bool first = true;
    
    for (const auto& [key, value] : items_) {
      if (!first) result += ", ";
      first = false;
      
      if (key) result += key->repr();
      else result += "None";
      
      result += ": ";
      
      if (value) result += value->repr();
      else result += "None";
    }
    
    result += "}";
    return result;
  }
  
  [[nodiscard]] std::string str() const override {
    return repr();
  }
  
  void print(std::ostream& os, PrintFlags flags = 0) const override {
    os << repr();
  }
  
  /*
   * Dictionary size
   */
  [[nodiscard]] size_t size() const noexcept {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    return items_.size();
  }
  
  [[nodiscard]] bool is_empty() const noexcept {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    return items_.empty();
  }
  
  /*
   * Item access and modification
   */
  [[nodiscard]] PyPtr<PyObject> get(PyPtr<PyObject> key) const {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    
    auto it = items_.find(key);
    if (it != items_.end()) {
      return it->second;
    }
    return nullptr;
  }
  
  [[nodiscard]] PyPtr<PyObject> get_or_default(
      PyPtr<PyObject> key,
      PyPtr<PyObject> default_value = nullptr) const {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    
    auto it = items_.find(key);
    if (it != items_.end()) {
      return it->second;
    }
    return default_value;
  }
  
  void set(PyPtr<PyObject> key, PyPtr<PyObject> value) {
    if (!key) throw ValueError("Cannot use None as dict key");
    
    std::unique_lock<std::shared_mutex> lock(dict_mutex_);
    items_[key] = value;
  }
  
  [[nodiscard]] bool contains(PyPtr<PyObject> key) const noexcept {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    return items_.count(key) > 0;
  }
  
  void remove(PyPtr<PyObject> key) {
    std::unique_lock<std::shared_mutex> lock(dict_mutex_);
    
    auto it = items_.find(key);
    if (it == items_.end()) {
      throw KeyError("key not in dictionary");
    }
    
    items_.erase(it);
  }
  
  void clear() {
    std::unique_lock<std::shared_mutex> lock(dict_mutex_);
    items_.clear();
  }
  
  /*
   * Dictionary views
   */
  [[nodiscard]] std::vector<PyPtr<PyObject>> keys() const {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    
    std::vector<PyPtr<PyObject>> result;
    result.reserve(items_.size());
    
    for (const auto& [key, value] : items_) {
      result.push_back(key);
    }
    
    return result;
  }
  
  [[nodiscard]] std::vector<PyPtr<PyObject>> values() const {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    
    std::vector<PyPtr<PyObject>> result;
    result.reserve(items_.size());
    
    for (const auto& [key, value] : items_) {
      result.push_back(value);
    }
    
    return result;
  }
  
  [[nodiscard]] std::vector<std::pair<PyPtr<PyObject>, PyPtr<PyObject>>>
  items() const {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    
    std::vector<std::pair<PyPtr<PyObject>, PyPtr<PyObject>>> result;
    result.reserve(items_.size());
    
    for (const auto& [key, value] : items_) {
      result.push_back({key, value});
    }
    
    return result;
  }
  
  /*
   * Dictionary updates
   */
  void update(PyPtr<PyDict> other) {
    if (!other) return;
    
    std::unique_lock<std::shared_mutex> lock(dict_mutex_);
    std::shared_lock<std::shared_mutex> other_lock(other->dict_mutex_);
    
    for (const auto& [key, value] : other->items_) {
      items_[key] = value;
    }
  }
  
  /*
   * Dictionary copying
   */
  [[nodiscard]] PyPtr<PyDict> copy() const {
    auto result = std::make_shared<PyDict>();
    
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    result->items_ = items_;
    
    return result;
  }
  
  /*
   * Factory function
   */
  static PyPtr<PyDict> create() {
    return std::make_shared<PyDict>();
  }
  
  /*
   * Iterator access for C++ algorithms (with locking)
   */
  template<typename F>
  void for_each(F func) const {
    std::shared_lock<std::shared_mutex> lock(dict_mutex_);
    for (const auto& [key, value] : items_) {
      func(key, value);
    }
  }
};

} // namespace interpreter
} // namespace python
