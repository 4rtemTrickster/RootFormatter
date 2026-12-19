# AGENTS.md - RootFormatter

## 1. Project Overview

**RootFormatter** is a C++ source code formatter built on the **tree-sitter** library for parsing C++ code.

- **Language:** C++20 (MSVC, CMake, Ninja)
- **License:** MIT (© 2025 4rtemTrickster)
- **Default branch:** `dev` (tracking `origin/dev`)
- **Language of commits and code comments:** English
- **Status:** the core builds, formatting is implemented (BraceLayout, Spacing, IndentDetection, LineEndings, TextEdits); the CLI and YAML configuration work

### Project Goal

Build a tool for automatic formatting of C++ sources using a syntax tree (tree-sitter) rather than regular expressions or a text-based approach.

## 2. Project Structure

```
RootFormatter/
├── AGENTS.md                 # this file
├── CMakeLists.txt            # root CMake project
├── LICENSE.md
├── README.md
├── RF.log                    # spdlog log (trace level, rotating file sink)
├── vcpkg.json                # vcpkg dependency manifest
├── vcpkg/                    # vcpkg git submodule (vcpkg integrate install not required)
├── vcpkg_installed/          # locally installed vcpkg packages (app-local deps)
├── build/                    # alternative build directory (CMakeCache is pinned here)
├── out/
│   └── build/
│       └── Debug/            # recommended build directory
├── config/
│   └── format.example.yaml   # example formatting YAML configuration
├── docs/
│   ├── plans/                # plans and TDD reports for development slices
│   │   ├── basic-brace-formatting.plan.md
│   │   ├── basic-brace-formatting.tdd.md
│   │   ├── indent-formatting.tdd.md
│   │   ├── line-endings.tdd.md
│   │   ├── normalize-indent.tdd.md
│   │   ├── spacing.plan.md
│   │   └── spacing.tdd.md
│   └── DELETION_LOG.md       # log of deleted code and refactoring (2026-12-11)
├── Documentation/
│   └── ru/
│       └── README.ru.md      # Russian translation of the README
├── RootFormatter/            # CLI utility (executable)
│   ├── CMakeLists.txt
│   └── src/main.cpp
├── RootFormatterLib/         # static formatting core library
│   ├── CMakeLists.txt
│   └── src/
│       ├── Cli/              # command-line argument parsing (CommandLine)
│       ├── FileReader/       # file reading (FileReader)
│       ├── FileWriter/       # file writing (FileWriter)
│       ├── Formatter/        # formatting core (Formatter, BraceLayout, Spacing,
│       │                     IndentDetection, LineEndings, EndOfFile, TextEdits)
│       ├── Logger/           # spdlog logging (Logger, LOG_* macros)
│       ├── Settings/         # YAML settings (Settings)
│       ├── Tools/            # utilities (Tools::print_exceptions)
│       └── TS/               # wrappers over the tree-sitter C API (Types, NodeUtils, SpanSet)
├── RootFormatterTests/       # Google Test unit tests
│   ├── CMakeLists.txt
│   └── src/
│       ├── Formatter/        # formatting tests (line endings, final newline,
│       │                     # settings, idempotency, robustness, large input)
│       │   ├── Braces/       # brace placement tests split by semantics (Allman,
│       │   │                 # Attach, SingleLine, interaction)
│       │   ├── Core/         # general formatting tests split by semantics (basic,
│       │   │                 # control flow, continuation, preprocessor, comments/literals,
│       │   │                 # whitespace and line endings)
│       │   ├── Indent/       # indentation tests split by semantics (style, Keep,
│       │   │                 # Normalize, namespace)
│       │   └── Spacing/      # spacing tests split by semantics (operators, commas,
│       │                     # keyword parens, parentheses, preservation, robustness)
│       ├── CliTests.cpp
│       ├── FileReaderTests.cpp
│       ├── Settings/         # YAML settings tests (parse, file, accessors) and shared case tables
│       ├── SpanSetTests.cpp
│       ├── TextEditsTests.cpp
│       └── TestEnvironment.cpp
├── RootFormatterIntegrationTests/  # CLI integration tests
│   ├── CMakeLists.txt
│   └── src/CliIntegrationTests.cpp
└── TestSupport/              # helper utilities for tests
    ├── FormatterTestSupport.h  # formatter test base, FormatCase/FormatSettingsCase
    ├── TestPrint.h           # test_case_name alias, parameter print macro
    ├── TestSettings.h        # TestSettings::make / expect_eq for Settings
    └── TestUtils.h           # TempFile
```

## 3. Dependencies

