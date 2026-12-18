# AGENTS.md — RootFormatter

## 1. Обзор проекта

**RootFormatter** — форматтер исходного кода на C++, построенный на базе библиотеки **tree-sitter** для парсинга C++ кода.

- **Язык:** C++20 (MSVC, CMake, Ninja)
- **Лицензия:** MIT (© 2025 4rtemTrickster)
- **Ветка по умолчанию:** `dev` (tracking `origin/dev`)
- **Язык коммитов и комментариев в коде:** английский
- **Статус:** ядро собирается, форматирование реализовано (BraceLayout, Spacing, IndentDetection, LineEndings, TextEdits); CLI и YAML-конфигурация работают

### Цель проекта

Создать инструмент для автоматического форматирования C++ исходников с использованием синтаксического дерева (tree-sitter), а не регулярных выражений или текстового подхода.

## 2. Структура проекта

```
RootFormatter/
├── AGENTS.md                 # этот файл
├── CMakeLists.txt            # корневой CMake-проект
├── LICENSE.md
├── README.md
├── RF.log                    # лог spdlog (уровень trace, rotating file sink)
├── vcpkg.json                # манифест зависимостей vcpkg
├── vcpkg/                    # git-сабмодуль vcpkg (vcpkg integrate install не требуется)
├── vcpkg_installed/          # локальные установленные пакеты vcpkg (app-local deps)
├── build/                    # альтернативная сборочная директория (CMakeCache зафиксирован здесь)
├── out/
│   └── build/
│       └── Debug/            # рекомендуемая сборочная директория
├── config/
│   └── format.example.yaml   # пример YAML-конфигурации форматирования
├── docs/
│   ├── plans/                # планы и TDD-отчёты срезов разработки
│   │   ├── basic-brace-formatting.plan.md
│   │   ├── basic-brace-formatting.tdd.md
│   │   ├── indent-formatting.tdd.md
│   │   ├── line-endings.tdd.md
│   │   ├── normalize-indent.tdd.md
│   │   ├── spacing.plan.md
│   │   └── spacing.tdd.md
│   └── DELETION_LOG.md       # лог удалённого кода и рефакторинга (2026-12-11)
├── RootFormatter/            # CLI-утилита (исполняемый файл)
│   ├── CMakeLists.txt
│   └── src/main.cpp
├── RootFormatterLib/         # статическая библиотека ядра форматирования
│   ├── CMakeLists.txt
│   └── src/
│       ├── Cli/              # разбор аргументов командной строки (CommandLine)
│       ├── FileReader/       # чтение файлов (FileReader)
│       ├── FileWriter/       # запись файлов (FileWriter)
│       ├── Formatter/        # ядро форматирования (Formatter, BraceLayout, Spacing,
│       │                     IndentDetection, LineEndings, TextEdits)
│       ├── Logger/           # логгирование spdlog (Logger, макросы LOG_*)
│       ├── Settings/         # YAML-настройки (Settings)
│       ├── Tools/            # утилиты (Tools::print_exceptions)
│       └── TS/               # обёртки над tree-sitter C API (Types, NodeUtils, SpanSet)
├── RootFormatterTests/       # unit-тесты Google Test
│   ├── CMakeLists.txt
│   └── src/
│       ├── Formatter/        # тесты форматирования (бракеты, отступы, интервалы,
│       │                     окончания строк, настройки, идемпотентность, устойчивость)
│       ├── CliTests.cpp
│       ├── FileReaderTests.cpp
│       ├── SettingsTests.cpp
│       ├── SpanSetTests.cpp
│       ├── TextEditsTests.cpp
│       └── TestEnvironment.cpp
├── RootFormatterIntegrationTests/  # интеграционные тесты CLI
│   ├── CMakeLists.txt
│   └── src/CliIntegrationTests.cpp
└── TestSupport/              # вспомогательные утилиты для тестов
    ├── TestPrint.h
    └── TestUtils.h
```

## 3. Зависимости

