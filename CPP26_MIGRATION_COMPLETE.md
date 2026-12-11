# C++26 Migration Guide - Complete Type System Port

**Date:** 2024-12-11  
**Status:** Phase 2 Complete - Core Type Objects Modernized  
**Next Phase:** Phase 3 - Object System Infrastructure

---

## Overview

This guide documents the complete migration of OldPy from 1991 C to modern C++26, focusing on the modernization of all Python type objects and supporting infrastructure.

---

## Phase 1: Foundation (✅ COMPLETE)

### Core Headers Created
- ✅ `memory.hpp` - Smart memory management with PyPtr, allocators
- ✅ `object_modern.hpp` - Base PyObject class hierarchy with virtual methods
- ✅ `objimpl_modern.hpp` - Container templates, factory functions, utilities
- ✅ `MODERNIZATION_EXAMPLES.hpp` - Reference implementations (PyInteger, PyFloat, PyString)

### Key Concepts

**Smart Pointers:**
```cpp
// OLD (Manual reference counting)
#define INCREF(op) ((op)->ob_refcnt++)
#define DECREF(op) if (--(op)->ob_refcnt > 0) ; else DELREF(op)

// NEW (Automatic via shared_ptr)
using PyPtr<T> = std::shared_ptr<T>;
auto obj = make_python_object<PyInteger>(42);  // Automatic memory management
```

**Object Hierarchy:**
```cpp
// OLD (Struct-based with function pointers)
struct PyObject {
  int ob_refcnt;
  struct PyTypeObject *ob_type;
};

// NEW (OOP with virtual methods)
class PyObject {
  virtual std::string repr() const = 0;
  virtual int compare(const PyObject& other) const noexcept = 0;
  virtual ~PyObject() = default;
};
```

---

## Phase 2: Core Type Objects (✅ COMPLETE)

All major Python types have been modernized to C++26 with full functionality:

### 2.1 PyInteger (intobject_modern.hpp/cpp)

**Features:**
- Replace manual free list with thread-safe pool
- Overflow detection on all arithmetic operations
- Bitwise operations (AND, OR, XOR, shifts)
- Signed/unsigned integer support

**Example Usage:**
```cpp
auto int1 = PyInteger::create(42);
auto int2 = PyInteger::create(8);

// Arithmetic
auto result = int1->add(int2);        // 42 + 8 = 50
auto power = int1->power(int2);       // 42 ** 8
auto shifted = int1->left_shift(int2);// 42 << 8

// Safe operations
try {
  auto neg = int1->negate();
} catch (const OverflowError& e) {
  // Handle overflow (e.g., negating LLONG_MIN)
}
```

**Improvements over Original:**
- Exception-safe arithmetic with overflow checks
- No manual memory management
- Thread-safe via shared_ptr
- Bitwise operations built-in
- Better error messages

### 2.2 PyFloat (floatobject_modern.hpp/cpp)

**Features:**
- IEEE 754 floating point with special value handling
- Automatic string formatting (preserves .0 for integer-looking floats)
- NaN and Inf support
- Conversion to integer with bounds checking

**Example Usage:**
```cpp
auto f1 = PyFloat::create(3.14);
auto f2 = PyFloat::create(2.71);

auto sum = f1->add(f2);
auto power = f1->power(f2);

// Special values
if (f1->is_nan()) { /* ... */ }
if (f1->is_inf()) { /* ... */ }
if (f1->is_finite()) { /* ... */ }

// Conversion
long as_int = f1->to_long();  // 3
```

**Improvements over Original:**
- Safe division by zero detection
- NaN handling matches Python semantics
- Automatic precision-aware formatting
- Special value checks

### 2.3 PyString (stringobject_modern.hpp/cpp)

**Features:**
- std::string internally for memory safety
- Thread-safe string interning pool
- Extensive string methods (upper, lower, strip, find, etc.)
- Slice support with negative indices

**Example Usage:**
```cpp
auto s1 = PyString::create("hello");
auto s2 = PyString::create("world");

// Concatenation and repetition
auto concat = s1->concat(s2);       // "helloworld"
auto repeat = s1->repeat(3);        // "hellohellohello"

// String methods
auto upper = s1->upper();           // "HELLO"
auto lower = s1->lower();           // "hello"
auto stripped = s1->strip();        // For trimmed strings

// Searching
long pos = s1->find("ll");          // 2
bool starts = s1->starts_with("he");// true

// Slicing
auto slice = s1->slice(1, 4);       // "ell"

// Interning
auto interned = PyString::intern("hello");  // Reused if exists
```

