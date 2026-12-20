# Pigeon Pulse

A Simple UnitTesting Framework written in C++ for C++

Needs C++20 and CMake 3.21.

# Adding it to a project

Add this repository as a subdirectory (for example as a git submodule):

```cmake
add_subdirectory(vendor/PigeonPulse)

add_executable(my_tests my_tests.cpp)
target_link_libraries(my_tests PRIVATE PigeonPulse::Main)

enable_testing()
add_test(NAME my_tests COMMAND my_tests)
```

`PigeonPulse::Main` provides a `main()` which runs all registered tests, prints a report and
returns a non-zero exit code if a test failed. Link `PigeonPulse::PigeonPulse` instead to write
your own.

# Example Usage

```c++
#include "PigeonPulse.hpp"

#include <stdexcept>
#include <string>

namespace {

struct Parsing : PigeonPulse::Testable {
    Parsing() : Testable("parsing numbers") {}

    void run() override {
        ASSERT_EQ(std::stoi("42"), 42);
        ASSERT_THROW(std::stoi("pigeon"), std::invalid_argument);
    }
} parsing;

const bool registered = [] {
    PigeonPulse::TestController::addTestCollection("strings").addTest(&parsing);
    return true;
}();

} // namespace
```

# Documentation

```sh
cmake -B build-docs -DBUILD_DOCS_ONLY=ON
cmake --build build-docs --target docs
```

The start page is `build-docs/docs/html/index.html`.

# Working on Pigeon Pulse

```sh
cmake -B build
cmake --build build
ctest --test-dir build
```

Check the formatting with clang-format 22 or newer:

```sh
clang-format --dry-run --Werror $(git ls-files '*.hpp' '*.cpp')
```

The tests of the framework are only built when Pigeon Pulse is the top level project.
Configure with `-DPIGEON_PULSE_COVERAGE=ON` and build the `coverage` target for a coverage report.