| Пакет | Источник | Назначение |
|-------|----------|------------|
| `boost` | vcpkg | Утилиты: Boost.ProgramOptions (`Cli/CommandLine.cpp`), Boost.Algorithm и Boost.Range (`Formatter`, `IndentDetection`, `Spacing`, `TextEdits`, `SpanSet`) |
| `spdlog` | vcpkg | Логгирование (запись в `RF.log`, уровень trace) |
| `gtest` | vcpkg | Unit-тесты |
| `tree-sitter` | vcpkg | C API tree-sitter |
| `tree-sitter-cpp` | FetchContent (github, tag v0.23.4) | Грамматика C++ для tree-sitter |
| `yaml-cpp` | vcpkg | Парсинг YAML-конфигурации (`Settings::FromString` / `FromFile`) |
| `unofficial-tree-sitter` | vcpkg CMake-пакет | `find_package(unofficial-tree-sitter CONFIG REQUIRED)` в корневом CMakeLists.txt |

**Важно:** `tree-sitter-cpp` подтягивается через `FetchContent` напрямую из GitHub (не через vcpkg), поэтому при сборке требуется интернет-соединение в первый раз.

## 4. Инструкции по сборке

### Предварительные требования

- **CMake 3.13+**
- **Ninja** (генератор по умолчанию, зафиксирован в CMakeCache)
- **MSVC 14.29** (Visual Studio 2019 Enterprise, x64)
- **vcpkg** — уже подключён как git-сабмодуль в папке `vcpkg/` (команда `vcpkg integrate install` **не требуется**)
- Пакеты `boost`, `spdlog`, `gtest`, `tree-sitter`, `yaml-cpp` уже установлены в `vcpkg_installed/`

### Сборка (рекомендуемый workflow)

Все команды выполняются из корня репозитория. Две поддерживаемые сборочные директории:

1. `out/build/Debug` — рекомендуемая (существующая структура).
2. `build/` — альтернативная (там уже лежит зафиксированный `CMakeCache.txt`).

```cmd
:: Клонирование (с сабмодулем vcpkg)
git clone --recursive https://github.com/<user>/RootFormatter.git
cd RootFormatter

:: Конфигурация CMake (из корня репозитория, build-папка — out/build/Debug)
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
    -DCMAKE_TOOLCHAIN_FILE=vcpkg\scripts\buildsystems\vcpkg.cmake

:: Сборка всех целей
cmake --build out/build/Debug

:: Запуск unit-тестов
cd out/build/Debug\RootFormatterTests
RootFormatterTests.exe

:: Запуск интеграционных тестов
cd out/build/Debug\RootFormatterIntegrationTests
RootFormatterIntegrationTests.exe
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

- `out/build/Debug/RootFormatter/RootFormatter.exe` — CLI-утилита
- `out/build/Debug/RootFormatterLib/RootFormatterLib.lib` — статическая библиотека
- `out/build/Debug/RootFormatterTests/RootFormatterTests.exe` — unit-тестовый раннер
- `out/build/Debug/RootFormatterIntegrationTests/RootFormatterIntegrationTests.exe` — интеграционный тестовый раннер
- `out/build/Debug/RootFormatter/fmtd.dll`, `spdlogd.dll` — DLL-зависимости
- `out/build/Debug/vcpkg_installed/` — локальные установленные пакеты vcpkg (app-local deps)

### Известные проблемы со сборкой

1. **Линковка:** в истории коммитов есть записи "dll зло" и "Пытаюсь побороть линковку" — проблемы с линковкой DLL могут повторяться при смене инструментария.
2. **tree-sitter-cpp:** скачивается через FetchContent из GitHub. Если нет интернета — сборка упадёт на этапе `FetchContent_Populate`.
3. **Тесты:** `RootFormatterTests.exe` требует, чтобы DLL (`fmtd.dll`, `spdlogd.dll`) были рядом с exe — запускайте из сборочной директории, а не копируя exe в другое место.

## 5. CLI: интерфейс командной строки

Исполняемый файл `RootFormatter.exe` принимает следующие аргументы:

| Опция | Описание |
|-------|----------|
| `-h, --help` | Показать справку и выйти с кодом 0 |
| `-v, --version` | Показать версию и выйти с кодом 0 |
| `-s, --settings <file>` | YAML-файл настроек форматирования (необязательно) |
| `-o, --output <file>` | Выходной файл (по умолчанию stdout) |
| `<input>` | Входной C++ исходный файл (позиционный аргумент, обязательный) |

Коды возврата: `0` — успех, `1` — ошибка (отсутствует входной файл, неверные аргументы, ошибка парсинга/форматирования, неудачная запись вывода).

Пример:
```cmd
RootFormatter --settings config/format.example.yaml -o out.cpp input.cpp
```

Если `--settings` не передан, используются значения по умолчанию: отступ в 4 пробела, расположение скобок не меняется (`leave`), окончания строк сохраняются как в исходнике (`keep`), промежутки между токенами не меняются (keep).

## 6. Настройки: YAML-конфигурация

Пример конфигурации: `config/format.example.yaml`.

```yaml
Indent:
  Style: Spaces        # Spaces | Tabs | Keep | Normalize
  Size: 4
  NamespaceIndent: Leave   # Leave | Indent | NoIndent — отступы внутри блоков namespace
