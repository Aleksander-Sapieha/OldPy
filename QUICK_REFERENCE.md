# Quick Reference: Old → New Transformations

## Macro Replacements

| Old (C) | New (C++26) | Notes |
|---------|-----------|-------|
| `PROTO(x)` | Modern syntax (no macro) | C++26 always has prototypes |
| `NEWOBJ(type, obj)` | `make_object<Type>()` | Smart pointer allocation |
| `NEWVAROBJ(type, obj, n)` | `make_varobj<Type>(n)` | Variable-size allocation |
| `NEW(type, n)` | `Memory::allocate<T>(n)` | Exception-based allocation |
| `DEL(p)` | Auto cleanup | Automatic via shared_ptr |
| `INCREF(op)` | Auto-increment | Implicit in shared_ptr |
| `DECREF(op)` | Auto-decrement | Implicit in shared_ptr |
| `XDECREF(op)` | Null-safe | Automatic in shared_ptr |
| `OB_HEAD` | Inherit from PyObject | Member variables |
| `OB_VARHEAD` | Inherit from PyVarObject | Member variables |

## Type System Transformations

| Old (C) | New (C++26) | Location |
|---------|-----------|----------|
| `struct object` | `class PyObject` | object_modern.hpp |
| `struct _typeobject` | `class PyType` | object_modern.hpp |
| `typeobject Inttype` | `PyType int_type(...)` | intobject_modern.cpp |
| Function ptr arrays | Virtual methods | object_modern.hpp |
| `number_methods` struct | `PyNumberMethods` class | object_modern.hpp |
| `sequence_methods` struct | `PySequenceMethods` class | object_modern.hpp |
| `mapping_methods` struct | `PyMappingMethods` class | object_modern.hpp |

## Error Handling Transformations

| Old (C) | New (C++26) | Example |
|---------|-----------|---------|
| `return NULL` | `throw PythonError(...)` | `throw ValueError("division by zero")` |
| `return -1` | Exception thrown | No return code needed |
| `err_setstr()` | C++ exception | Automatically propagates |
| Error checking in caller | Try/catch blocks | Clean error handling |
| Manual cleanup on error | RAII cleanup | Automatic via smart pointers |
| Global error state | Exception object | Type-safe, thread-safe |

## Memory Management Transformations

```
OLD (C):                          NEW (C++26):
--------------------------------  --------------------------------
object *x = malloc(size);         PyPtr<PyObject> x = 
                                  make_python_object<Type>();

INCREF(x);                        // Not needed - shared_ptr
                                  // handles ref counting

use_object(x);                    use_object(x);

DECREF(x);                        // Not needed - automatic
                                  // cleanup when x goes out
                                  // of scope

// Caller must remember all DECREFs  // Compiler enforces cleanup!
```

## Container Transformations

| Old (C) | New (C++26) | Benefit |
|---------|-----------|---------|
| `char *` buffer | `std::string` | Automatic memory, length tracking |
| Manual array in struct | `std::vector<T>` | Dynamic sizing, bounds checking |
| `int *array` | `std::vector<int>` | RAII, exception-safe |
| Malloc'd hash table | `std::map<K, V>` | Balanced tree, logarithmic lookup |
| Hand-coded iteration | Range-based for loops | Cleaner, safer |

## Object Comparison

```
OLD (C):
---------
int cmpobject(a, b) {
    if (is_intobject(a) && is_intobject(b))
        return int_compare(a, b);
    else if (is_stringobject(a) && is_stringobject(b))
        return string_compare(a, b);
    // ... dozens of cases
}

NEW (C++26):
-----------
// Virtual method - compiler dispatches
int result = obj_a->compare(*obj_b);

// Or use operator overloading
bool equal = objects_equal(a, b);  // Wrapper function
```

## String Handling

```
OLD (C):
---------
char buf[1000];
sprintf(buf, "value is %d", x);  // Unsafe!
object *str = newstringobject(buf);

NEW (C++26):
-----------
auto str = PyString::create(
    std::format("value is {}", x)  // Type-safe, bounds-checked
);
```

## Class Conversion Template

```cpp
// ORIGINAL C (struct-based)
typedef struct {
    OB_HEAD
    char *data;
    int size;
} MyObject;

// MODERNIZED C++ (class-based)
class MyObject : public PyVarObject {
private:
    std::string data_;
    
public:
    explicit MyObject(std::string_view s = "") : data_(s) {}
    
    std::string_view type_name() const noexcept override {
        return "myobject";
    }
    
    [[nodiscard]] std::string repr() const override {
        return std::format("MyObject('{}')", data_);
    }
    
    [[nodiscard]] size_t size() const noexcept override {
        return data_.size();
    }
    
    std::string_view data() const noexcept { return data_; }
};
```

