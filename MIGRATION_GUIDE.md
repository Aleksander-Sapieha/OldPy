# Python Interpreter Modernization: Migration Guide

## Quick Start

This guide shows how to convert C-style Python object implementations to modern C++26.

---

## Part 1: Reference Counting Transformation

### Old C Pattern (1991)

```c
/* OLD: Manual reference counting with macros */
#include "object.h"

typedef struct {
    OB_HEAD
    long ob_ival;
} intobject;

intobject *
newintobject(ival)
    long ival;
{
    intobject *op = NEWOBJ(intobject, &Inttype);
    op->ob_ival = ival;
    return (object *)op;
}

void
int_dealloc(op)
    intobject *op;
{
    DEL(op);
}

object *
int_add(a, b)
    intobject *a;
    object *b;
{
    intobject *bp;
    long x, y, z;
    
    if (!is_intobject(b)) {
        err_setstr(TypeError, "bad operand type for +");
        return NULL;
    }
    bp = (intobject *)b;
    x = a->ob_ival;
    y = bp->ob_ival;
    z = x + y;
    return newintobject(z);
}

static number_methods int_as_number = {
    int_add,
    int_subtract,
    int_multiply,
    int_divide,
    // ... more function pointers
};

static typeobject Inttype = {
    OB_HEAD_INIT(&Typetype)
    "int",
    sizeof(intobject),
    0,
    int_dealloc,
    0,  /* print */
    0,  /* getattr */
    0,  /* setattr */
    int_compare,
    int_repr,
    &int_as_number,
    // ... more members
};
```

**Problems with this approach:**
- Manual memory management (malloc/free)
- No automatic cleanup - must call DEL() explicitly
- Error-prone reference counting - easy to leak or double-free
- Function pointers in structs - no type safety
- No inheritance - all logic duplicated in each type
- Macros obscure actual structure layout
- No exception safety

### New C++26 Pattern

```cpp
/* NEW: RAII with automatic memory management */
#include "object_modern.hpp"
#include "objimpl_modern.hpp"

// Using the PyInteger example from MODERNIZATION_EXAMPLES.hpp
class PyInteger final : public PyObject {
private:
    long long value_;
    
public:
    explicit PyInteger(long long val) : value_(val) {}
    
    std::string_view type_name() const noexcept override {
        return "int";
    }
    
    [[nodiscard]] std::string repr() const override {
        return std::format("{}", value_);
    }
    
    [[nodiscard]] int compare(const PyObject& other) const noexcept override {
        try {
            auto& other_int = dynamic_cast<const PyInteger&>(other);
            return (value_ < other_int.value_) ? -1 :
                   (value_ > other_int.value_) ? 1 : 0;
        } catch (const std::bad_cast&) {
            return 1;
        }
    }
    
    [[nodiscard]] long long value() const noexcept { return value_; }
    
    static PyPtr<PyInteger> create(long long val) {
        return make_python_object<PyInteger>(val);
    }
    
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
    
    // ... other operations
};

// Usage
auto a = PyInteger::create(10);        // Automatic allocation
auto b = PyInteger::create(20);        // Automatic allocation
auto c = a->add(b);                    // Returns PyPtr<PyObject>
// No need to DECREF - automatic cleanup when scope ends!
```

**Benefits:**
✓ Automatic memory management via shared_ptr
✓ Exception-safe - no memory leaks on errors
✓ Type-safe - virtual methods instead of function pointers
✓ Inheritance - share common logic
✓ Clear ownership - shared_ptr semantics explicit
✓ No reference counting bugs - std::shared_ptr handles it
✓ Compiler enforces cleanup

---

## Part 2: Type System Transformation

### Old C Pattern: Struct Embedding

```c
/* OLD: Every type repeats OB_HEAD and OB_VARHEAD */

typedef struct {
    OB_HEAD
    char *ob_sval;
} stringobject;

typedef struct {
    OB_VARHEAD
    PyObject **ob_item;
} listobject;

typedef struct {
    OB_VARHEAD
    PyObject **ob_item;  /* items in tuple */
} tupleobject;
```

**Problems:**
- Massive code duplication
- Manual pointer management for arrays
- No type hierarchy or polymorphism
- Each type must implement all operations manually
- No shared base functionality

### New C++26 Pattern: Class Hierarchy

