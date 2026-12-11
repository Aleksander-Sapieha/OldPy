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
 * memory.hpp (modernized from malloc.hpp)
 * 
 * Memory allocation interface for Python objects.
 * Uses C++26 features and modern memory management patterns.
 * Replaces: NEW, DEL, RESIZE, XDEL macros
 */

#ifndef PY_MEMORY_HPP
#define PY_MEMORY_HPP

#include "pgenheaders_modern.hpp"
#include <cstddef>
#include <memory>
#include <cstring>

namespace python {
namespace interpreter {

/*
 * Memory allocation utilities
 * These replace the old C macros: NEW, DEL, RESIZE, XDEL
 */

class Memory {
public:
  /*
   * Allocate memory for n elements of type T
   * Throws MemoryError if allocation fails
   */
  template<typename T>
  [[nodiscard]] static T* allocate(size_t n = 1) {
    if (n == 0) {
      throw ValueError("Cannot allocate 0 items");
    }
    
    try {
      T* ptr = new T[n]{};  // Value-initialized
      return ptr;
    } catch (const std::bad_alloc& e) {
      throw MemoryError();
    }
  }
  
  /*
   * Allocate memory for a single element, constructed with args
   */
  template<typename T, typename... Args>
  [[nodiscard]] static T* construct(Args&&... args) {
    try {
      return new T(std::forward<Args>(args)...);
    } catch (const std::bad_alloc& e) {
      throw MemoryError();
    }
  }
  
  /*
   * Deallocate memory
   */
  template<typename T>
  static void deallocate(T* ptr) noexcept {
    delete[] ptr;
  }
  
  template<typename T>
  static void deallocate_single(T* ptr) noexcept {
    delete ptr;
  }
  
  /*
   * Reallocate memory, growing or shrinking as needed
   * Returns new pointer; old pointer is invalidated
   */
  template<typename T>
  [[nodiscard]] static T* reallocate(T* ptr, size_t old_size, size_t new_size) {
    if (new_size == 0) {
      deallocate(ptr);
      return nullptr;
    }
    
    try {
      T* new_ptr = allocate<T>(new_size);
      
      if (ptr != nullptr) {
        size_t copy_size = std::min(old_size, new_size);
        std::memcpy(new_ptr, ptr, copy_size * sizeof(T));
        deallocate(ptr);
      }
      
      return new_ptr;
    } catch (const std::bad_alloc& e) {
      throw MemoryError();
    }
  }
  
  /*
   * Zero-safe deallocate: handles null pointers gracefully
   */
  template<typename T>
  static void safe_deallocate(T* ptr) noexcept {
    if (ptr != nullptr) {
      deallocate(ptr);
    }
  }
};

/*
 * PythonObjectAllocator - Custom allocator for use with std::vector, std::map, etc.
 * Provides exception-safe allocation for Python objects
 */
template<typename T>
class PythonObjectAllocator {
public:
  using value_type = T;
  using pointer = T*;
  using const_pointer = const T*;
  using reference = T&;
  using const_reference = const T&;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  
  template<typename U>
  struct rebind {
    using other = PythonObjectAllocator<U>;
  };
  
  [[nodiscard]] T* allocate(size_t n) {
    if (n == 0) return nullptr;
    return Memory::template allocate<T>(n);
  }
  
  void deallocate(T* p, size_t n) noexcept {
    if (p != nullptr) {
      Memory::safe_deallocate(p);
    }
  }
  
  template<typename U, typename... Args>
  void construct(U* p, Args&&... args) {
    ::new (p) U(std::forward<Args>(args)...);
  }
  
  template<typename U>
  void destroy(U* p) {
    p->~U();
  }
  
  [[nodiscard]] size_t max_size() const noexcept {
    return std::numeric_limits<size_t>::max() / sizeof(T);
  }
};

/*
 * make_python_object - Factory function for creating Python objects
 * Wraps them in a shared_ptr for automatic memory management
 */
template<typename T, typename... Args>
[[nodiscard]] PythonPtr<T> make_python_object(Args&&... args) {
  try {
    return std::make_shared<T>(std::forward<Args>(args)...);
  } catch (const std::bad_alloc& e) {
    throw MemoryError();
  }
}

} // namespace interpreter
} // namespace python

#endif /* PY_MEMORY_HPP */
