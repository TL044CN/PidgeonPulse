# Pigeon Pulse

A Simple UnitTesting Framework written in C++ for C++

Needs C++20 and CMake 3.21.

# Quick Start

This `CMakeLists.txt` uses a PigeonPulse 4.4 that is installed on the system. If there is none,
it downloads PigeonPulse from GitHub. It needs CMake 3.24.

```cmake
cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    PigeonPulse
    GIT_REPOSITORY https://github.com/tl044cn/PigeonPulse.git
    GIT_TAG v4.4
    # search the system for an installed version 4.4 first, and only download if there is none
    FIND_PACKAGE_ARGS 4.4 CONFIG
)
FetchContent_MakeAvailable(PigeonPulse)

enable_testing()
add_executable(my_tests tests.cpp)
target_link_libraries(my_tests PRIVATE PigeonPulse::Main)
# adds the CTest test my_tests and names the program my_tests.pigeon
pigeon_pulse_add_test(NAME my_tests COMMAND my_tests)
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

`pigeon_pulse_add_test()` takes the arguments of `add_test()`. It adds the CTest test `my_tests` and
names the program `build/my_tests.pigeon`. It exists in this form since PigeonPulse 4.4.2. If CMake reports `Unknown CMake command "pigeon_pulse_add_test"`,
the PigeonPulse in use is older. The build system guide describes the function.

## Command Line

```sh
./my_tests.pigeon --list                        # print the test names
./my_tests.pigeon --verbose                     # also list passed tests and times
./my_tests.pigeon --progress                    # status line at the bottom of the terminal
./my_tests.pigeon --simple                      # plain text for pipes and logs, report at the end
./my_tests.pigeon --color=never                 # no colors (auto, always, never)
./my_tests.pigeon --filter 'Flock.*'            # run some tests
./my_tests.pigeon --junit reports/tests.xml     # also write a JUnit XML report
```

The guides in `docs/` describe fixtures, all assertions, the options, the reports and your own `main()`.

## Zsh Completion

In zsh, Tab completes the options and the test names of programs whose name ends in `.pigeon`:

```sh
./build/my_tests.pigeon --filter <Tab>
```

To offer the test names, Tab runs the program with `--list`.

`cmake --install` installs the completion. zsh usually finds it by itself below `/usr` and `/usr/local`. For
a different prefix, or if you use the sources (`FetchContent` or a submodule), add one of these lines
to `~/.zshrc`, before the line that runs `compinit`. Then start a new shell.

```sh
fpath=(<prefix>/share/zsh/site-functions $fpath)   # installed into your own prefix
fpath=(<sources>/completions $fpath)               # sources, for example build/_deps/pigeonpulse-src
```

If your `~/.zshrc` does not run `compinit` yet, add `autoload -Uz compinit && compinit` after the line.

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

The tests of the framework are only built when Pigeon Pulse is the top level project. The test of
the zsh completion is disabled if zsh is not installed.
Configure with `-DPIGEON_PULSE_COVERAGE=ON` and build the `coverage` target for a coverage report.
