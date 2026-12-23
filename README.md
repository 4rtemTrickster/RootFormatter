# RootFormatter

A C++ source code formatter built on [tree-sitter](https://tree-sitter.github.io/tree-sitter/).

[![English](https://img.shields.io/badge/lang-English-blue.svg)](README.md)
[![Русский](https://img.shields.io/badge/lang-Русский-red.svg)](Documentation/ru/README.ru.md)

## Building

Prerequisites: CMake 3.13+, Ninja, MSVC (Visual Studio 2019+, x64). vcpkg is included as a git submodule, so clone recursively:

```cmd
git clone --recursive https://github.com/4rtemTrickster/RootFormatter.git
cd RootFormatter
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=Vendor\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build out/build/Debug
```

Run the tests from their build directories:

```cmd
out\build\Debug\RootFormatterTests\RootFormatterTests.exe
out\build\Debug\RootFormatterIntegrationTests\RootFormatterIntegrationTests.exe
```

## Dependencies

Versions are pinned in [vcpkg.json](vcpkg.json); vcpkg installs them into `vcpkg_installed/`.

| Dependency | Purpose |
|------------|---------|
| [Boost](https://www.boost.org/) | CLI parsing (Boost.ProgramOptions), algorithms and ranges |
| [spdlog](https://github.com/gabime/spdlog) | Logging (`RF.log`) |
| [yaml-cpp](https://github.com/jbeder/yaml-cpp) | YAML settings parsing |
| [tree-sitter](https://tree-sitter.github.io/tree-sitter/) | Incremental parsing framework |
| [tree-sitter-cpp](https://github.com/tree-sitter/tree-sitter-cpp) | C++ grammar (fetched via FetchContent on the first build - internet required) |
| [GoogleTest](https://github.com/google/googletest) | Unit and integration tests |

## Usage

```text
RootFormatter [options] <input>
```

| Option | Description |
|--------|-------------|
| `-h, --help` | Show help |
| `-v, --version` | Show version |
| `-s, --settings <file>` | YAML formatting settings file |
| `-o, --output <file>` | Output file (stdout by default) |
| `<input>` | Input C++ file |

Formatting capabilities and all settings are described in [Documentation/en/FORMATTING.md](Documentation/en/FORMATTING.md).

## License

MIT
