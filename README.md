# Pigeon Pulse

A Simple UnitTesting Framework written in C++ for C++

Needs C++20 and CMake 3.21.

# Quick Start

This `CMakeLists.txt` uses a PigeonPulse 4.3 that is installed on the system. If there is none,
it downloads PigeonPulse from GitHub. It needs CMake 3.24.

```cmake
cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    PigeonPulse
    GIT_REPOSITORY https://github.com/tl044cn/PigeonPulse.git
    GIT_TAG v4.3
    # search the system for an installed version 4.3 first, and only download if there is none
    FIND_PACKAGE_ARGS 4.3 CONFIG
)
FetchContent_MakeAvailable(PigeonPulse)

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
./my_tests --verbose                     # also list passed tests and times
./my_tests --progress                    # status line at the bottom of the terminal
./my_tests --simple                      # plain text for pipes and logs, report at the end
./my_tests --color=never                 # no colors (auto, always, never)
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

The Quick Start project then uses the installed library.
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