| Package | Source | Purpose |
|---------|--------|---------|
| `boost` | vcpkg | Utilities: Boost.ProgramOptions (`Cli/CommandLine.cpp`), Boost.Algorithm and Boost.Range (`Formatter`, `IndentDetection`, `Spacing`, `TextEdits`, `SpanSet`) |
| `spdlog` | vcpkg | Logging (writes to `RF.log`, trace level) |
| `gtest` | vcpkg | Unit tests |
| `tree-sitter` | vcpkg | tree-sitter C API |
| `tree-sitter-cpp` | FetchContent (GitHub, tag v0.23.4) | C++ grammar for tree-sitter |
| `yaml-cpp` | vcpkg | YAML configuration parsing (`Settings::FromString` / `FromFile`) |
| `unofficial-tree-sitter` | vcpkg CMake package | `find_package(unofficial-tree-sitter CONFIG REQUIRED)` in the root CMakeLists.txt |

**Important:** `tree-sitter-cpp` is pulled in via `FetchContent` directly from GitHub (not through vcpkg), so an internet connection is required on the first build.

## 4. Build Instructions

### Prerequisites

- **CMake 3.13+**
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

## 5. CLI: Command-Line Interface

The `RootFormatter.exe` executable accepts the following arguments:

| Option | Description |
|--------|-------------|
| `-h, --help` | Show help and exit with code 0 |
| `-v, --version` | Show version and exit with code 0 |
| `-s, --settings <file>` | YAML formatting settings file (optional) |
| `-o, --output <file>` | Output file (stdout by default) |
| `<input>` | Input C++ source file (positional argument, required) |

Return codes: `0` - success, `1` - error (missing input file, invalid arguments, parsing/formatting error, failed output write).

Example:
```cmd
RootFormatter --settings config/format.example.yaml -o out.cpp input.cpp
```

If `--settings` is not passed, defaults are used: 4-space indentation, brace placement unchanged (`leave`), line endings preserved from the source (`keep`), token spacing unchanged (keep).

## 6. Settings: YAML Configuration

Example configuration: `config/format.example.yaml`.

```yaml
Indent:
  Style: Spaces        # Spaces | Tabs | Keep | Normalize
  Size: 4
  NamespaceIndent: Leave   # Leave | Indent | NoIndent - indentation inside namespace blocks
Braces:
  Style: Attach        # Leave | Attach | Allman
  SingleLine: Leave    # Leave | Attach | Allman
LineEndings: Keep      # Lf | Crlf | Keep | Normalize
FinalNewline: Keep     # Keep | Add | Remove
Spacing:
  AroundOperators: true      # true | false | omitted (keep)
  AfterComma: true           # true | false | omitted (keep)
  BeforeKeywordParens: true  # true | false | omitted (keep)
  InsideParentheses: true    # true | false | omitted (keep)
  InsideEmptyParentheses: false  # true | false | omitted (keep)
```

- `Indent.Style` - indentation character: spaces, tabs, keep as is, or normalize from the file text.
- `Indent.Size` - number of characters per indentation level (1-16; default 4). With `Tabs` - `Size` tabs per level.
- `Indent.NamespaceIndent` - indentation behavior inside namespace blocks: `Leave` (do not touch), `Indent` (add indentation), `NoIndent` (remove indentation).
- `Braces.Style` - brace placement for multi-line blocks: `Leave` (do not touch), `Attach` (brace on the header line), `Allman` (brace on its own line).
- `Braces.SingleLine` - single-line blocks of the form `header { ... }`: `Leave`, `Attach` (split, braces on the header line), `Allman` (split, `{` moved to a new line).
- `LineEndings` - `Lf`, `Crlf`, `Keep` (preserve the source), `Normalize` (convert to the most frequent in the file).
- `FinalNewline` - end of file: `Keep` (do not touch), `Add` (end with exactly one line break), `Remove` (end without a line break).
- `Spacing` keys - three states: omitted (keep), `true` (canonical form), `false` (reverse action - collapse). Only horizontal whitespace between tokens on the same line is changed; the contents of string literals, comments, and preprocessor directives are left untouched.
- `Spacing.InsideParentheses` - spaces inside non-empty round parentheses; `Spacing.InsideEmptyParentheses` - inside empty ones. Padding is not forced next to `,` and `;`: those keep their own gap rules.

The contents of multi-line tokens (raw strings, block comments) are not converted: line breaks inside them are preserved as in the source.

## 7. Code Standards (CRITICAL)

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

**Note:** the `Tools` module (`Tools.cpp`) no longer contains `print_tree()` and
no longer uses `<boost/range/algorithm/replace.hpp>` - both were removed in the
2026-12-11 refactoring (see `docs/DELETION_LOG.md`). `Tools::print_exceptions()`
is the only remaining function.

