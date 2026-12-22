# TernTest

A Simple UnitTesting Framework written in C++ for C++

Needs C++20 and CMake 3.21.

# Quick Start

This `CMakeLists.txt` uses a TernTest 4.5 that is installed on the system. If there is none,
it downloads TernTest from GitHub. It needs CMake 3.24.

```cmake
cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    TernTest
    GIT_REPOSITORY https://github.com/tl044cn/TernTest.git
    GIT_TAG v4.5
    # search the system for an installed version 4.5 first, and only download if there is none
    FIND_PACKAGE_ARGS 4.5 CONFIG
)
FetchContent_MakeAvailable(TernTest)

enable_testing()
add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE TernTest::Main)
# adds the CTest test my_tests and names the program my_tests.tern
tern_add_test(NAME my_tests COMMAND my_tests)
```

`tests.cpp`:

```c++
#include "Tern.hpp"

#include <stdexcept>
#include <string>
#include <vector>

TEST(strings, parsesNumbers) {
    ASSERT_EQ(std::stoi("42"), 42);
    ASSERT_THROW(std::stoi("tern"), std::invalid_argument);
}

struct Flock : Tern::Testable {
    std::vector<std::string> terns;

    void setup() override { terns = {"Ada", "Grace"}; }
};

TEST_F(Flock, hasTwoTerns) { ASSERT_EQ(terns.size(), 2); }

TEST_F(Flock, canGrow) {
    terns.push_back("Alan");
    ASSERT_EQ(terns.back(), "Alan");
}
```

```sh
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`tern_add_test()` takes the arguments of `add_test()`. It adds the CTest test `my_tests` and
names the program `build/my_tests.tern`. The build system guide describes the function.

For one JUnit XML report of all test programs, call `tern_merge_reports(OUTPUT report.xml)` before
`tern_add_test()`. `ctest` then writes `build/report.xml`.

## Command Line

```sh
./my_tests.tern --list                        # print the test names
./my_tests.tern --verbose                     # also list passed tests and times
./my_tests.tern --progress                    # status line at the bottom of the terminal
./my_tests.tern --simple                      # plain text for pipes and logs, report at the end
./my_tests.tern --color=never                 # no colors (auto, always, never)
./my_tests.tern --filter 'Flock.*'            # run some tests
./my_tests.tern --junit reports/tests.xml     # also write a JUnit XML report
```

The guides in `docs/` describe fixtures, all assertions, the options, the reports and your own `main()`.

## Zsh Completion

In zsh, Tab completes the options and the test names of programs whose name ends in `.tern`:

```sh
./build/my_tests.tern --filter <Tab>
```

To offer the test names, Tab runs the program with `--list`.

`cmake --install` installs the completion. zsh usually finds it by itself below `/usr` and `/usr/local`. For
a different prefix, or if you use the sources (`FetchContent` or a submodule), add one of these lines
to `~/.zshrc`, before the line that runs `compinit`. Then start a new shell.

```sh
fpath=(<prefix>/share/zsh/site-functions $fpath)   # installed into your own prefix
fpath=(<sources>/completions $fpath)               # sources, for example build/_deps/terntest-src
```

If your `~/.zshrc` does not run `compinit` yet, add `autoload -Uz compinit && compinit` after the line.

# Install

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DTERN_BUILD_TESTS=OFF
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

# Working on TernTest

```sh
cmake -B build
cmake --build build
ctest --test-dir build
```

Check the formatting with clang-format 22 or newer:

```sh
clang-format --dry-run --Werror $(git ls-files '*.hpp' '*.cpp')
```

The tests of the framework are only built when TernTest is the top level project. The test of
the zsh completion is disabled if zsh is not installed.
Configure with `-DTERN_COVERAGE=ON` and build the `coverage` target for a coverage report.