```cpp
/* NEW: Proper inheritance with shared base functionality */

// Base class
class PyObject : public std::enable_shared_from_this<PyObject> {
public:
    virtual ~PyObject() = default;
    
    // Common interface for all types
    virtual std::string_view type_name() const noexcept = 0;
    [[nodiscard]] virtual std::string repr() const = 0;
    virtual void print(std::ostream& os, PrintFlags flags = 0) const { ... }
    [[nodiscard]] virtual int compare(const PyObject& other) const noexcept { ... }
};

// Variable-size container base
class PyVarObject : public PyObject {
public:
    [[nodiscard]] virtual size_t size() const noexcept = 0;
    [[nodiscard]] bool is_empty() const noexcept { return size() == 0; }
};

// Concrete types inherit and specialize
class PyString final : public PyVarObject {
private:
    std::string value_;
    
public:
    explicit PyString(std::string_view str = "") : value_(str) {}
    
    std::string_view type_name() const noexcept override { return "str"; }
    [[nodiscard]] size_t size() const noexcept override { return value_.size(); }
    [[nodiscard]] std::string repr() const override {
        return std::format("'{}'", value_);
    }
};

class PyList final : public VarObjectContainer<PyPtr<PyObject>> {
public:
    std::string_view type_name() const noexcept override { return "list"; }
};
```

**Benefits:**
✓ Code reuse via inheritance
✓ Polymorphic behavior - virtual methods
✓ Each type focuses on what's unique
✓ Compile-time type checking
✓ Standard std::vector for array management

---

## Part 3: Error Handling Transformation

### Old C Pattern: Error Codes

```c
/* OLD: Error-prone manual error handling */

int
dict_ass_sub(mp, key, value)
    dictobject *mp;
    object *key, *value;
{
    long hash;
    
    if (!is_dictobject(mp)) {
        err_setstr(TypeError, "dict.ass_sub() argument 1 must be a dict");
        return -1;
    }
    
    hash = hashobject(key);
    if (hash == -1)
        return -1;  // Error already set
    
    if (value == NULL) {
        // Delete key
        // ...
        return 0;
    }
    
    // Check capacity, resize if needed
    if (mp->ma_used >= mp->ma_size / 2) {
        if (dictresize(mp) != 0)
            return -1;  // Error already set
    }
    
    // Insert
    return 0;
}

// Caller must check every return value
dictobject *d = newdictobject();
if (d == NULL) {
    // Handle error
}
object *key = newstringobject("foo");
if (key == NULL) {
    DECREF(d);
    // Handle error
}
object *val = newintobject(42);
if (val == NULL) {
    DECREF(key);
    DECREF(d);
    // Handle error
}
if (dict_ass_sub((dictobject *)d, key, val) != 0) {
    DECREF(key);
    DECREF(val);
    DECREF(d);
    // Handle error
    return NULL;
}
DECREF(key);
DECREF(val);
// d still referenced
```

**Problems:**
- Tedious error checking
- Easy to forget DECREF on error path
- Error state global (not thread-safe)
- Must manually track all allocations
- Boilerplate distracts from logic

### New C++26 Pattern: Exceptions

```cpp
/* NEW: Exception-based error handling with RAII */

class PyDict final : public PyObject {
private:
    std::map<std::string, PyPtr<PyObject>> items_;
    
public:
    // No return code needed - exceptions propagate
    void set_item(std::string_view key, PyPtr<PyObject> value) {
        if (!value) throw ValueError("Cannot store None");
        items_[std::string(key)] = value;
    }
    
    [[nodiscard]] PyPtr<PyObject> get_item(std::string_view key) const {
        auto it = items_.find(std::string(key));
        if (it == items_.end()) {
            throw KeyError(std::format("Key '{}' not found", key));
        }
        return it->second;  // Returns shared_ptr - automatic ref count
    }
};

// Caller code is clean and simple
try {
    auto d = make_object<PyDict>();
    auto key = PyString::create("foo");
    auto val = PyInteger::create(42);
    
    d->set_item("foo", val);  // No return code to check
    auto result = d->get_item("foo");  // No INCREF/DECREF needed
    
    // Everything cleaned up automatically
} catch (const python::interpreter::PythonError& e) {
    std::cerr << "Error: " << e.what() << std::endl;
    // All shared_ptr objects destroyed automatically
}
```

**Benefits:**
✓ Clean, readable code
✓ Automatic cleanup on exceptions
✓ No manual DECREF needed
✓ Strong exception safety
✓ Zero boilerplate
✓ Type-safe error information

---

## Part 4: Container Management Transformation

### Old C Pattern: Manual Arrays

```c
/* OLD: malloc/realloc/free for arrays */

typedef struct {
    OB_VARHEAD
    PyObject **ob_item;  /* Pointer to malloc'd space */
} listobject;

listobject *
newlistobject(size)
    int size;
{
    listobject *op = NEWOBJ(listobject, &Listtype);
    if (op == NULL)
        return NULL;
    
    op->ob_item = (object **)NEW(object, size);  /* Might be NULL */
    op->ob_size = size;
    return op;
}

int
list_ass_item(op, i, v)
    listobject *op;
    int i;
    object *v;
{
    if (i < 0 || i >= op->ob_size) {
        err_setstr(IndexError, "list assignment index out of range");
        return -1;
    }
    XDECREF(op->ob_item[i]);
    op->ob_item[i] = v;
    return 0;
}
```