## Exception Hierarchy

```cpp
namespace python::interpreter {
    // Base exception
    class PythonError : public std::exception { ... };
    
    // Specific exceptions (Python semantics)
    class MemoryError : public PythonError { ... };
    class TypeError : public PythonError { ... };
    class ValueError : public PythonError { ... };
    class AttributeError : public PythonError { ... };
    class KeyError : public PythonError { ... };
    class IndexError : public PythonError { ... };
}
```

## Smart Pointer Usage

```cpp
// Use these type aliases consistently:
using PyPtr<T> = std::shared_ptr<T>;

// Create objects:
auto obj = make_python_object<PyInteger>(42);  // Returns PyPtr<PyInteger>

// Pass around:
void process(PyPtr<PyObject> obj) {
    // obj is shared - no INCREF/DECREF needed
}

// Store in collections:
std::vector<PyPtr<PyObject>> objects;
objects.push_back(PyInteger::create(1));  // Type-safe, automatic cleanup
```

## Factory Pattern

All Python object types should provide:

```cpp
class PyMyType : public PyObject {
public:
    // Static factory function
    static PyPtr<PyMyType> create(/* args */) {
        return make_python_object<PyMyType>(/* args */);
    }
};

// Usage:
auto obj = PyMyType::create(arg1, arg2);
```

## C++26 Features Used

| Feature | Purpose | Example |
|---------|---------|---------|
| **Namespaces** | Organization | `namespace python::interpreter {}` |
| **Classes/inheritance** | Type hierarchy | `class PyInteger : public PyObject {}` |
| **Virtual methods** | Polymorphism | `virtual std::string repr() const override` |
| **Smart pointers** | Memory management | `PyPtr<PyObject> = shared_ptr<PyObject>` |
| **Templates** | Type safety | `template<typename T> make_object<T>()` |
| **Concepts** | Compile-time constraints | `concept PythonObjectType` |
| **Contracts** | Preconditions/postconditions | `[[pre: ...]]`, `[[post: ...]]` |
| **std::format** | Type-safe formatting | `std::format("value: {}", x)` |
| **std::optional** | Nullable values | `std::optional<PyPtr<PyObject>>` |
| **std::vector** | Dynamic arrays | `std::vector<PyPtr<PyObject>>` |
| **std::map** | Dictionaries | `std::map<std::string, PyPtr<PyObject>>` |
| **std::string** | String storage | Instead of `char*` |
| **constexpr** | Compile-time values | `constexpr PrintFlags PRINT_RAW = 1` |
| **noexcept** | Exception-free functions | `bool is_equal() const noexcept` |

## Compilation Flags

```bash
# Recommended compilation
g++ -std=c++2c \
    -O3 \                          # Optimize
    -march=native \                # CPU-specific
    -Wall -Wextra -Wpedantic \     # All warnings
    -fsanitize=address \           # Memory errors
    -fno-rtti \                    # Optimize (optional)
    -flto \                        # Link-time optimization
    source.cpp -o output

# Alternative: Clang
clang++ -std=c++2c \
    -O3 -march=native \
    -Wall -Wextra -Wpedantic \
    -fsanitize=address,memory \
    source.cpp -o output
```

## Common Gotchas

### 1. Null checks
```cpp
// OLD
if (obj == NULL) { ... }

// NEW
if (!obj) { ... }  // shared_ptr is null-checkable
```

### 2. Ref counting
```cpp
// OLD - Manual and error-prone
INCREF(x);
do_work(x);
DECREF(x);

// NEW - Automatic
auto x = make_object<Type>(...);
do_work(x);  // No manual management needed
```

### 3. Function pointers
```cpp
// OLD
int (*compare_func)(object *, object *) = int_compare;

// NEW - Virtual methods
virtual int compare(const PyObject& other) const noexcept;
```

### 4. Static data
```cpp
// OLD
static typeobject IntType = {
    OB_HEAD_INIT(&Typetype),
    "int",
    // ... 20+ fields
};

// NEW - Lazy initialization
class PyType : public PyVarObject {
    // ... clean class definition
};
```

## Compilation Check

```bash
# Quick check that headers compile
g++ -std=c++2c -fsyntax-only \
    -I./src \
    pgenheaders_modern.hpp \
    memory.hpp \
    object_modern.hpp \
    objimpl_modern.hpp
```

---

**Use this quick reference while converting each file!**