Braces:
  Style: Attach        # Leave | Attach | Allman
  SingleLine: Leave    # Leave | Attach | Allman
LineEndings: Keep      # Lf | Crlf | Keep | Normalize
Spacing:
  AroundOperators: true      # true | false | отсутствует (keep)
  AfterComma: true           # true | false | отсутствует (keep)
  BeforeKeywordParens: true  # true | false | отсутствует (keep)
```

- `Indent.Style` — символ отступа: пробелы, табуляции, оставить как есть, или нормализовать по тексту файла.
- `Indent.Size` — число символов на один уровень отступа (1–16; дефолт 4). При `Tabs` — `Size` табов на уровень.
- `Indent.NamespaceIndent` — поведение отступов внутри блоков namespace: `Leave` (не трогать), `Indent` (добавить отступ), `NoIndent` (убрать отступ).
- `Braces.Style` — расположение скобок многострочных блоков: `Leave` (не трогать), `Attach` (скобка на строке заголовка), `Allman` (скобка на отдельной строке).
- `Braces.SingleLine` — однострочные блоки вида `header { ... }`: `Leave`, `Attach` (разбить, скобки на строке заголовка), `Allman` (разбить, `{` с переносом).
- `LineEndings` — `Lf`, `Crlf`, `Keep` (сохранить исходное), `Normalize` (привести к наиболее частому в файле).
- Ключи `Spacing` — три состояния: отсутствует (keep), `true` (канонический вид), `false` (обратное действие — сжатие). Меняются только горизонтальные пробелы между токенами на одной строке; содержимое строковых литералов, комментариев и препроцессорных директив не трогается.

Содержимое многострочных токенов (raw string, блочные комментарии) не конвертируется: переводы строк внутри них сохраняются как в исходнике.

## 7. Стандарты кода (CRITICAL)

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
- Функции/переменные: `snake_case` (`print_exceptions`, `m_parser`, `m_logger`)
- Пространства имён: `PascalCase` (`Logging`, `Tools`, `TS`)
- Макросы логгирования: `LOG_*` в верхнем регистре

### Комментарии (JavaDoc-стиль, английский язык)

- Все комментарии в коде пишутся на английском языке.
- Пишите комментарии только там, где они действительно нужны — важные участки кода, публичный API, сложная или неочевидная логика. Не комментируйте всё подряд.
- Для документирования классов, пространств имён, функций и публичных интерфейсов используйте JavaDoc-стиль блочных комментариев `/** ... */`.
- В таких комментариях укажите `@brief` (краткое описание), `@param <имя>` (описание параметра), `@return` (описание результата), `@throws <исключение>` (описание) по необходимости.
- Внутренние пояснения внутри функций оставляйте как однострочные `//` комментарии только для неочевидного кода.
- Не дублируйте в комментариях то, что очевидно из имени переменной или функции.

```cpp
// ПРАВИЛЬНО
/**
 * @brief Formats a brace block according to the given style.
 * @param node tree-sitter parse tree node.
 * @param settings Formatting settings.
 * @throws std::runtime_error if the node is not a brace block.
 */
void formatBraces(const TS::Node& node, const FormatSettings& settings);

// НЕПРАВИЛЬНО — лишний комментарий к очевидному коду
int x = 0;  // initialize x to zero
```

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

Исключение: числовые утилиты без подходящего аналога в подключённых Boost-модулях
(`std::gcd`, `std::min`, `std::clamp` и т.п.) остаются из std.

**Примечание:** модуль `Tools` (`Tools.cpp`) больше не содержит `print_tree()` и не использует
`<boost/range/algorithm/replace.hpp>` — оба удалены в рефакторинге 2026-12-11 (см.
`docs/DELETION_LOG.md`). `Tools::print_exceptions()` — единственная оставшаяся функция.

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

## 8. Тестирование

### Текущее состояние

- **Фреймворк:** Google Test (через vcpkg)
- **Unit-тесты:** `RootFormatterTests` — 373/373 тестов PASS (по состоянию на чистую сборку 2026-12-13)
- **Интеграционные тесты:** `RootFormatterIntegrationTests` — 17/17 тестов PASS
- **Покрытие:** unit-тесты покрывают Formatter (бракеты, отступы, интервалы, окончания строк, настройки, идемпотентность, устойчивость к большим и битым входам), FileReader, Settings, SpanSet, TextEdits, CLI

### Как запускать тесты

```cmd
:: Из директории с тестовым exe (чтобы DLL были рядом)
cd out/build/Debug\RootFormatterTests
RootFormatterTests.exe

cd out/build/Debug\RootFormatterIntegrationTests
RootFormatterIntegrationTests.exe
```

### Конвенции параметризованных тестов Gtest

Все параметризованные тесты пишутся на механизмах Google Test:

- Если набор тестов можно параметризовать (одинаковая логика, разные входные данные), он должен быть параметризован через `TEST_P`/`INSTANTIATE_TEST_SUITE_P` — не дублировать почти идентичные `TEST_F`/`TEST`.
- Параметризация — через `TEST_P` и `INSTANTIATE_TEST_SUITE_P` (не через ручные циклы или макросы вне gtest).
- Общий функционал для группы тестов — через Gtest-фикстуру (базовый класс, наследуемый от `::testing::Test` или от `FormatterTestSupport<::testing::TestWithParam<Param>>`).
- Параметризованные тесты выводят **имя тестового кейса**, а не его порядковый номер — через `::testing::PrintToStringParamName()` в `INSTANTIATE_TEST_SUITE_P`.
- Имя кейса задаётся через алиас `using test_case_name = std::string;` (определён в `TestSupport/TestPrint.h`), а не через `std::string` напрямую.
- При указании имени теста в описании тестового кейса используется алиас `test_case_name("...")`, а не сырая строка `"..."`.

Пример (уже используется в репозитории):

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

## 9. Workflow разработки

Разработка ведётся через TDD-планы в `docs/plans/` (по одному на срез функциональности):

- `basic-brace-formatting.*` — базовое форматирование фигурных скобок
- `spacing.*` — нормализация пробелов
- `indent-formatting.*`, `line-endings.*`, `normalize-indent.*` — отступы и окончания строк

Перед внесением изменений убедитесь, что проект собирается (чистая сборка, `--clean-first`), и следуйте стандартам кода из раздела 7.

## 10. Правила работы с git

### Коммиты
- **Коммиты делает только человек (пользователь).** Агент не имеет права самостоятельно создавать коммиты, даже после завершения реализации или прохождения всех тестов.
- Агент может подготовить изменения (отредактировать файлы, запустить сборку и тесты), но фиксацию в git оставляет за пользователем.
- Перед коммитом пользователь сам проверяет `git diff`, убеждается в отсутствии секретов и запускает тесты.

## 11. Документация и логи

- `AGENTS.md` — этот файл, инструкция для агентов и разработчиков.
- `README.md` — краткое описание проекта, ссылка на AGENTS.md, описание CLI и настроек.
- `config/format.example.yaml` — пример YAML-конфигурации.
- `docs/plans/` — планы и TDD-отчёты по срезам разработки.
- `docs/DELETION_LOG.md` — лог удалённого кода и рефакторинга (что удалено, зачем, влияние на тесты, откат).
- `RF.log` — файл лога spdlog (уровень trace, rotating file sink, 3 файла по 1 МБ).

## 11. Контакты и автор

- **Автор:** 4rtemTrickster
- **Год:** 2025
- **Лицензия:** MIT

---

> **Примечание для агентов:** этот проект на ранней стадии разработки. Основная работа — развитие форматирования C++ кода, добавление CLI и конфигурации, покрытие тестами. Перед внесением изменений убедитесь, что проект собирается, и следуйте стандартам кода из раздела 7.
