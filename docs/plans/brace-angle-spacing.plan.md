# План: пробелы внутри фигурных и угловых скобок

Статус: одобрен (GATE 1).

## Цель

Расширить механизм `InsideParentheses` / `InsideEmptyParentheses` на
фигурные `{}` и угловые `<>` скобки. Настройки tri-state, как у круглых:
отсутствует — keep, `true` — канонический вид (пробел внутри), `false` —
сжатие.

```yaml
Spacing:
  InsideBraces: true
  InsideEmptyBraces: false
  InsideAngleBrackets: true
  InsideEmptyAngleBrackets: false
```

Примеры из запроса:

| Вход | Выход (`true`) | Выход (`false`) |
|------|----------------|-----------------|
| `{blabla}` | `{ blabla }` | — |
| `{ blabla }` | — | `{blabla}` |
| `<blabla>` | `< blabla >` | — |
| `< blabla >` | — | `<blabla>` |

## Имена настроек

По аналогии с существующими:

- `InsideBraces` / `InsideEmptyBraces` — фигурные скобки;
- `InsideAngleBrackets` / `InsideEmptyAngleBrackets` — угловые.

Пустая пара `{}` регулируется отдельным ключом (`InsideEmptyBraces`), для
угловых пустая пара — `template<>`, её регулирует `InsideEmptyAngleBrackets`.
Если ключ для непустой пары не задан, пустая пара тоже не трогается
(та же семантика, что у круглых скобок).

## Семантика

Общие правила (как у круглых скобок):

- меняются только горизонтальные пробелы между токенами на одной строке;
  переводы строк внутри пары не трогаются;
- строки, символы, комментарии, препроцессор и содержимое атомарных токенов
  не трогаются;
- рядом с запятой пробел не форсируется (её разрывом владеет проход
  `AfterComma`), иначе проходы конфликтуют и страдает идемпотентность.

Фигурные скобки:

- применяется ко всем парам `{`/`}` в дереве: блоки, `initializer_list`,
  тела enum/struct, лямбды и т.д.;
- в отличие от круглых скобок, `;` не «прилипает» к `}`: `{x();}` ->
  `{ x(); }` — это обычный однострочный блок, а не заголовок `for`;
- `void f() {}` — пустая пара, регулируется `InsideEmptyBraces`.

Угловые скобки:

- применяется только к `template_argument_list` и `template_parameter_list`
  (углы шаблонов), чтобы не задеть сравнения (`a < b`), `#include <map>` и
  `operator<` — сравнения остаются за `AroundOperators`;
- вложенное закрытие `vector<vector<int>>`:
  - `true`: `vector< vector< int > >`;
  - `false`: `vector<vector<int>>` — слияние `>` + `>` разрешено: в контексте
    шаблона tree-sitter-cpp лексит `>>` как два закрывающих `>` (токен
    `token(prec(1, '>'))`), а C++11+ допускает `>>`.

## Архитектура

- `Settings`: 4 новых `std::optional<bool>` поля, аксессоры, ключи YAML
  `InsideBraces`, `InsideEmptyBraces`, `InsideAngleBrackets`,
  `InsideEmptyAngleBrackets` в секции `Spacing`.
- `Spacing.cpp`:
  - обобщение текущего `collect_paren_edits` на пару разделителей с
    параметрами (типы открывающего/закрывающего токена, правило прилипания
    разделителей, разрешено ли слияние `>` + `>`);
  - проход фигурных скобок по всем узлам, проход угловых — только по
    `template_argument_list` / `template_parameter_list`;
  - `add_gap_edit`: защита от слияния токенов применяется только при
    удалении непустого разрыва (пустой разрыв не редактируется).
- `Formatter.cpp`: новые настройки копируются в `with_indent`, учитываются в
  `has_spacing_passes`.
- `TestSupport/TestSettings.h`: поля `Options`, `make`, `expect_eq`.

## Task list (TDD)

| # | Задача | RED-тест |
|---|--------|----------|
| 1 | Settings: 4 поля, парсинг YAML, аксессоры, дефолты nullopt | `SettingsAccessorTests.cpp`, `SettingsTestCases.h` |
| 2 | Фигурные скобки: `InsideBraces` / `InsideEmptyBraces` (true и false) | `SpacingBracesTests.cpp` |
| 3 | Угловые скобки: `InsideAngleBrackets` / `InsideEmptyAngleBrackets` (true и false, вложенные, `template<>`) | `SpacingAngleBracketsTests.cpp` |
| 4 | Сохранность: строки/комментарии/препроцессор/сравнения/`operator<`/`#include`, CRLF, multiline | новые файлы + `SpacingPreservationTests.cpp` |
| 5 | Устойчивость: битый вход и идемпотентность с новыми настройками | `SpacingRobustnessTests.cpp` |
| 6 | Пример конфига и README (EN/RU), тест примера конфига | `SettingsFileTests.cpp` |
| 7 | Чистая сборка, весь набор тестов, `code-reviewer`, TDD evidence-отчёт | — |

## Ограничения среза

- Нет отдельных настроек для разных видов фигурных скобок (блоки против
  `initializer_list`).
- Угловые скобки вне шаблонов (сравнения) не регулируются этими ключами.
- `#include <...>` не трогается (препроцессор).
