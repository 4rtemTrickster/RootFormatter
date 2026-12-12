# AGENTS.md — RootFormatter

## 1. Обзор проекта

**RootFormatter** — форматтер исходного кода на C++, построенный на базе библиотеки **tree-sitter** для парсинга C++ кода.

- **Язык:** C++20 (MSVC, CMake, Ninja)
- **Лицензия:** MIT (© 2025 4rtemTrickster)
- **Ветка по умолчанию:** `dev` (tracking `origin/dev`)
- **Язык коммитов и комментариев:** русский
- **Статус:** ранняя разработка — ядро собирается, но форматирование пока не реализовано (`Formatter::format` возвращает исходник без изменений)

### Цель проекта
Создать инструмент для автоматического форматирования C++ исходников с использованием синтаксического дерева (tree-sitter), а не регулярных выражений или текстового подхода.

## 3. Зависимости

| Пакет | Источник | Назначение |
|-------|----------|------------|
| `boost` | vcpkg | Утилиты (boost::range::replace в `Tools.cpp`) |
| `spdlog` | vcpkg | Логгирование (запись в `RF.log`, уровень trace) |
| `gtest` | vcpkg | Unit-тесты |
| `tree-sitter` | vcpkg | C API tree-sitter |
| `tree-sitter-cpp` | FetchContent (github, tag v0.23.4) | Грамматика C++ для tree-sitter |

**Важно:** `tree-sitter-cpp` подтягивается через `FetchContent` напрямую из GitHub (не через vcpkg), поэтому при сборке требуется интернет-соединение в первый раз.

## 4. Инструкции по сборке

### Предварительные требования
- **CMake 3.13+**
- **Ninja** (генератор по умолчанию, зафиксирован в CMakeCache)
- **MSVC 14.29** (Visual Studio 2019 Enterprise, x64)
- **vcpkg** — уже подключён как git-сабмодуль в папке `vcpkg/` (команда `vcpkg integrate install` **не требуется**)
- Пакеты `boost`, `spdlog`, `gtest`, `tree-sitter` уже установлены в `vcpkg_installed/`

### Сборка (рекомендуемый workflow)

Все команды выполняются из корня репозитория. Сборочная директория — `out/build/Debug` (существующая структура).

```cmd
:: Клонирование (с сабмодулем vcpkg)
git clone --recursive https://github.com/<user>/RootFormatter.git
cd RootFormatter

:: Конфигурация CMake (из корня репозитория, build-папка — out/build/Debug)
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
    -DCMAKE_TOOLCHAIN_FILE=vcpkg\scripts\buildsystems\vcpkg.cmake

:: Сборка всех целей
cmake --build out/build/Debug

:: Запуск тестов
cd out/build/Debug\RootFormatterTests
RootFormatterTests.exe
```

### Проверка сборки (обязательно)

При проверке сборки всегда выполняйте **чистую сборку** — инкрементальная сборка может скрыть ошибки из устаревших артефактов:

```cmd
:: Вариант 1: флаг --clean-first
cmake --build out/build/Debug --clean-first

:: Вариант 2: удалить сборочную директорию и переконфигурировать
rmdir /s /q out\build\Debug
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
    -DCMAKE_TOOLCHAIN_FILE=vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build out/build/Debug
```

### Артефакты сборки
- `out/build/Debug/RootFormatter/RootFormatter.exe` — CLI-утилита (сейчас ничего не делает, кроме init логгера)
- `out/build/Debug/RootFormatterLib/RootFormatterLib.lib` — статическая библиотека
- `out/build/Debug/RootFormatterTests/RootFormatterTests.exe` — тестовый раннер
- `out/build/Debug/RootFormatter/fmtd.dll`, `spdlogd.dll` — DLL-зависимости
- `out/build/Debug/vcpkg_installed/` — локальные установленные пакеты vcpkg (app-local deps)

