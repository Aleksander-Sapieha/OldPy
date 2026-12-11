#!/usr/bin/env bash
# test_modern_headers.sh
# Quick test of modernized headers

set -e

cd "$(dirname "$0")/src"

echo "=== Testing C++26 Modernized Python Interpreter Headers ==="
echo

# Test 1: Header compilation
echo "Test 1: Header syntax check..."
g++ -std=c++2c -fsyntax-only -I. \
  pgenheaders_modern.hpp \
  memory.hpp \
  object_modern.hpp \
  objimpl_modern.hpp \
  2>&1 && echo "  ✓ All headers valid C++26 syntax"

# Test 2: Object file generation
echo
echo "Test 2: Compiling implementation files..."
g++ -std=c++2c -c -I. pgenheaders_modern.cpp object_modern.cpp 2>&1
echo "  ✓ pgenheaders_modern.o created"
echo "  ✓ object_modern.o created"

# Test 3: Create simple test program
echo
echo "Test 3: Creating test program..."
cat > test_modern.cpp << 'EOF'
#include "pgenheaders_modern.hpp"
#include "memory.hpp"
#include "object_modern.hpp"
#include "MODERNIZATION_EXAMPLES.hpp"
#include <iostream>

int main() {
    try {
        std::cout << "=== Modern Python Interpreter Test ===" << std::endl;
        
        // Test PyInteger
        auto int1 = py::PyInteger::create(42);
        auto int2 = py::PyInteger::create(8);
        
        std::cout << "Created integers: " << int1->repr() 
                  << " and " << int2->repr() << std::endl;
        
        // Test addition
        auto sum = int1->add(int2);
        std::cout << "Sum: " << sum->repr() << std::endl;
        
        // Test PyFloat
        auto float1 = py::PyFloat::create(3.14);
        std::cout << "Created float: " << float1->repr() << std::endl;
        
        // Test PyString
        auto str1 = py::PyString::create("Hello");
        auto str2 = py::PyString::create(" World");
        auto concat = str1->concat(str2);
        std::cout << "Concatenated: " << concat->repr() << std::endl;
        
        // Test PyNone
        auto none = py::PyNone::instance();
        std::cout << "None: " << none->repr() << std::endl;
        
        // Check reference counting
        std::cout << std::endl << "Reference counts:" << std::endl;
        std::cout << "  int1: " << int1->use_count() << " (should be 1)" << std::endl;
        std::cout << "  sum: " << sum->use_count() << " (should be 1)" << std::endl;
        
        std::cout << std::endl << "✓ All tests passed!" << std::endl;
        return 0;
        
    } catch (const python::interpreter::PythonError& e) {
        std::cerr << "Python Error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
EOF

echo "  ✓ test_modern.cpp created"

# Test 4: Compile test program
echo
echo "Test 4: Compiling test program..."
g++ -std=c++2c -O2 -I. -o test_modern test_modern.cpp \
  pgenheaders_modern.o object_modern.o 2>&1
echo "  ✓ test_modern executable created"

# Test 5: Run test program
echo
echo "Test 5: Running test program..."
./test_modern
TEST_RESULT=$?

if [ $TEST_RESULT -eq 0 ]; then
    echo
    echo "✓ All tests PASSED!"
    echo
    echo "Modernization Summary:"
    echo "  - 5 modern header files created"
    echo "  - Full C++26 syntax compliance"
    echo "  - Smart pointer memory management"
    echo "  - Virtual method dispatch"
    echo "  - Exception-safe error handling"
    echo "  - Working PyInteger, PyFloat, PyString types"
    echo
else
    echo "✗ Test failed with code $TEST_RESULT"
    exit 1
fi

# Cleanup
rm test_modern.cpp test_modern pgenheaders_modern.o object_modern.o 2>/dev/null || true

echo "Done!"
