# AGENTS.md - RootFormatter

## 1. Project Overview

**RootFormatter** is a C++ source code formatter built on the **tree-sitter** library for parsing C++ code.

- **Language:** C++20 (MSVC, CMake, Ninja)
- **License:** MIT (© 2025 4rtemTrickster)
- **Default branch:** `dev` (tracking `origin/dev`)
- **Language of commits and code comments:** English
- **Status:** the core builds, formatting is implemented (BraceLayout, Spacing, IndentDetection, LineEndings, BlankLines, TextEdits); the CLI and YAML configuration work

### Project Goal

Build a tool for automatic formatting of C++ sources using a syntax tree (tree-sitter) rather than regular expressions or a text-based approach.

## 2. Where to Find What

This file holds only what is needed in every session. Details live in separate docs - read them on demand:

| Topic | Location | Read it when |
|-------|----------|--------------|
| Full directory tree, dependencies | `docs/ARCHITECTURE.md` | navigating the code, adding a dependency |
| Test conventions (gtest, raw string test data) | `docs/TESTING.md` | writing or changing tests |
| CLI options and YAML settings reference | `README.md`, `config/format.example.yaml` | using or documenting the CLI |
| Plans and TDD reports | `docs/plans/` | starting a feature slice |
| Log of removed code | `docs/DELETION_LOG.md` | wondering why something is missing |

## 3. Build Instructions

### Prerequisites

- **CMake 3.14+**
- **Ninja** (default generator, pinned in CMakeCache)
- **MSVC 14.29** (Visual Studio 2019 Enterprise, x64)
- **vcpkg** - already wired in as a git submodule in `Vendor/vcpkg/` (`vcpkg integrate install` is **not** required)
- The packages `boost`, `spdlog`, `gtest`, `tree-sitter`, `yaml-cpp` are already installed in `vcpkg_installed/`

### Build (recommended workflow)

All commands are run from the repository root. Two supported build directories:

1. `out/build/Debug` - recommended (existing structure).
2. `build/` - alternative (a pinned `CMakeCache.txt` already lives there).

```cmd
:: Clone (with the vcpkg submodule)
git clone --recursive https://github.com/<user>/RootFormatter.git
cd RootFormatter

:: Configure CMake (from the repository root, build directory out/build/Debug)
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
    -DCMAKE_TOOLCHAIN_FILE=Vendor\vcpkg\scripts\buildsystems\vcpkg.cmake

:: Build all targets
cmake --build out/build/Debug

:: Run unit tests
cd out/build/Debug\RootFormatterTests
RootFormatterTests.exe

:: Run integration tests
cd out/build/Debug\RootFormatterIntegrationTests
RootFormatterIntegrationTests.exe
```

### Build Verification (mandatory)

When verifying the build, always perform a **clean build** - an incremental build may hide errors caused by stale artifacts:

```cmd
:: Option 1: the --clean-first flag
cmake --build out/build/Debug --clean-first

:: Option 2: delete the build directory and reconfigure
rmdir /s /q out\build\Debug
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
    -DCMAKE_TOOLCHAIN_FILE=Vendor\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build out/build/Debug
```

### Build Artifacts

- `out/build/Debug/RootFormatter/RootFormatter.exe` - CLI utility
- `out/build/Debug/RootFormatterLib/RootFormatterLib.lib` - static library
- `out/build/Debug/RootFormatterTests/RootFormatterTests.exe` - unit test runner
- `out/build/Debug/RootFormatterIntegrationTests/RootFormatterIntegrationTests.exe` - integration test runner
- `out/build/Debug/RootFormatter/fmtd.dll`, `spdlogd.dll` - DLL dependencies
- `out/build/Debug/vcpkg_installed/` - locally installed vcpkg packages (app-local deps)

### Known Build Issues

1. **Linking:** the commit history contains entries "dll зло" and "Пытаюсь побороть линковку" - DLL linking problems may recur when the toolchain changes.
2. **tree-sitter-cpp:** downloaded via FetchContent from GitHub. Without internet access the build fails at the `FetchContent_Populate` step.
3. **Tests:** `RootFormatterTests.exe` requires the DLLs (`fmtd.dll`, `spdlogd.dll`) to be next to the exe - run it from the build directory instead of copying the exe elsewhere.

### CLI in Brief

```text
RootFormatter [options] <input>
```

Full option and settings reference: `README.md` (Usage, Settings) and `config/format.example.yaml`.

- Options: `-h/--help`, `-v/--version`, `-s/--settings <file>`, `-o/--output <file>`, `<input>` (required).
- Return codes: `0` - success, `1` - error (missing input file, invalid arguments, parsing/formatting error, failed output write).
- Defaults without `--settings`: 4-space indentation, brace placement unchanged (`keep`), line endings preserved from the source (`keep`), token spacing unchanged (keep), blank-line layout from `BlankLines` (max 2, blank lines inside braces removed, one blank line around function/class/namespace definitions and access specifiers).

