# Python Interpreter Modernization Strategy: 1991 C → C++26

## Overview
This document outlines the systematic approach to modernize a ~27K line 1991-era C Python interpreter to modern C++26, focusing on safety, maintainability, and performance while preserving existing functionality.

## Phase 1: Foundation Layer (Core Headers)

### 1.1 Header Modernization Order
Priority sequence based on dependencies:

1. **malloc.hpp** → `memory.hpp`
   - Replace NEW/DEL/RESIZE macros with smart pointer utilities
   - Introduce `python::Memory` class with allocation tracking
   - Implement exception-safe memory management

2. **PROTO.hpp** → `proto.hpp` (minimal, for compatibility)
   - Replace PROTO macros entirely with modern C++26 syntax
   - Use `auto` and function pointers sparingly
   - Leverage `std::function` and lambdas

3. **object.hpp** → `object.hpp` (completely rewritten)
   - Replace `OB_HEAD`/`OB_VARHEAD` macros with inheritance
   - Convert manual ref-counting to `std::shared_ptr<>`
   - Create base `PyObject` class with virtual methods
   - Replace function-pointer tables with virtual methods

4. **objimpl.hpp** → `objimpl.hpp`
   - Create `PythonObjectPtr<T>` smart pointer wrapper
   - Implement exception-safe reference counting
   - Replace NEWOBJ/NEWVAROBJ with factory functions
   - Add allocator utilities

5. **pgenheaders.hpp** → `pgenheaders.hpp`
   - Clean up system headers
   - Use modern C++ equivalents (`<iostream>`, `<cstring>`, etc.)
   - Add C++26 contract definitions

### 1.2 Memory Management Transformation

**Before (1991 C):**
```c
#define NEW(type, n) ((type *) malloc((n) * sizeof(type)))
#define DEL(p) free((char *)p)
#define INCREF(op) ((op)->ob_refcnt++)
#define DECREF(op) if (--(op)->ob_refcnt > 0) ; else DELREF(op)
```

**After (C++26):**
```cpp
namespace python {
  // Smart pointer for Python objects
  template<typename T>
  using PythonPtr = std::shared_ptr<T>;
  
  // Factory for creating Python objects
  template<typename T, typename... Args>
  PythonPtr<T> make_python_object(Args&&... args) {
    return std::make_shared<T>(std::forward<Args>(args)...);
  }
  
  // Replace malloc/free with modern allocation
  template<typename T>
  T* allocate(size_t n = 1) {
    if (n == 0) throw std::invalid_argument("Cannot allocate 0 items");
    return new T[n];
  }
}
```

### 1.3 Type System Transformation

**Before (C struct-based):**
```c
#define OB_HEAD \
  unsigned int ob_refcnt; \
  struct _typeobject *ob_type;

typedef struct {
  OB_HEAD
} object;

typedef struct {
  OB_HEAD
  object *(*nb_add)(object *, object *);
  object *(*nb_subtract)(object *, object *);
  // ... function pointers
} number_methods;

typedef struct _typeobject {
  OB_VARHEAD
  char *tp_name;
  void (*tp_dealloc)(object *);
  void (*tp_print)(object *, FILE *, int);
  object *(*tp_getattr)(object *, char *);
  // ... more function pointers
} typeobject;
```

