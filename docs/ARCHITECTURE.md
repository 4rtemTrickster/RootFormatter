# Architecture and Project Layout

Developer reference split out of [AGENTS.md](../AGENTS.md). Read it when navigating the code or adding a dependency.

## Project Structure

```
RootFormatter/
├── AGENTS.md                 # agent instructions (index + always-needed rules)
├── CMakeLists.txt            # root CMake project
├── LICENSE.md
├── README.md                 # CLI and settings reference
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
│   ├── ARCHITECTURE.md       # this file: layout and dependencies
│   ├── TESTING.md            # test conventions
│   ├── plans/                # plans and TDD reports for development slices (one per slice)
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
│       ├── Formatter/        # formatting core: entry points and pipeline
│       │                     # subfolders: BlankLines/, Braces/, Indent/, Spacing/
│       ├── Logger/           # spdlog logging (Logger, LOG_* macros)
│       ├── Settings/         # YAML settings (Settings)
│       ├── Tools/            # utilities (Tools::print_exceptions)
│       └── TS/               # wrappers over the tree-sitter C API (Types, NodeTypes, TokenText, NodeUtils, SpanSet)
├── RootFormatterTests/       # Google Test unit tests
│   ├── CMakeLists.txt
│   └── src/
│       ├── Formatter/        # formatting tests (line endings, final newline,
│       │                     # settings, idempotency, robustness, large input)
│       │   ├── BlankLines/   # blank line tests (limits, braces, counts, robustness)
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
│       ├── Settings/         # YAML settings tests (parse, file, accessors) and shared case tables (valid/invalid)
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

## Dependencies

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