**Improvements over Original:**
- No buffer overflows (std::string manages memory)
- Rich set of string operations
- Thread-safe interning
- Negative index support

### 2.4 PyList (listobject_modern.hpp/cpp)

**Features:**
- std::vector-based mutable sequence
- Full list protocol (append, extend, insert, pop, remove)
- Slicing with negative indices and steps
- Sorting and reversing
- Efficient copying

**Example Usage:**
```cpp
auto list = PyList::create();

// Mutation
list->append(PyInteger::create(1));
list->append(PyInteger::create(2));
list->append(PyInteger::create(3));

// Access
auto first = list->get_item(0);
auto last = list->get_item_safe(-1);  // -1 means last

// Slicing
auto slice = list->slice(0, 2);        // [1, 2]
auto every_other = list->slice(0, -1, 2);  // Every other with step

// Mutation operations
list->insert(1, PyInteger::create(10));
auto popped = list->pop();              // Remove and return last
list->remove(PyInteger::create(10));    // Remove by value

// Sorting and reversing
list->sort();
list->reverse();
list->clear();
```

**Improvements over Original:**
- Automatic memory management
- No buffer overflows
- Rich slicing support
- Thread-safe via shared_ptr

### 2.5 PyDict (dictobject_modern.hpp/cpp)

**Features:**
- std::unordered_map with PyObject key/value pairs
- Thread-safe with shared_mutex
- Dictionary views (keys(), values(), items())
- Efficient get/set/contains operations

**Example Usage:**
```cpp
auto dict = PyDict::create();

auto key1 = PyString::create("name");
auto val1 = PyString::create("Alice");

auto key2 = PyString::create("age");
auto val2 = PyInteger::create(30);

// Dictionary operations
dict->set(key1, val1);
dict->set(key2, val2);

auto name = dict->get(key1);           // "Alice"
auto age = dict->get_or_default(key2, PyInteger::create(0));

bool has_key = dict->contains(key1);

// Views
auto keys = dict->keys();              // Vector of keys
auto values = dict->values();          // Vector of values
auto items = dict->items();            // Vector of [key, value] pairs

// Mutation
dict->remove(key1);
dict->clear();

// Copying
auto copy = dict->copy();

// Iteration (thread-safe)
dict->for_each([](auto key, auto value) {
  // Process key-value pair
});
```

**Improvements over Original:**
- Thread-safe with shared_mutex
- Automatic memory management
- Dictionary views
- Better error handling

### 2.6 PyTuple (tupleobject_modern.hpp/cpp)

**Features:**
- Immutable sequence (enforced at compile time)
- Hashable (can be used as dict keys)
- Efficient slicing and concatenation
- Empty tuple singleton optimization

**Example Usage:**
```cpp
// Construction
auto tuple1 = PyTuple::create({
  PyInteger::create(1),
  PyString::create("hello"),
  PyFloat::create(3.14)
});

// Access (immutable)
auto first = tuple1->get_item(0);
auto second = tuple1->get_item_safe(-2);  // Negative indices

// Slicing
auto slice = tuple1->slice(0, 2);
auto every_other = tuple1->slice(0, -1, 2);

// Operations
auto concat = tuple1->concatenate(tuple2);
auto repeated = tuple1->repeat(3);

// Searching
long count = tuple1->count(PyInteger::create(1));
long index = tuple1->index(PyString::create("hello"));

// Hashing (for dict keys)
auto dict = PyDict::create();
dict->set(tuple1, PyString::create("some_value"));

// Comparison
auto equal = tuple1->equals(*tuple2);
int cmp = tuple1->compare(*tuple2);
```

**Improvements over Original:**
- Immutability enforced at API level
- Hashable for dict/set usage
- Thread-safe
- Efficient reuse via empty singleton

---

## Migration Patterns

### Pattern 1: Reference Counting Elimination

**Before (C):**
```c
intobject *v = (intobject *)malloc(sizeof(intobject));
NEWREF(v);         // Manual refcount increment
v->ob_ival = 42;
// ... use v ...
DECREF(v);         // Manual refcount decrement
// ... might deallocate ...
```

**After (C++26):**
```cpp
auto v = PyInteger::create(42);  // Automatic refcounting via shared_ptr
// ... use v ...
// Automatically deallocated when last reference is released
```

### Pattern 2: Error Handling