**Problems:**
- Bounds checking required manually
- Must handle reallocation
- No standard library support
- Error-prone size tracking

### New C++26 Pattern: STL Containers

```cpp
/* NEW: Use std::vector with automatic bounds checking */

class PyList final : public VarObjectContainer<PyPtr<PyObject>> {
public:
    std::string_view type_name() const noexcept override { return "list"; }
    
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
};

// Usage
auto lst = make_object<PyList>();
lst->append(PyInteger::create(1));
lst->append(PyInteger::create(2));
lst->append(PyInteger::create(3));

// Safe indexing - throws if out of bounds
auto item = lst->get_item(0);  // Returns PyInteger

// Iteration
for (const auto& obj : lst->items()) {
    obj->print(std::cout);
}
```

**Benefits:**
✓ Automatic bounds checking
✓ Automatic memory management
✓ Automatic resizing
✓ Standard algorithms support
✓ Exception-safe

---

## Part 5: Checklist for Converting Each File

For each source file you're modernizing, follow this checklist:

### Step 1: Create Modern Header
- [ ] Create `xxx_modern.hpp` with class definitions
- [ ] Inherit from `PyObject` or `PyVarObject`
- [ ] Convert function pointers to virtual methods
- [ ] Use `PyPtr<T>` instead of raw pointers
- [ ] Use C++ containers (vector, map, string)

### Step 2: Convert to Exceptions
- [ ] Remove all `return -1` / `return NULL` error codes
- [ ] Throw appropriate exceptions instead
- [ ] Remove manual error state management
- [ ] Add `noexcept` where appropriate

### Step 3: Implement Virtual Methods
- [ ] `type_name() -> std::string_view`
- [ ] `repr() -> std::string`
- [ ] `str() -> std::string` (optional, defaults to repr)
- [ ] `print(os, flags)` (optional)
- [ ] `compare(other) -> int`
- [ ] Any specific method tables

### Step 4: Add Factory Methods
- [ ] Add static `create()` method
- [ ] Use `make_python_object<T>()`
- [ ] Add validation in constructor if needed

### Step 5: Rewrite Tests
- [ ] Convert existing C tests to C++
- [ ] Add modern type tests
- [ ] Test exception paths
- [ ] Verify memory cleanup with ASAN

### Step 6: Validation
- [ ] Compiles with `-std=c++2c -Wall -Wextra -Wpedantic`
- [ ] All tests pass
- [ ] No memory leaks (Valgrind/ASAN)
- [ ] Performance comparable to original
- [ ] All edge cases covered

---

## Part 6: Example Conversion: intobject.c → PyInteger

### Original C (intobject.c)

```c
#include "object.h"
#include "intobject.h"
#include "stringobject.h"

typedef struct {
    OB_HEAD
    long ob_ival;
} intobject;

object *
int_add(a, b)
    intobject *a;
    object *b;
{
    if (!is_intobject(b)) {
        err_setstr(TypeError, "bad operand type for +");
        return NULL;
    }
    return newintobject(a->ob_ival + ((intobject *)b)->ob_ival);
}

object *
int_repr(op)
    intobject *op;
{
    char buf[20];
    long v = op->ob_ival;
    if (v < 0)
        sprintf(buf, "%ld", v);
    else
        sprintf(buf, "%ld", v);
    return newstringobject(buf);
}

static number_methods int_as_number = {
    int_add,
    int_subtract,
    int_multiply,
    int_divide,
    int_rem,
    int_pow,
    int_neg,
    int_pos,
};

static typeobject Inttype = {
    OB_HEAD_INIT(&Typetype)
    "int",
    sizeof(intobject),
    0,
    int_dealloc,
    0,
    0,
    0,
    int_compare,
    int_repr,
    &int_as_number,
};
```

### Modernized C++ (from MODERNIZATION_EXAMPLES.hpp)

```cpp
#include "object_modern.hpp"
#include "objimpl_modern.hpp"
#include <format>

class PyInteger final : public PyObject {
private:
    long long value_;
    
public:
    explicit PyInteger(long long val) : value_(val) {}
    
    std::string_view type_name() const noexcept override {
        return "int";
    }
    
    [[nodiscard]] std::string repr() const override {
        return std::format("{}", value_);
    }
    
    [[nodiscard]] int compare(const PyObject& other) const noexcept override {
        try {
            auto& other_int = dynamic_cast<const PyInteger&>(other);
            return (value_ < other_int.value_) ? -1 :
                   (value_ > other_int.value_) ? 1 : 0;
        } catch (const std::bad_cast&) {
            return 1;
        }
    }
    
    [[nodiscard]] long long value() const noexcept { return value_; }
    
    static PyPtr<PyInteger> create(long long val) {
        return make_python_object<PyInteger>(val);
    }
    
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
    
    // ... other operations (multiply, divide, etc.)
};
```