**After (C++ class-based):**
```cpp
namespace python {
namespace interpreter {

class PyObject {
protected:
  std::string type_name_;
  std::atomic<size_t> ref_count_{1};
  
public:
  PyObject(std::string_view name) : type_name_(name) {}
  virtual ~PyObject() = default;
  
  virtual void deallocate() { /* override in subclasses */ }
  virtual std::string repr() const = 0;
  virtual void print(std::ostream& os, int flags = 0) const = 0;
  virtual int compare(const PyObject& other) const;
  
  std::string_view type() const { return type_name_; }
  size_t ref_count() const { return ref_count_.load(); }
};

class PyNumberMethods {
public:
  virtual ~PyNumberMethods() = default;
  virtual PythonPtr<PyObject> add(PythonPtr<PyObject> other) = 0;
  virtual PythonPtr<PyObject> subtract(PythonPtr<PyObject> other) = 0;
  virtual PythonPtr<PyObject> multiply(PythonPtr<PyObject> other) = 0;
  virtual PythonPtr<PyObject> divide(PythonPtr<PyObject> other) = 0;
  virtual PythonPtr<PyObject> remainder(PythonPtr<PyObject> other) = 0;
  virtual PythonPtr<PyObject> power(PythonPtr<PyObject> other) = 0;
  virtual PythonPtr<PyObject> negate() = 0;
  virtual PythonPtr<PyObject> positive() = 0;
};

class PySequenceMethods {
public:
  virtual ~PySequenceMethods() = default;
  virtual size_t length() const = 0;
  virtual PythonPtr<PyObject> concat(PythonPtr<PyObject> other) = 0;
  virtual PythonPtr<PyObject> repeat(int count) = 0;
  virtual PythonPtr<PyObject> item(int index) = 0;
  virtual PythonPtr<PyObject> slice(int start, int end) = 0;
  virtual void set_item(int index, PythonPtr<PyObject> value) = 0;
  virtual void set_slice(int start, int end, PythonPtr<PyObject> value) = 0;
};

class PyMappingMethods {
public:
  virtual ~PyMappingMethods() = default;
  virtual size_t length() const = 0;
  virtual PythonPtr<PyObject> subscript(PythonPtr<PyObject> key) = 0;
  virtual void set_subscript(PythonPtr<PyObject> key, PythonPtr<PyObject> value) = 0;
};

class PyType : public PyObject {
public:
  PyType(std::string_view name,
         size_t basic_size,
         size_t item_size = 0)
    : PyObject(name),
      basic_size_(basic_size),
      item_size_(item_size) {}
  
  virtual ~PyType() = default;
  
  size_t basic_size() const { return basic_size_; }
  size_t item_size() const { return item_size_; }
  
  std::unique_ptr<PyNumberMethods> number_methods;
  std::unique_ptr<PySequenceMethods> sequence_methods;
  std::unique_ptr<PyMappingMethods> mapping_methods;
  
private:
  size_t basic_size_;
  size_t item_size_;
};

} // namespace interpreter
} // namespace python
```

## Phase 2: Container Modernization

### 2.1 Collections Replacement

| Old C Macro | New C++ | File |
|------------|---------|------|
| struct/array | `std::vector<>` | listobject.hpp → listobject.hpp |
| char* | `std::string` | stringobject.hpp → stringobject.hpp |
| malloc chain | `std::map<>` | dictobject.hpp → dictobject.hpp |
| tuple struct | `std::tuple<>` | tupleobject.hpp → tupleobject.hpp |

### 2.2 String Handling

Replace all `char*` with `std::string` and `std::string_view`:
- Use `std::string` for mutable storage
- Use `std::string_view` for parameters (zero-copy)
- Use `std::format()` (C++20) for string formatting

## Phase 3: Exception Safety

### 3.1 RAII Principles
- Every resource acquisition is a constructor
- Every resource release is a destructor
- Use scope-based cleanup

### 3.2 Error Handling
Replace C-style error codes with:
- `std::optional<T>` for nullable returns
- `std::expected<T, E>` (C++23) for error codes
- C++26 contracts for preconditions/postconditions

## Phase 4: Advanced C++26 Features

### 4.1 Modules
```cpp
// Python interpreter module
export module python:interpreter;

export namespace python {
  namespace interpreter {
    class PyObject { /* ... */ };
    class PyType : public PyObject { /* ... */ };
    // ... public API
  }
}
```

### 4.2 Contracts (C++26)
```cpp
class PyObject {
public:
  [[pre: other != nullptr]]
  int compare(const PyObject& other) const;
  
  [[post: return_value >= 0]]
  size_t get_size() const;
};
```

