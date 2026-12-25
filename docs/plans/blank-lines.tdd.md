# TDD evidence: форматирование пустых строк (`BlankLines`)

Источник плана: [`docs/plans/blank-lines.plan.md`](blank-lines.plan.md)
(утверждён на GATE 1 2026-12-24). Решения GATE 1: имена ключей с правильным
`Definition`; `AfterAccessSpecifier` — точное число 1; строки препроцессора
считаются «остальными» объявлениями; корневой `FinalNewline` игнорируется с
предупреждением; `Settings::final_newline()` остаётся в C++ API.

## Пользовательские сценарии

- Как разработчик, я хочу ограничивать число пустых строк между объявлениями
  (`KeepMaxBlankLinesInDeclarations`) и внутри кода (`KeepMaxBlankLinesInCode`).
- Как разработчик, я хочу удалять пустые строки сразу после `{` и перед `}` в
  объявлениях и в коде (флаги `RemoveBlankLinesInsideCBIn*`).
- Как разработчик, я хочу задавать точное число пустых строк вокруг каждого вида
  объявлений/определений, namespace, спецификаторов доступа и «остальных»
  элементов (`CountOfBlankLines`).
- Как разработчик, я хочу, чтобы некорректные числовые/булевы значения настроек
  отклонялись с понятной ошибкой (защита от дураков, диапазон 0..16).
- Как разработчик, я хочу, чтобы `FinalNewline` находился в секции `BlankLines`
  и продолжал работать как раньше.