### Key Changes:
1. **Struct → Class**: `intobject` → `PyInteger`
2. **Manual refcounting → shared_ptr**: NEWREF/DECREF removed
3. **Function pointers → Virtual methods**: `int_add` becomes `add()`
4. **Return codes → Exceptions**: `return NULL` becomes `throw`
5. **sprintf → std::format**: Type-safe formatting
6. **PROTO → Modern syntax**: Function declarations without macros
7. **Explicit factory**: `newintobject()` → `PyInteger::create()`

---

## Part 7: Performance Considerations

### Optimization Flags

```bash
# Compile modern C++26 code
g++ -std=c++2c -O3 -march=native \
    -Wall -Wextra -Wpedantic \
    -fno-rtti -fno-exceptions \  # Only if no exceptions needed
    -flto \                       # Link-time optimization
    -march=native \
    source.cpp -o output
```

### Memory Layout

The modern version may use slightly more memory due to:
- `std::shared_ptr` overhead (2 pointers vs 1 ref count)
- Control block allocation (but can be eliminated with `make_shared`)
- BUT: Eliminates buffer overruns and use-after-free

### Benchmarking

```cpp
#include <chrono>
#include <benchmark/benchmark.h>

void bench_integer_creation(benchmark::State& state) {
    for (auto _ : state) {
        auto x = PyInteger::create(42);
        benchmark::DoNotOptimize(x);
    }
}
BENCHMARK(bench_integer_creation);

void bench_integer_add(benchmark::State& state) {
    auto a = PyInteger::create(10);
    auto b = PyInteger::create(20);
    
    for (auto _ : state) {
        auto c = a->add(b);
        benchmark::DoNotOptimize(c);
    }
}
BENCHMARK(bench_integer_add);
```

---

## Part 8: Integration Strategy

### Phase 1: Coexistence
- Keep old headers, create modern versions alongside
- Gradual conversion by subsystem
- Old code can call new code through adapters

### Phase 2: Adapters
```cpp
/* Bridge between old and new code */
namespace py::compat {
  
// Convert old object* to PyPtr<PyObject>
inline PyPtr<PyObject> wrap_old_object(object* old_obj) {
    if (!old_obj) return nullptr;
    // ... conversion logic
    return py_ptr;
}

// Convert PyPtr<PyObject> to old object*
inline object* unwrap_to_old(PyPtr<PyObject> py_ptr) {
    if (!py_ptr) return NULL;
    // ... conversion logic
    return raw_ptr;
}

}
```

### Phase 3: Full Migration
- Recompile all subsystems
- Remove compatibility layer
- Optimize with C++26 features

---

## Troubleshooting

### Common Issues

**Q: How to handle the old `typeobject` struct?**

```cpp
// Old pattern
typedef struct _typeobject {
    OB_VARHEAD
    char *tp_name;
    // ... many function pointers
} typeobject;

// New pattern
class PyType : public PyVarObject {
public:
    explicit PyType(std::string_view name, ...);
    
    std::unique_ptr<PyNumberMethods> number_methods;
    std::unique_ptr<PySequenceMethods> sequence_methods;
    std::unique_ptr<PyMappingMethods> mapping_methods;
};
```

**Q: How to replace `INCREF`/`DECREF`?**

```cpp
// OLD
object *x = newintobject(42);
INCREF(x);
do_work(x);
DECREF(x);

// NEW - just use shared_ptr, no manual management needed
auto x = PyInteger::create(42);
do_work(x);  // Automatic ref counting via shared_ptr
// Cleanup automatic when scope ends
```

**Q: How to handle None/NULL?**

```cpp
// OLD
object *x = NULL;
if (x == NULL) { /* handle */ }

// NEW
PyPtr<PyObject> x = nullptr;  // shared_ptr can be null
if (!x) { /* handle */ }

// Or use Python's None
auto none = PyNone::instance();
```

---

## Resources

- **C++26 Standard**: iso.org/C++
- **Python Type System**: docs.python.org/3/c-api/
- **Modern C++**: cppreference.com
- **RAII Pattern**: cppreference.com/w/cpp/language/raii
- **Smart Pointers**: cppreference.com/w/cpp/memory

---

**Next Steps:**
1. Start with `intobject.c` (simplest)
2. Move to `stringobject.c` (uses containers)
3. Convert `listobject.c` and `dictobject.c` (complex)
4. Modernize evaluation engine (`ceval.c`)
5. Full system test and optimization

**Status:** Migration guide complete. Ready for phase-by-phase implementation.