### 4.3 Ranges
```cpp
auto filter_objects(const std::vector<PythonPtr<PyObject>>& objects,
                   std::predicate<PythonPtr<PyObject>> auto pred) {
  namespace rng = std::ranges;
  return objects | rng::views::filter(pred);
}
```

### 4.4 Formatting (C++20+)
```cpp
std::string debug_info(const PyObject& obj) {
  return std::format("<{} object at {:p}>", obj.type(), &obj);
}
```

## Phase 5: Subsystem Modernization

### 5.1 Core Object Types (Priority Order)
1. **NoneType** (simplest) → `PyNone` class
2. **IntObject** → `PyInteger` class using `long long`
3. **FloatObject** → `PyFloat` class using `double`
4. **StringObject** → `PyString` class using `std::string`
5. **TupleObject** → `PyTuple` class using `std::vector<>`
6. **ListObject** → `PyList` class with dynamic array
7. **DictObject** → `PyDict` class using `std::map<>`
8. **TypeObject** → `PyType` class (inheritance)

### 5.2 Execution Engine
- **ceval.cpp** → Migrate VM to class-based design
- Replace function-pointer dispatch with virtual methods
- Use `std::variant<>` for opcode dispatch
- Implement coroutines for yield/async support

### 5.3 Module System
- Replace `moduleobject.c` with modern module loader
- Use `std::map<string, PythonPtr<PyObject>>` for module registry
- Implement dynamic module resolution

## Implementation Guidelines

### 1. Compilation Model
- **Transitional**: Link old .o files with new .cpp files for 1-2 phases
- **Full C++26**: Complete recompilation once subsystems are modernized
- Use C++26 (std=c++2c) compiler flag
- Enable all warnings: `-Wall -Wextra -Wpedantic`

### 2. Code Patterns

**Old Pattern (reference counting):**
```c
object *x = make_something();
INCREF(x);
do_work(x);
DECREF(x);
```

**New Pattern (RAII):**
```cpp
auto x = make_something();  // shared_ptr, automatic ref counting
do_work(x);  // No manual INCREF/DECREF needed
// x destroyed when scope ends
```

### 3. Testing Strategy
- Preserve all existing test cases
- Add new tests for C++ features
- Use Compiler Explorer (godbolt) for quick validation
- Benchmark: Ensure C++26 version is ≥ performance of original C

### 4. Documentation
- Document each class's purpose and invariants
- Use Doxygen comments
- Create migration guide for each file

## Validation Checklist

- [ ] All 27K lines properly modernized
- [ ] Existing test suite passes 100%
- [ ] No memory leaks (Valgrind/AddressSanitizer)
- [ ] Zero manual ref counting bugs
- [ ] All C++26 warnings resolved
- [ ] Performance ≥ original C implementation
- [ ] Code coverage maintained
- [ ] All subsystems documented

## Estimated Timeline
- Phase 1 (Foundation): 2-3 days
- Phase 2 (Containers): 2-3 days
- Phase 3 (Exception Safety): 1-2 days
- Phase 4 (Advanced Features): 1-2 days
- Phase 5 (Subsystems): 5-7 days
- **Total: ~2-3 weeks for full modernization**

## Key Files to Migrate (Priority)

1. `pgenheaders.hpp` - System includes
2. `malloc.hpp` - Memory management
3. `PROTO.hpp` - Function prototypes
4. `object.hpp` - Core object model
5. `objimpl.hpp` - Object implementation
6. `intobject.hpp/cpp` - Integer type
7. `stringobject.hpp/cpp` - String type
8. `listobject.hpp/cpp` - List type
9. `dictobject.hpp/cpp` - Dictionary type
10. `ceval.cpp` - Evaluation engine

---

**Version:** 1.0  
**Date:** 2024-12-11  
**Status:** Strategy Document Ready for Implementation