### Test Data: Raw String Literals

Test data strings containing line breaks are written as raw string literals
`R"()"`, not as regular strings with `\n`:

```cpp
// CORRECT
FormatCase{"NestedBlocks", R"(void f() {
if (x) {
y();
}
}
)", ...};

// WRONG
FormatCase{"NestedBlocks", "void f() {\nif (x) {\ny();\n}\n}\n", ...};
```

Exception: cases where the escape sequence is the point of the test or cannot
be reliably expressed as a raw string (`\r\n` for CRLF, `\t`, `\0`, strings
consisting only of spaces or with trailing spaces). Those keep a regular
literal. If the content includes `)"`, use a custom delimiter, e.g.
`R"CPP(...)CPP"`.

## 8. Testing

### Current State

- **Framework:** Google Test (via vcpkg)
- **Unit tests:** `RootFormatterTests` - 458/458 tests PASS (as of a clean build on 2026-12-19; six exact duplicate cases were removed in the test-suite refinement)
- **Integration tests:** `RootFormatterIntegrationTests` - 18/18 tests PASS
- **Coverage:** unit tests cover Formatter (braces, indentation, spacing, line endings, settings, idempotency, robustness against large and malformed inputs), FileReader, Settings, SpanSet, TextEdits, CLI

### How to Run Tests

```cmd
:: From the test exe directory (so the DLLs are nearby)
cd out/build/Debug\RootFormatterTests
RootFormatterTests.exe

cd out/build/Debug\RootFormatterIntegrationTests
RootFormatterIntegrationTests.exe
```

### Gtest Parameterized Test Conventions

All parameterized tests are written with Google Test facilities:

- If a test suite can be parameterized (same logic, different inputs), it must be parameterized via `TEST_P`/`INSTANTIATE_TEST_SUITE_P` - do not duplicate nearly identical `TEST_F`/`TEST`.
- Parameterization is done via `TEST_P` and `INSTANTIATE_TEST_SUITE_P` (not via manual loops or macros outside gtest).
- Shared functionality for a group of tests goes through a Gtest fixture (a base class inheriting from `::testing::Test` or from `FormatterTestSupport<::testing::TestWithParam<Param>>`).
- Parameterized tests print the **test case name**, not its index - via `::testing::PrintToStringParamName()` in `INSTANTIATE_TEST_SUITE_P`.
- The case name is defined via the alias `using test_case_name = std::string;` (declared in `TestSupport/TestPrint.h`), not via `std::string` directly.
- When specifying the test name in a test case description, use the alias `test_case_name("...")`, not a raw string `"..."`.

Example (already used in the repository):

```cpp
class FormatterBraceStyleTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(BraceStyle, FormatterBraceStyleTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("AllmanFunctionBody"),
        ...
    },
    ...
),
::testing::PrintToStringParamName());
```

## 9. Development Workflow

Development is driven by TDD plans in `docs/plans/` (one per feature slice):

- `basic-brace-formatting.*` - basic curly brace formatting
- `spacing.*` - whitespace normalization
- `indent-formatting.*`, `line-endings.*`, `normalize-indent.*` - indentation and line endings

Before making changes, make sure the project builds (clean build, `--clean-first`) and follow the code standards from section 7.

## 10. Git Rules

### Commits
- **Only a human (the user) makes commits.** The agent is not allowed to create commits on its own, even after finishing an implementation or passing all tests.
- The agent may prepare changes (edit files, run the build and tests), but leaves committing to git to the user.
- Before committing, the user reviews `git diff`, checks for secrets, and runs the tests.

## 11. Documentation and Logs

- `AGENTS.md` - this file, instructions for agents and developers.
- `README.md` - brief project description, link to AGENTS.md, CLI and settings overview.
- `Documentation/ru/README.ru.md` - Russian translation of the README.
- `config/format.example.yaml` - example YAML configuration.
- `docs/plans/` - plans and TDD reports for development slices.
- `docs/DELETION_LOG.md` - log of deleted code and refactoring (what was removed, why, impact on tests, rollback).
- `RF.log` - spdlog log file (trace level, rotating file sink, 3 files of 1 MB each).

Public documentation is maintained in English; Russian-language documentation lives under `Documentation/ru/`.

## 12. Contacts and Author

- **Author:** 4rtemTrickster
- **Year:** 2025
- **License:** MIT

---

> **Note for agents:** this project is at an early stage of development. The main work is evolving C++ formatting, adding CLI and configuration, and covering it with tests. Before making changes, make sure the project builds, and follow the code standards from section 7.
