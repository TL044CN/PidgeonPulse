# Pigeon Pulse

A Simple UnitTesting Framework written in C++ for C++

Needs C++20 and CMake 3.21.

# Quick Start

Add this repository to your project, for example as a Git submodule in `vendor/PigeonPulse`.

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.21)
project(my_project LANGUAGES CXX)

set(PIGEON_PULSE_DIR vendor/PigeonPulse CACHE PATH "Directory of PigeonPulse")
add_subdirectory(${PIGEON_PULSE_DIR} pigeonpulse)

add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE PigeonPulse::Main)

enable_testing()
add_test(NAME my_tests COMMAND my_tests)
```

`tests.cpp`:

```c++
#include "PigeonPulse.hpp"

#include <stdexcept>
#include <string>
#include <vector>

TEST(strings, parsesNumbers) {
    ASSERT_EQ(std::stoi("42"), 42);
    ASSERT_THROW(std::stoi("pigeon"), std::invalid_argument);
}

struct Flock : PigeonPulse::Testable {
    std::vector<std::string> pigeons;

    void setup() override { pigeons = {"Ada", "Grace"}; }
};

TEST_F(Flock, hasTwoPigeons) { ASSERT_EQ(pigeons.size(), 2); }

TEST_F(Flock, canGrow) {
    pigeons.push_back("Alan");
    ASSERT_EQ(pigeons.back(), "Alan");
}
```

```sh
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Command Line

```sh
./my_tests --list                        # print the test names
./my_tests --filter 'Flock.*'            # run some tests
./my_tests --junit reports/tests.xml     # also write a JUnit XML report
```

The guides in `docs/` describe fixtures, all assertions, the options, the reports and your own `main()`.

# Install

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DPIGEON_PULSE_BUILD_TESTS=OFF
cmake --build build
sudo cmake --install build
```

Then use `find_package(PigeonPulse CONFIG REQUIRED)` and link `PigeonPulse::Main`.
The build system guide describes the installed files and several versions.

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
