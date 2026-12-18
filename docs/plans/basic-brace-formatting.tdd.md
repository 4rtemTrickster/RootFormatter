# TDD evidence: базовое форматирование фигурных скобок

Источник плана: [basic-brace-formatting.plan.md](basic-brace-formatting.plan.md).

## Пользовательские сценарии

- Как разработчик, я хочу приводить расположение скобок к стилю Attach или
  Allman через YAML-конфиг, чтобы код проекта был единообразным.
- Как разработчик, я хочу управлять однострочными блоками отдельным
  параметром, чтобы `if (x) { y(); }` либо оставался как есть, либо
  разбивался на многострочную конструкцию.
- Как разработчик, я хочу значение `leave`, чтобы форматтер не трогал
  раскладку скобок, если она меня не интересует.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `RootFormatterTests.exe`, `RootFormatterIntegrationTests.exe` | 90 unit + 5 integration PASS |
| 1 | Settings: `BraceStyle`, секция `braces` | `cmake --build ... --target RootFormatterTests` | RED: compile-ошибка `C2653: BraceStyle: не является именем класса или пространства имён`; GREEN: 50 settings-тестов PASS |
| 2-5 | `BraceLayout`: Allman/Attach/Leave для многострочных блоков | `RootFormatterTests.exe --gtest_filter='*FormatterSettings*'` | RED: 18 из 25 FAILED; GREEN: 25/25 PASS |
| 6 | `single_line`: расширение однострочных блоков | там же | покрыто теми же прогонами |
| 7 | Исключения и идемпотентность | `RootFormatterTests.exe` | 145/145 PASS |
| 8 | CLI-интеграция | `RootFormatterIntegrationTests.exe` | 8/8 PASS |
| 9 | Чистая сборка | `cmake --build out/build/Debug --clean-first` | PASS (финальная сборка после исправлений ревью) |

## Спецификация гарантий

| # | Гарантия | Тест | Тип | Результат |
|---|----------|------|-----|-----------|
| 1 | Дефолты — `leave`/`leave`: раскладка скобок не меняется | `ValidSettingsCase/DefaultsOnEmptyDocument`, `LeaveKeepsBraceLayout` | unit | PASS |
| 2 | `braces.style: attach/allman/leave` и `braces.single_line` разбираются | `SettingsParseTest`, `SettingsFileTest` | unit | PASS |
| 3 | Неизвестный стиль и не-мэппинг секции `braces` — исключение | `SettingsInvalidTest`, `SettingsInvalidFileTest` | unit | PASS |
| 4 | Allman переносит `{` функций, if/else, class, namespace, try/catch, do/while | `AllmanFunctionBody`, `AllmanIfElse`, `AllmanClassInNamespace`, `AllmanDoWhile`, `AllmanTryCatch` | unit | PASS |
| 5 | Attach склеивает `{`, `} else {`, `} while (x);` | `AttachFromAllman`, `AttachIfElse`, `AttachDoWhile` | unit | PASS |
| 6 | Attach не склеивает обычный while-цикл с предыдущим `}` | `AttachDoesNotJoinPlainWhileLoop` | unit | PASS |
| 7 | `single_line: attach/allman` разбивает однострочные блоки, включая `} else {` | `SingleLineAttachFunction`, `SingleLineAllmanFunction`, `SingleLineAttachIfElse`, `SingleLineAllmanIfElse`, `SingleLineAttachJoinsElseFromNextLine` | unit | PASS |
| 8 | initializer_list, строки, комментарии, макросы не перестраиваются | `AllmanDoesNotTouchInitializerList`, `AllmanDoesNotTouchStringAndCommentBraces`, `AllmanDoesNotTouchMacroBraces` | unit | PASS |
| 9 | Пустые блоки `{}` не расширяются | `SingleLineAttachDoesNotExpandEmptyBlock` | unit | PASS |
| 10 | CRLF-вход нормализуется | `AllmanCrlfInput` | unit | PASS |
| 11 | Повторный прогон не меняет результат, в т.ч. при обоих параметрах сразу | `FormatterIdempotencyTest` (6 новых кейсов стилей скобок) | unit | PASS |
| 12 | CLI применяет `braces.style`/`single_line` из YAML | `CliIntegrationFormatTest` (`AllmanBraces`, `SingleLineAttach`, `SingleLineAllman`) | integration | PASS |
| 13 | `{` не склеивается через `\`-перенос и внутрь продолжения макроса | `AttachDoesNotJoinAfterLineSplice`, `AttachDoesNotJoinBraceIntoMacroContinuation` | unit | PASS |
| 14 | `{` склеивается с заголовком, содержащим `//` в строке | `AttachJoinsHeaderEndingWithStringContainingSlashes` | unit | PASS |
| 15 | Attach с CRLF, single_line для enum/struct/do-while | `AttachCrlfInput`, `SingleLineAttachEnum`, `SingleLineAttachStruct`, `SingleLineAttachDoWhile`, `SingleLineAllmanDoWhile` | unit | PASS |
| 16 | `{` переносится перед заканчивающим строку комментарием (Attach) и ниже него (Allman), комментарий остаётся | `AttachJoinsOpenBraceBeforeLineComment`, `AttachJoinsBeforeMultilineBlockComment`, `AllmanMovesOpenBraceBelowLineComment`, `AllmanMovesOpenBraceBelowBlockComment`, `AllmanMovesOpenBraceBelowMultilineBlockComment` | unit | PASS |

## Ревью

`code-reviewer` нашёл, среди прочего: H1 (склейка `{` через `\`-перенос или
внутрь тела макроса), H2 (неидемпотентность при одновременно заданных
`braces.style` и `braces.single_line`), M1 (дублирование tree-sitter
хелперов), M3 (эвристики по подстроке при склейке), L1 (мутация аргумента в
`apply_edits`).

Исправлено:

- H1/M3: склейка `{` запрещена после `\`, после комментария и внутри
  `preproc_arg`; проверка идёт по дереву, а не по подстроке.
- H2: проходы повторяются до неподвижной точки (не более 5 итераций) плюс
  тесты идемпотентности с обоими параметрами.
- M1: общие хелперы вынесены в `RootFormatterLib/src/TS/NodeUtils.h/.cpp`.
- L1: `apply_edits` принимает вектор правок по значению.
- L5: повторный парсинг только когда текст действительно изменился.
- L2 (позже): `{` переносится перед заканчивающим строку комментарием, а в
  Allman - ниже него; комментарий остаётся на месте
  (`AttachJoinsOpenBraceBeforeLineComment`, `AllmanMovesOpenBraceBelowLineComment`).

Не исправлено, задокументировано:

- L4: `BraceLayout::Apply*` рассчитаны на вход не больше 4 ГиБ; проверка
  размера выполняется в `Formatter::format`.
- L6: завышенный отступ в цепочках `else if` — существовавшая до этого диффа
  проблема прохода отступов, не связана с форматированием скобок.

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен, процент не
  измерялся. Новый код покрыт кейсами по веткам: оба стиля, оба параметра,
  `leave`, исключения, идемпотентность.
- Базовый срез не перестраивает скобки, если на строке есть код с обеих
  сторон скобки (`if (x) { foo();` без закрытия на той же строке).
- Пустые блоки не расширяются.
- Раздельные настройки по конструкциям (как `BraceWrapping` у clang-format)
  и дополнительные стили (Stroustrup, GNU) оставлены на следующий срез.

## Merge evidence

Чекпойнт-коммиты не создавались: оркестратор требует подтверждения перед
коммитом (GATE 2). RED/GREEN-сводка сохранена в этом отчёте и будет включена
в тело коммита при слиянии.
