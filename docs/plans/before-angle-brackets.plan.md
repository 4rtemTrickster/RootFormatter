# План: пробел перед списком параметров шаблона

Статус: одобрен (GATE 1).

## Цель

Добавить настройку, управляющую зазором между именем шаблона (или ключевым
словом `template`) и открывающей `<`:

| Вход | `BeforeAngleBrackets: true` | `BeforeAngleBrackets: false` |
|------|-----------------------------|------------------------------|
| `std::vector<int>` | `std::vector <int>` | — |
| `std::vector <int>` | — | `std::vector<int>` |
| `template<typename T>` | `template <typename T>` | — |
| `template <typename T>` | — | `template<typename T>` |

`std::vector` в запросе — только пример: настройка действует на все списки
шаблонов.

## Имя настройки

`Spacing.BeforeAngleBrackets` (`Settings::before_angle_brackets()`) —
по аналогии с `InsideAngleBrackets` / `InsideEmptyAngleBrackets`. Tri-state:
отсутствует — keep, `true` — ровно один пробел, `false` — без пробела.

## Семантика

- Применяется к `template_argument_list` и `template_parameter_list`
  (аргументы и параметры шаблона, включая `template<>`).
- Меняется только горизонтальный пробел на одной строке: многострочные
  списки не трогаются.
- Не трогаются сравнения (`a < b`), `a < b > c`, `operator<`,
  `#include <...>`, препроцессор, строки и комментарии.
- Если между именем и `<` стоит комментарий, зазор после него не меняется
  (то же правило, что у `BeforeKeywordParens`).
- Не редактируется пустой зазор при сжатии (общее правило `add_gap_edit`).

## Архитектура

- `Settings`: новое `std::optional<bool>` поле, аксессор, ключ YAML
  `BeforeAngleBrackets` в секции `Spacing`; параметр конструктора добавлен
  после `inside_empty_angle_brackets`.
- `Spacing.cpp`: проход `collect_template_prefix_edits` по узлам
  `template_argument_list` / `template_parameter_list`; зазор вычисляется от
  ближайшего непустого токена слева (имя или `template`) до `<`.
- `Formatter.cpp`: настройка копируется в `with_indent` и учитывается в
  `has_spacing_passes`.
- `TestSupport/TestSettings.h`: поле `Options`, `make`, `expect_eq`.

## Task list (TDD)

| # | Задача | RED-тест |
|---|--------|----------|
| 1 | Settings: поле, парсинг YAML, аксессор, дефолт nullopt | `SettingsAccessorTests.cpp`, `SettingsTestCases.h` |
| 2 | Проход `Spacing` для зазора перед `<` | `SpacingAngleBracketsTests.cpp` |
| 3 | Идемпотентность с новым ключом | `FormatterIdempotencyTests.cpp` |
| 4 | Пример конфига и README (EN/RU) | `SettingsFileTests.cpp` |
| 5 | Чистая сборка, весь набор тестов, `cpp-reviewer`, TDD evidence-отчёт | — |

## Ограничения среза

- Нет отдельного ключа для аргументов и параметров шаблона: один ключ на оба
  списка.
- Зазор после `>` не регулируется.
- Зазор меняется только там, где слева от него стоит имя (identifier char):
  после `]` (lambda-шаблон `[]<typename T>`), после `)` и после не-ASCII
  имён шаблонов зазор не трогается. Это то же правило, что у
  `BeforeKeywordParens`; поведение закреплено тестом
  `BeforeAnglesDoesNotTouchLambdaParameterList`.
