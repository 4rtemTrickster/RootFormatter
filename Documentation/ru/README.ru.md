# RootFormatter

Форматтер исходного кода C++ на базе [tree-sitter](https://tree-sitter.github.io/tree-sitter/).

[![English](https://img.shields.io/badge/lang-English-blue.svg)](../../README.md)
[![Русский](https://img.shields.io/badge/lang-Русский-red.svg)](README.ru.md)

## Использование

```text
RootFormatter [options] <input>
```

| Опция | Описание |
|-------|----------|
| `-h, --help` | Показать справку |
| `-v, --version` | Показать версию |
| `-s, --settings <file>` | YAML-файл настроек форматирования |
| `-o, --output <file>` | Выходной файл (по умолчанию stdout) |
| `<input>` | Входной C++ файл |

Возможности форматирования и все настройки описаны в [Documentation/ru/FORMATTING.ru.md](FORMATTING.ru.md).

## Сборка

Требования: CMake 3.13+, Ninja, MSVC (Visual Studio 2019+, x64). vcpkg включён как git-сабмодуль, поэтому клонируйте рекурсивно:

```cmd
git clone --recursive https://github.com/4rtemTrickster/RootFormatter.git
cd RootFormatter
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=Vendor\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build out/build/Debug
```

Запуск тестов из их каталогов сборки:

```cmd
out\build\Debug\RootFormatterTests\RootFormatterTests.exe
out\build\Debug\RootFormatterIntegrationTests\RootFormatterIntegrationTests.exe
```

## Зависимости

Версии закреплены в [vcpkg.json](../../vcpkg.json); vcpkg устанавливает их в `vcpkg_installed/`.

| Зависимость | Назначение |
|-------------|------------|
| [Boost](https://www.boost.org/) | Разбор CLI (Boost.ProgramOptions), алгоритмы и диапазоны |
| [spdlog](https://github.com/gabime/spdlog) | Логирование (`RF.log`) |
| [yaml-cpp](https://github.com/jbeder/yaml-cpp) | Разбор YAML-настроек |
| [tree-sitter](https://tree-sitter.github.io/tree-sitter/) | Фреймворк инкрементального разбора |
| [tree-sitter-cpp](https://github.com/tree-sitter/tree-sitter-cpp) | Грамматика C++ (загружается через FetchContent при первой сборке — нужен интернет) |
| [GoogleTest](https://github.com/google/googletest) | Юнит- и интеграционные тесты |

## Лицензия

MIT