- Как разработчик, я хочу, чтобы содержимое комментариев, raw-строк и
  незавершённых токенов, а также переносы `\` в макросах не менялись.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `cmake --build out/build/Debug --clean-first`; оба exe | PASS: 626 unit, 18 integration |
| 1 | Тесты настроек (`SettingsAccessorTests`, `Valid/InvalidSettingsTestCases`): дефолты, разбор `BlankLines`/`CountOfBlankLines`, ошибки значений, перенос `FinalNewline` | `cmake --build out/build/Debug` | RED (compile-time): `MAX_BLANK_LINES` и `blank_lines` отсутствуют |
| 2 | `BlankLinesSettings`/`BlankLineCounts`, проверка границ в конструкторе, разбор YAML, `TestSettings::Options.blank_lines` | сборка, `RootFormatterTests.exe --gtest_filter=*Settings*` | После переноса YAML двух старых кейсов `FinalNewline*` в секцию `BlankLines`: 530/530 PASS |
| 3 | Новый файл `BlankLinesMaxTests.cpp` (19 кейсов), каркас прохода | сборка, `--gtest_filter=*BlankLinesMax*` | RED (runtime): 11/19 FAIL (прохода нет); после реализации 1 FAIL из-за ошибки отступа в ожидаемом тексте теста — исправлено, 684/684 PASS |
| 4 | `BlankLinesBracesTests.cpp` (15 кейсов), удаление пустых строк у `{`/`}` | `--gtest_filter=*BlankLinesBraces*` | RED (runtime): 9/15 FAIL (удаление не выполнялось); после реализации 3 FAIL: ожидание для инициализатора (исправлено на сохранение строк между элементами) + 2 старых теста (адаптированы в T6) |
| 5 | `BlankLinesCountsTests.cpp`: подсчёт вокруг всех видов элементов, спецификаторы доступа | `--gtest_filter=*BlankLinesCounts*` | RED (runtime): 3 FAIL: не было расширения короткой серии до нужного числа; 2 ожидания исправлены (`PureVirtualMethod...`, `StructAndEnum...`) |
| 6 | Расширение существующей серии при `wanted > count`, фикс ожиданий | фильтр `*BlankLinesCounts*:*BlankLinesBraces*:*BlankLinesMax*` | 70/70 PASS |
| 7 | `BlankLinesRobustnessTests.cpp` (пустой, пробельный, битый вход, комментарии, CRLF, большой прогон) и 2 CLI-интеграционных теста (форматирование, отказ при `-1`) | оба exe | 740/740 unit, 20/20 integration |
| 8 | Безопасность: `uint32_t` начала строк, разреженный индекс элементов с бинарным поиском, ранний выход на пустом входе, пропуск нулевых спанов, защита `npos`; тест `MillionBlankLinesAreClampedQuickly` | `--gtest_filter=*BlankLines*` | 109/109 PASS (1 млн пустых строк ~0,7 с в Debug) |
| 9 | Ревью `code-reviewer`: 0 CRITICAL, 3 HIGH, 4 MEDIUM, 5 LOW. HIGH: (1) `#if` внутри кода/enum/инициализатора считался списком объявлений, (2) функции с возвратом `T*`/`T&` классифицировались как Other, (3) вложенные class/struct/enum в классе классифицировались как Other | ревью-агент на diff | RED на старом коде подтверждён ревьюером; после фиксов добавлены регрессионные тесты |
| 10 | Фиксы ревью: флаг области объявлений при обходе; разворачивание `pointer_declarator`/`reference_declarator`; `type`-поле со спецификатором с телом; блок препроцессора — «остальной» элемент родительской области; разбиение `Apply` на помощников; сырые строки в тестах; `= delete` в комментариях; `FinalNewlineKeep` в секции `BlankLines`; форматирование парсера | сборка, все тесты | 748/748 unit (8 новых регрессионных тестов; удалён дублирующий 5k timing-тест) |
| 11 | Ревью `security-reviewer`: 0 CRITICAL, 0 HIGH, 2 MEDIUM (память на строку, скрытые инварианты), 1 LOW (тихое игнорирование корневого `FinalNewline` — намеренно по GATE 1) | ревью-агент | MEDIUM закрыты в шаге 8; LOW задокументирован в FORMATTING.md |
| 12 | Документация: `config/format.example.yaml`, `FORMATTING.md` (en/ru), `AGENTS.md`, `ARCHITECTURE.md`, `TESTING.md`, план и этот отчёт | — | Обновлено |
| 13 | Чистая сборка и полный прогон после всех фиксов | `cmake --build out/build/Debug --clean-first`; оба exe | PASS: 748/748 unit, 20/20 integration |
| 14 | Повторное ревью фиксов (`code-reviewer`): 0 CRITICAL/HIGH/MEDIUM, 2 LOW (комментарий `declares_type_definition`; бюджет времени теста 1 млн строк) | ревью-агент; финальная чистая сборка `--clean-first` и оба exe | Оба LOW закрыты (комментарий уточнён, бюджет 15 с); PASS: 748/748 unit, 20/20 integration |

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат |
|---|-------------------|------|-----|-----------|
| 1 | Значения по умолчанию совпадают с ТЗ (2/2/true/true; counts 1/1/1/0/1/0/1/1) | `SettingsBlankLinesTest.DefaultsMatchSpec` | unit | PASS |
| 2 | Конструктор отклоняет числа > `MAX_BLANK_LINES` | `SettingsBlankLinesTest.RejectsCountsOutOfRange` | unit | PASS |
| 3 | Корневой `FinalNewline` игнорируется (`Keep`), значение читается из `BlankLines.FinalNewline` | `SettingsBlankLinesTest.RootFinalNewlineIsIgnored`, `ValidDocuments/.../RootFinalNewlineIsIgnored`, `.../FinalNewlineAdd`, `.../FinalNewlineRemove`, `.../FinalNewlineKeep` | unit | PASS |
| 4 | Все ключи `BlankLines` и `CountOfBlankLines` разбираются; явный `null` даёт дефолт; неизвестные ключи игнорируются | `ValidDocuments/SettingsParseTest.ParsesDocument/BlankLines*`, `FormatSettings*`, `NullRootUsesDefaults` | unit | PASS |
| 5 | Неверные значения отклоняются: не mapping, отрицательные, дробные, нечисловые, нескалярные, >16, небулевы, неверный регистр | `InvalidDocuments/SettingsInvalidTest.ThrowsOnInvalidDocument/*` (11 новых кейсов) | unit | PASS |
| 6 | Пример конфигурации из репозитория разбирается | `SettingsExampleConfigTest.ShippedExampleConfigParses` | unit | PASS |
| 7 | `KeepMaxBlankLinesInDeclarations` и `KeepMaxBlankLinesInCode` независимо ограничивают серии (0, 1, 2; класс, namespace, вложенный метод, CRLF, пробельные строки) | `FormatterBlankLinesMaxTest` (19 кейсов) | unit | PASS |
| 8 | Пустые строки у `{`/`}` удаляются в коде и объявлениях при включённом флаге и сохраняются при выключенном; вложенный блок и инициализатор решаются по ближайшему блоку | `FormatterBlankLinesBracesTest` (15 кейсов) | unit | PASS |
| 9 | Точное число пустых строк вокруг функций (определения, однострочные, `= default`, объявления, `= 0`, шаблоны), типов (в т.ч. вложенных в класс и шаблонных), namespace, спецификаторов доступа, «остальных» и препроцессора | `FormatterBlankLinesCountsTest` | unit | PASS |
| 10 | Функции с возвратом `T*`, `T&`, `const char*`, `operator=` — объявления функций; указатель на функцию остаётся Other | `PointerAndReferenceReturningDeclarationsAreFunctions`, `FunctionPointerVariableIsOther` | unit | PASS |
| 11 | Блок препроцессора — «остальной» элемент внешней области (считается вокруг), элементы внутри сравниваются между собой | `PreprocessorBlockCountsAsOtherItem`, `PreprocessorBlockGetsBlankLinesWhenOtherCountIsOne`, `ItemsInsideIfdefBlockUseCounts` | unit | PASS |
| 12 | Внутри функции, enum и списка инициализации `#if` — обычный код: пустые строки сохраняются (до `KeepMax...`), вставка по counts не выполняется | `PreprocessorInsideFunctionIsCode`, `PreprocessorInsideFunctionDoesNotInsertStatementBlanks`, `PreprocessorInsideEnumKeepsEnumeratorBlanks`, `PreprocessorInsideInitializerListKeepsElementBlanks` | unit | PASS |
| 13 | Комментарии сохраняют разметку; пустые строки внутри raw-строк и блочных комментариев не меняются | `CommentLineKeepsBlankLinesAroundIt`, `CommentAttachedToFunctionStaysAttached`, `BlankLineAfterBraceWithTrailingCommentIsKept`, `BlankLinesInsideRawStringAreKept`, `BlankLinesInsideBlockCommentAreKept`, `CommentsOnlyKeepTheirBlankLines` | unit | PASS |
| 14 | Пустые строки в начале/конце файла не трогаются; строка после `\` защищена от удаления | `BlankRunsAtFileStartAndEndAreKept`, `BlankLineAfterLineContinuationIsKept` | unit | PASS |
| 15 | CRLF: ограничение/удаление/вставка сохраняют CRLF | `CrlfBlankRunsAreClamped`, `FunctionDefinitionsInsertedLineUsesCrlf`, `RemovesBlankLinesInsideBracesWithCrlf`, `KeepsCrlfBlankLineWithConfiguredCount` | unit | PASS |
| 16 | Идемпотентность: ожидаемый результат — неподвижная точка для каждого кейса | `expect_formatting` в `FormatterTestSupport.h` | unit | PASS |
| 17 | Устойчивость: пустой вход, пробельный вход, незакрытые скобки, 1 млн пустых строк | `FormatterBlankLinesRobustnessTest` (7 кейсов) | unit | PASS |
| 18 | CLI применяет настройки `BlankLines` и возвращает ошибку на отрицательное значение | `Formats/CliIntegrationFormatTest.../BlankLinesCountsAndRemoval`, `FailingInvocations/CliIntegrationFailureTest.../NegativeBlankLinesCount` | integration | PASS |
| 19 | Старые тесты адаптированы к новым дефолтам с сохранением исходной семантики (см. ниже) | перечислены в отчёте | unit | PASS |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) не настроен; процент не измеряется.
  Новые ветки покрыты тестами: значения по умолчанию, разбор и ошибки YAML,
  обе области `KeepMax`, оба флага удаления, все виды элементов counts,
  вложенные типы, препроцессор (строки, блоки, внутри кода/enum/инициализатора,
  перенос `\`), комментарии, CRLF, идемпотентность, большой вход.
- Правило скобок текстовое: строка, оканчивающаяся `{` (в т.ч. макрос), и строка,
  начинающаяся с `}`, считаются скобочными; пустые строки между сигнатурой и `{`
  не удаляются (только ограничиваются `KeepMax...`).
- Серии, соседние с комментариями, сохраняют разметку автора (кроме лимита).
- Формы дерева при восстановлении после ошибок не фаззились исчерпывающе;
  нулевые спаны и пустой вход защищены явно.
- В смешанных переводах строк вставленная пустая строка получает окончание по
  общим правилам прохода строк (LF), как и остальные вставленные строки.

## Адаптация существующих тестов (T6)

- `BasicIndentTests/ClassMembersAndAccessSpecifiers`, `BraceStyleAllmanTests/AllmanClassInNamespace` — добавлены пустые строки вокруг `public:`/`private:` по умолчанию; проверка отступов сохранена.
- `PreprocessorIndentTests/MacroContinuationLinesArePreserved`, `BraceStyleAllmanTests/AllmanDoesNotTouchMacroBraces` — добавлена пустая строка между макросом/директивой и определением функции (Other 0 vs FunctionDefinition 1).
- `SpacingTypeModifiersTests/FieldsAndRangeForLeft`, `KeepByDefault`, `OnlyVariablesConfigured`, `ReturnTypeLeft` — добавлены пустые строки между соседними элементами по умолчанию; проверка пробелов вокруг `*`/`&` сохранена.
- `FormatterLineEndingTests/CrlfBlankLinesStayEmpty`, `WhitespaceAndLineEndingTests/CrlfBlankLineBecomesEmpty` — зафиксировано `AroundOtherDefinitionsAndDeclarations: 1`, чтобы пустая CRLF-строка осталась и проверялась её пустота.
- `WhitespaceAndLineEndingTests/BlankLinesStayEmpty` (переведён на `FormatSettingsCase`), `IndentKeepTests/KeepBlankLinesStayEmpty` — зафиксировано `RemoveBlankLinesInsideCBInCode: false`, чтобы пустые строки внутри скобок остались и проверялась их пустота/отсутствие отступа.
- `FormatterLargeInputTests/LargeInputIsFormattedConsistently`, `ManySingleLineBlocksAreExpandedCorrectly` — ожидается пустая строка между соседними определениями функций; число переводов строк `4*N - 1`.

## Исправления по ревью (`/orch-refine-code`, 2026-12-24)

Запрос: «Исправь все о чем ты писал выше» — закрыть 4 пункта ревью
`/orch-add-feature`. GATE 1 подтвердил: пункты 1–2 (исправление неверной
классификации, меняют вывод) идут как дефекты с RED-тестом первым, пункты 3–4 —
только тесты. Базовая линия до правок: 748/748 unit, 20/20 integration
(коммит `215e87c`).

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| T1 | Дефект 1: объявления conversion-операторов (`operator bool() const;`) — объявления функций. Тест `ConversionOperatorDeclarationsAreFunctions` | сборка; `--gtest_filter=*ConversionOperatorDeclarationsAreFunctions*` | RED (runtime): 1 FAILED — фактический вывод без пустых строк после `operator bool() const;` и `operator int() const;` |
| T2 | Фикс 1: в `declares_function` принимать `operator_cast` в поле `declarator` | `--gtest_filter=*Counts*` | GREEN: 48/48 PASS |
| T3 | Дефект 2: блок `extern "C" { ... }` — «остальной» элемент counts. Тесты `ExternCBlockCountsAsOtherItem`, `ExternCBlockGetsBlankLinesWhenOtherCountIsOne` | сборка; `--gtest_filter=*ExternCBlock*` | RED (runtime): 2 FAILED — строки вокруг блока не удалялись при 0 и не вставлялись при 1 |
| T4 | Фикс 2: в `collect_region_items` убрать специальный пропуск `has_transparent_body`, вести блок через общую ветку `ItemKind::Other` (как блок препроцессора); обновлены `FORMATTING.md` (en/ru) | `--gtest_filter=*Counts*` | GREEN: 50/50 PASS |
| T5 | Пункт 3: `MillionBlankLinesAreClampedQuickly` переведён на raw string literals `R"(...)"` | сборка | GREEN (поведение не менялось) |
| T6 | Пункт 4: характеризационный тест `CommentAdjacentRunIsClampedByKeepMax` (3 пустые строки у комментария → 2 при пределе 2) | сборка | GREEN без правок кода |
| T7 | Полный прогон unit + integration | оба exe | 752/752 unit, 20/20 integration |
| T8 | Ревью дельты `code-reviewer`, чистая сборка `--clean-first`, полный прогон | ревью-агент; `cmake --build out/build/Debug --clean-first`; оба exe | PASS: 752/752 unit, 20/20 integration |

Добавленные гарантии:

| # | Что гарантируется | Тест | Тип | Результат |
|---|-------------------|------|-----|-----------|
| 20 | Объявления conversion-операторов относятся к объявлениям функций (точное число пустых строк вокруг) | `ConversionOperatorDeclarationsAreFunctions` | unit | PASS |
| 21 | Блок `extern "C" { ... }` — «остальной» элемент внешней области: строки вокруг него подчиняются `AroundOtherDefinitionsAndDeclarations`, элементы внутри сравниваются между собой | `ExternCBlockCountsAsOtherItem`, `ExternCBlockGetsBlankLinesWhenOtherCountIsOne` | unit | PASS |
| 22 | Зажим `KeepMax...` применяется к сериям рядом с комментариями (3 → 2 при пределе 2) | `CommentAdjacentRunIsClampedByKeepMax` | unit | PASS |

## Merge evidence

Чекпойнт-коммиты не создавались: правила репозитория (AGENTS.md, раздел 7)
запрещают агенту коммитить, а оркестратор требует подтверждения перед коммитом
(GATE 2). Сводка RED/GREEN сохранена в этом отчёте и будет включена в тело
коммита при слиянии.