## 4. Code Standards (CRITICAL)

### Immutability

Create new objects, do not mutate existing ones:

```cpp
// CORRECT
auto updated = std::move(original);
updated.name = "New";

// WRONG
original.name = "New";  // mutation
```

### Error Handling

- All exceptions are wrapped via `std::throw_with_nested` (see `Formatter.cpp`)
- Use `try/catch` with clear messages
- Never let exceptions escape from destructors

### Naming

- Classes: `PascalCase` (`Formatter`, `FileReader`, `Logger`)
- Functions/variables: `snake_case` (`print_exceptions`, `m_parser`, `m_logger`)
- Namespaces: `PascalCase` (`Logging`, `Tools`, `TS`)
- Logging macros: `LOG_*` in uppercase

### Comments (JavaDoc style, English)

- All code comments are written in English.
- Write comments only where they are really needed - important code sections, public API, complex or non-obvious logic. Do not comment everything.
- To document classes, namespaces, functions, and public interfaces, use JavaDoc-style block comments `/** ... */`.
- In such comments include `@brief` (short description), `@param <name>` (parameter description), `@return` (result description), `@throws <exception>` (description) as needed.
- Leave internal explanations inside functions as single-line `//` comments only for non-obvious code.
- Do not repeat in comments what is already obvious from a variable or function name.

```cpp
// CORRECT
/**
 * @brief Formats a brace block according to the given style.
 * @param node tree-sitter parse tree node.
 * @param settings Formatting settings.
 * @throws std::runtime_error if the node is not a brace block.
 */
void formatBraces(const TS::Node& node, const FormatSettings& settings);

// WRONG - redundant comment on obvious code
int x = 0;  // initialize x to zero
```

### Style

- `#pragma once` instead of include guards
- `final` on classes that are not inherited from
- Deleted constructors/operators for utility classes (`= delete`)
- `[[nodiscard]]` on functions returning important values
- `TODO(4rtemTrickster):` comments mark Known Issues

### Algorithms: Boost Instead of std

For iterating over ranges and working with containers, prefer Boost algorithms
(`boost::algorithm::*`, `boost::range::*`) over their `<algorithm>` counterparts:

```cpp
// CORRECT
boost::range::sort(values);
boost::algorithm::all_of(values, predicate);
boost::algorithm::any_of(values, predicate);

// WRONG
std::sort(values.begin(), values.end());
std::all_of(values.begin(), values.end(), predicate);
std::any_of(values.begin(), values.end(), predicate);
```

Exception: numeric utilities without a suitable counterpart in the enabled Boost
modules (`std::gcd`, `std::min`, `std::clamp`, etc.) stay with std.

**Note:** the `Tools` module (`Tools.cpp`) contains only `Tools::print_exceptions()` -
`print_tree()` and the `<boost/range/algorithm/replace.hpp>` usage were removed in the
2026-12-11 refactoring (see `docs/DELETION_LOG.md`).

## 5. Testing

- **Framework:** Google Test (via vcpkg). Unit tests: `RootFormatterTests`; integration tests: `RootFormatterIntegrationTests`.
- Run the test executables from their build directories (the DLLs must be nearby) - commands are in section 3.
- Current pass counts, gtest parameterization conventions, and the raw string literal rule for test data: see `docs/TESTING.md` - read it before writing tests.

## 6. Development Workflow

Development is driven by TDD plans in `docs/plans/` (one per feature slice - the directory holds the current list). Before making changes, make sure the project builds (clean build, `--clean-first`) and follow the code standards from section 4.

## 7. Git Rules

### Commits
- **Only a human (the user) makes commits.** The agent is not allowed to create commits on its own, even after finishing an implementation or passing all tests.
- The agent may prepare changes (edit files, run the build and tests), but leaves committing to git to the user.
- Before committing, the user reviews `git diff`, checks for secrets, and runs the tests.

## 8. Documentation and Logs

- `AGENTS.md` - this file: always-needed rules and the index of the rest.
- `README.md` + `Documentation/ru/README.ru.md` - user-facing docs (English, and the Russian translation).
- `docs/ARCHITECTURE.md` - project layout and dependencies.
- `docs/TESTING.md` - testing conventions.
- `docs/plans/` - plans and TDD reports for development slices.
- `docs/DELETION_LOG.md` - log of deleted code and refactoring (what was removed, why, impact on tests, rollback).
- `RF.log` - spdlog log file (trace level, rotating file sink, 3 files of 1 MB each).

Public documentation is maintained in English; Russian-language documentation lives under `Documentation/ru/`.

## 9. Contacts and Author

- **Author:** 4rtemTrickster
- **Year:** 2025
- **License:** MIT

---

> **Note for agents:** this project is at an early stage of development. The main work is evolving C++ formatting, adding CLI and configuration, and covering it with tests. Before making changes, make sure the project builds, and follow the code standards from section 4.