### Известные проблемы со сборкой
1. **Линковка:** в истории коммитов есть записи "dll зло" и "Пытаюсь побороть линковку" — проблемы с линковкой DLL могут повторяться при смене инструментария.
2. **tree-sitter-cpp:** скачивается через FetchContent из GitHub. Если нет интернета — сборка упадёт на этапе `FetchContent_Populate`.
3. **Тесты:** `RootFormatterTests.exe` завершается с кодом 1 (упавшие тесты или отсутствуют DLL в PATH). См. раздел 7.

## 6. Стандарты кода (CRITICAL)

### Immutability (неизменяемость)
Создавайте новые объекты, не мутируйте существующие:
```cpp
// ПРАВИЛЬНО
auto updated = std::move(original);
updated.name = "New";

// НЕПРАВИЛЬНО
original.name = "New";  // мутация
```

### Обработка ошибок
- Все исключения оборачиваются через `std::throw_with_nested` (см. `Formatter.cpp`)
- Используйте `try/catch` с понятными сообщениями
- Не пускайте исключения в деструкторы

### Именование
- Классы: `PascalCase` (`Formatter`, `FileReader`, `Logger`)
- Функции/переменные: `snake_case` (`print_tree`, `m_parser`, `m_logger`)
- Пространства имён: `PascalCase` (`Logging`, `Tools`, `TS`)
- Макросы логгирования: `LOG_*` в верхнем регистре

### Стиль
- `#pragma once` вместо include guard
- `final` на классах, которые не наследуются
- Удалённые конструкторы/операторы для утилитных классов (`= delete`)
- `[[nodiscard]]` на функциях, возвращающих важные значения
- Комментарии `TODO(4rtemTrickster):` — отмечают Known Issues

### Алгоритмы: Boost вместо std
Для обхода диапазонов и работы с контейнерами предпочитайте алгоритмы Boost
(`boost::algorithm::*`, `boost::range::*`) их аналогам из `<algorithm>`:
```cpp
// ПРАВИЛЬНО
boost::range::sort(values);
boost::algorithm::all_of(values, predicate);
boost::algorithm::any_of(values, predicate);

// НЕПРАВИЛЬНО
std::sort(values.begin(), values.end());
std::all_of(values.begin(), values.end(), predicate);
std::any_of(values.begin(), values.end(), predicate);
```
Исключение: числовые утилиты без подходящего аналога в подключённых
Boost-модулях (`std::gcd`, `std::min`, `std::clamp` и т.п.) остаются из std.

### Тестовые данные: raw string literals
Строки тестовых данных, содержащие переводы строк, задаются raw string
литералами `R"()"`, а не обычными строками с `\n`:
```cpp
// ПРАВИЛЬНО
FormatCase{"NestedBlocks", R"(void f() {
if (x) {
y();
}
}
)", ...};

// НЕПРАВИЛЬНО
FormatCase{"NestedBlocks", "void f() {\nif (x) {\ny();\n}\n}\n", ...};
```
Исключение: кейсы, где escape-последовательность является сутью теста или
надёжно не выражается raw string (`\r\n` для CRLF, `\t`, `\0`, строки из
одних пробелов или с хвостовыми пробелами). В них остаётся обычный литерал.
Если содержимое включает `)"`, используется свой разделитель, например
`R"CPP(...)CPP"`.

## 7. Тестирование

### Текущее состояние
- **Фреймворк:** Google Test (через vcpkg)

### Как запускать тесты
```cmd
:: Из директории с тестовым exe (чтобы DLL были рядом)
cd out/build/Debug\RootFormatterTests
RootFormatterTests.exe
```
## 8. Workflow разработки

## 11. Контакты и автор

- **Автор:** 4rtemTrickster
- **Год:** 2025
- **Лицензия:** MIT

---

> **Примечание для агентов:** этот проект на ранней стадии разработки. Основная работа — реализация фактического форматирования C++ кода в `Formatter::format`, добавление CLI и конфигурации, покрытие тестами. Перед внесением изменений убедитесь, что проект собирается, и следуйте стандартам кода из раздела 6.