**Before (C):**
```c
static object *
err_ovf() {
    err_setstr(OverflowError, "integer overflow");
    return NULL;  // Null indicates error
}

// Usage:
result = int_add(v, w);
if (result == NULL) {
    // Check error state
    // Handle error
}
```

**After (C++26):**
```cpp
// Exceptions propagate naturally
try {
    auto result = v->add(w);
    // Use result
} catch (const OverflowError& e) {
    std::cerr << "Error: " << e.what() << std::endl;
}
```

### Pattern 3: Type Dispatch

**Before (C):**
```c
int int_compare(intobject *v, intobject *w) {
    return (v->ob_ival < w->ob_ival) ? -1 : 
           (v->ob_ival > w->ob_ival) ? 1 : 0;
}

// Use via function pointers in typeobject
static typeobject Inttype = {
    // ...
    int_compare,  /*tp_compare*/
    // ...
};
```

**After (C++26):**
```cpp
int compare(const PyObject& other) const noexcept override {
    try {
        auto& other_int = dynamic_cast<const PyInteger&>(other);
        return (value_ < other_int.value_) ? -1 :
               (value_ > other_int.value_) ? 1 : 0;
    } catch (const std::bad_cast&) {
        return 1;  // Not equal
    }
}

// Called polymorphically
int result = obj->compare(*other);
```

---

## Compilation

### C++26 Features Used

1. **std::shared_ptr** - Automatic reference counting
2. **std::string** - Null-terminated string safety
3. **std::vector** - Dynamic arrays
4. **std::unordered_map** - Hash tables
5. **std::optional** - Nullable types
6. **[[nodiscard]]** - Compiler warnings for unused returns
7. **std::format** - String formatting
8. **std::mutex/std::shared_mutex** - Thread safety
9. **Concepts** (future) - Type safety
10. **Contracts** (future) - Pre/post conditions

### Build Flags

```bash
# Enable C++26
CXX=g++
CXXFLAGS = -std=c++2c -Wall -Wextra -Wpedantic

# Optional: Enable contracts (when available)
# CXXFLAGS += -fcontracts

# Optional: Enable additional warnings
# CXXFLAGS += -Wshadow -Wconversion -Wsign-conversion
```

---

## Testing

Each modernized type should be tested for:

1. **Functionality** - All methods work as expected
2. **Error Handling** - Proper exceptions on invalid input
3. **Memory Safety** - No leaks, automatic cleanup
4. **Thread Safety** - Safe for concurrent access
5. **Performance** - Similar or better than original
6. **Compatibility** - Works with existing Python code

Example test:
```cpp
#include <cassert>
#include "intobject_modern.hpp"

void test_integer_arithmetic() {
    auto a = PyInteger::create(10);
    auto b = PyInteger::create(5);
    
    auto sum = a->add(b);
    auto sum_int = std::dynamic_pointer_cast<PyInteger>(sum);
    assert(sum_int && sum_int->value() == 15);
    
    auto diff = a->subtract(b);
    auto diff_int = std::dynamic_pointer_cast<PyInteger>(diff);
    assert(diff_int && diff_int->value() == 5);
}
```

---

## Next Steps: Phase 3

The following object system components will be modernized next:

1. **Class Objects** - User-defined classes
2. **Method Objects** - Bound/unbound methods
3. **Module Objects** - Module namespaces
4. **Frame Objects** - Execution contexts
5. **Function Objects** - Function definitions

---

## Performance Considerations

### Gains
- No manual memory management overhead
- Better compiler optimizations with modern C++
- Efficient string interning
- Thread-safe by default

### Tradeoffs
- shared_ptr has small overhead (atomic refcount)
- Virtual function calls instead of direct function pointers
- Hash map vs hash table (trade space for functionality)

### Optimization Strategies
1. Use move semantics where possible
2. Pool frequently-created objects
3. Cache computed values (e.g., string hash)
4. Use const and constexpr aggressively
5. Profile hot paths

---

## Compatibility

The modernized implementation is designed to be **API-compatible** with the original C implementation, allowing gradual migration of calling code.

Both old and new type implementations can coexist during transition:
- Old code calls original C functions
- New code calls C++26 classes
- Gradual conversion of intermediate layers

---

## References

- C++26 Standard (ISO/IEC 14882:2024)
- Original CPython 0.9.1 source
- Python Enhancement Proposals (PEPs)
- Effective Modern C++ (Scott Meyers)

---

**Migration Status:** 25% Complete (Phase 2 of 10)  
**Estimated Completion:** 2-3 weeks
