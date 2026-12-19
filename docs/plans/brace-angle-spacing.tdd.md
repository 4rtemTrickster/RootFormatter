# TDD evidence: пробелы внутри фигурных `{}` и угловых `<>` скобок

Источник плана: [brace-angle-spacing.plan.md](brace-angle-spacing.plan.md)
(GATE 1 одобрен). Запрос: «Доработка форматирования пробелов в скобках. По
аналогии для `()` нужно реализовать подобный функционал для фигурных скобок
`{}` и для угловых скобок `<>`. Примеры: `{blabla}` -> `{ blabla }`,
`{ blabla }` -> `{blabla}`, `<blabla>` -> `< blabla >`,
`< blabla >` -> `<blabla>`. Имена настроек на твоё усмотрение».

Имена настроек: `InsideBraces`, `InsideEmptyBraces`,
`InsideAngleBrackets`, `InsideEmptyAngleBrackets` — по аналогии с
`InsideParentheses` / `InsideEmptyParentheses`. Все tri-state
(`true` | `false` | отсутствует — keep).

## Пользовательские сценарии

- Как разработчик, я хочу включать пробелы внутри фигурных скобок, чтобы
  однострочные блоки и `initializer_list` выглядели как `{ a }`, и выключать,
  чтобы получить `{a}`.
- Как разработчик, я хочу то же для угловых скобок шаблонов
  (`vector< int >` / `vector<int>`), не затрагивая сравнения, сдвиги,
  `#include <...>` и `operator<`.
- Как разработчик, я хочу отдельно управлять пустыми парами (`{ }` / `{}`,
  `template< >` / `template<>`).
- Как разработчик, я хочу, чтобы многострочные конструкции, строки,
  комментарии и препроцессор не менялись.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `cmake --build out/build/Debug --clean-first`, оба exe | PASS: 462 unit, 18 integration |
| 1 | Тесты настроек: поля `TestSettings::Options`, дефолты и разбор в `SettingsAccessorTests.cpp`, кейсы в `SettingsTestCases.h`, ожидания примера конфига в `SettingsFileTests.cpp` | `cmake --build out/build/Debug` | RED (compile-time): `C2039: "inside_braces" не является членом "Settings"` (и остальные три ключа) |
| 2 | Settings: 4 поля `std::optional<bool>`, аксессоры, ключи YAML `InsideBraces`, `InsideEmptyBraces`, `InsideAngleBrackets`, `InsideEmptyAngleBrackets`; `with_indent` переносит их | сборка, полный `RootFormatterTests.exe` | GREEN: 470/470 (8 новых случаев настроек) |
| 3 | Новые `SpacingBracesTests.cpp` и `SpacingAngleBracketsTests.cpp` (+ регистрация в CMake), кейс сохранности в `SpacingPreservationTests.cpp`, новые настройки в `SpacingRobustnessTests.cpp` | `cmake --build out/build/Debug`, полный прогон | RED: 521 тестов, 486 PASS, 35 FAILED (новые кейсы) |
| 4 | `Spacing.cpp`: обобщение прохода скобок (`collect_bracket_edits` + `collect_pair_edits`), правила прилипания разделителей, защита `add_gap_edit` от слияния `>` + `>` в шаблонах; `Formatter.cpp`: новые ключи в `has_spacing_passes` | полный прогон | 519/521: два кейса с вложенными `{}` падали из-за неверных ожиданий (разрыв после запятой принадлежит проходу `AfterComma`, который в кейсе не был включён) |
| 5 | Исправление ожиданий: вложенные кейсы с `after_comma = true` | полный прогон | GREEN: 521/521 unit |
| 6 | Пример конфига, README (EN/RU), счётчик тестов в `docs/TESTING.md` | `SettingsExampleConfigTest.ShippedExampleConfigParses`, прогон | PASS |
| 7 | Ревью `cpp-reviewer` | ревью-агент на diff + пробы через собранный `RootFormatter.exe` | CRITICAL/HIGH нет. MEDIUM: две вставки в один пустой разрыв не дедуплицируются (`f(){)` -> `f( ){  )`, второй прогон -> `f( ){ )`). LOW: невыровненные строки, пробелы покрытия (namespace, оба угловых ключа вместе, CRLF-сжатие, digraph-граница, malformed-кейсы) |
| 8 | Фикс дедупликации: одинаковые диапазоны (включая нулевые вставки) — побеждает первая правка; регрессионные и новые кейсы | старый бинарник: `f(){)` -> `f( ){  )`; после фикса: `f( ){ )`; полный прогон | GREEN: 528/528 unit |
| 9 | Чистая сборка | `cmake --build out/build/Debug --clean-first`, оба exe | PASS: 528 unit + 18 integration |

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат | Доказательство |
|---|-------------------|------|-----|-----------|----------------|
| 1 | 4 новых ключа разбираются из YAML (`true` и `false`), дефолт — keep | `SettingsSpacingTest.*`, `ValidDocuments/SettingsParseTest/*Inside*` | unit | PASS | `RootFormatterTests.exe` |
| 2 | Пример конфига из репозитория разбирается с новыми ключами | `SettingsExampleConfigTest.ShippedExampleConfigParses` | unit | PASS | там же |
| 3 | `InsideBraces: true` даёт `{ a }` в блоках (`{g();}` -> `{ g(); }`), в т.ч. после `;` | `BracesInsidePadded`, `BracesInsideSingleSpace`, `BracesInsideBlockStatement` | unit | PASS | там же |
| 4 | `InsideBraces` работает в `initializer_list`, enum, struct, лямбдах | `BracesInsideInitializerList`, `BracesInsideEnum`, `BracesInsideStruct`, `BracesInsideLambda` | unit | PASS | там же |
| 5 | Вложенные `{}` обрабатываются попарно | `BracesInsideNested`, `BracesInsideCompactedNested` | unit | PASS | там же |
| 6 | Пустая пара управляется только `InsideEmptyBraces` | `BracesInsideDoesNotTouchEmpty`, `EmptyBracesSpaced`, `EmptyBracesCompacted`, `EmptyBracesDoesNotTouchNonEmpty`, `BothBraceSettingsTogether` | unit | PASS | там же |
| 7 | Комментарий внутри — не пустая пара; `InsideEmptyBraces` её не трогает | `BracesInsideKeepsComment`, `CommentOnlyBracesIsNotEmpty`, `CommentOnlyBracesIgnoreEmptySetting` | unit | PASS | там же |
| 8 | Многострочные пары не меняются | `BracesInsideDoesNotTouchMultiLine`, `BracesInsideCompactedDoesNotTouchMultiLine`, `AnglesInsideDoesNotTouchMultiLine` | unit | PASS | там же |
| 9 | Строки и препроцессор не меняются | `BracesInsideDoesNotTouchString`, `BracesInsideDoesNotTouchPreprocessor`, `BraceAndAngleSpacingDoNotTouchStringsAndPreprocessor` | unit | PASS | там же |
| 10 | Запятая «прилипает» к скобке, `;` в фигурных скобках — нет | `BracesInsideWithComma`, `BracesInsideTrailingComma` | unit | PASS | там же |
| 11 | Проходы комбинируются (операторы, круглые скобки) | `BracesInsideWithOperators`, `BracesInsideWithParens`, `AnglesInsideWithOperators` | unit | PASS | там же |
| 12 | `InsideBraces: false` сжимает пробелы | `BracesInsideCompacted`, `BracesInsideCompactedNested` | unit | PASS | там же |
| 13 | `InsideAngleBrackets: true` даёт `< a >` в аргументах и параметрах шаблона, включая вложенные | `AnglesInsidePadded`, `AnglesInsideSingleSpace`, `AnglesInsideNestedPadded`, `AnglesInsideTemplateParameterList`, `AnglesInsideFunctionTemplate` | unit | PASS | там же |
| 14 | `InsideAngleBrackets: false` сжимает вложенные закрытия до `>>` | `AnglesInsideCompacted`, `AnglesInsideNestedCompacted`, `AnglesInsideCompactedTemplateParameterList` | unit | PASS | там же |
| 15 | Пустая пара шаблона (`template<>`) управляется отдельно | `AnglesInsideDoesNotTouchEmpty`, `EmptyAnglesSpaced`, `EmptyAnglesCompacted`, `EmptyAnglesDoesNotTouchNonEmpty` | unit | PASS | там же |
| 16 | Сравнения, сдвиги, `#include`, `operator<` не трогаются угловыми настройками | `AnglesInsideDoesNotTouchComparison`, `AnglesInsideDoesNotTouchShift`, `AnglesInsideDoesNotTouchInclude`, `AnglesInsideDoesNotTouchOperatorName` | unit | PASS | там же |
| 17 | Запятая и комментарий внутри угловых скобок | `AnglesInsideWithComma`, `AnglesInsideKeepsComment` | unit | PASS | там же |
| 18 | CRLF сохраняется | `BracesInsideCrlfPreserved`, `AnglesInsideCrlfPreserved` | unit | PASS | там же |
| 19 | Без ключей поведение не меняется (keep) | `BracesKeepWhenUnset`, `AnglesKeepWhenUnset` | unit | PASS | там же |
| 20 | Битый вход не бросает исключение, форматирование стабильно, в т.ч. соседние непарные скобки | `FormatterSpacingRobustnessTest.*`, `FormatterSpacingMalformedInputTest.*` (`AdjacentMismatchedBrackets`, `AdjacentMismatchedBracketsReversed`) | unit | PASS | там же |
| 21 | Повторное форматирование идемпотентно | проверка фиксированной точки в `expect_formatting` для каждого кейса | unit | PASS | там же |
| 22 | Оба угловых ключа работают вместе | `BothAngleSettingsTogether` | unit | PASS | там же |
| 23 | Фигурные скобки в теле namespace | `BracesInsideNamespace` | unit | PASS | там же |
| 24 | Сжатие сохраняет CRLF и границу digraph (`<:` не склеивается) | `EmptyBracesCompactedCrlfPreserved`, `AnglesInsideCompactedCrlfPreserved`, `AnglesInsideCompactedKeepsDigraphBoundary` | unit | PASS | там же |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен, процент не
  измеряется. Новый код покрыт кейсами: все 4 ключа в обоих состояниях,
  пустые и непустые пары, вложенность, запятая/точка с запятой, комментарий,
  строки, препроцессор, многострочность, CRLF, сравнения/сдвиги/`#include`/
  `operator<`, комбинации проходов, битый вход, идемпотентность.
- Угловые настройки применяются только к `template_argument_list` и
  `template_parameter_list`: это осознанное ограничение, чтобы не спорить с
  проходом операторов вокруг `<`/`>`.
- Нет отдельных настроек для разных видов фигурных скобок (блоки против
  `initializer_list`) — как и у круглых скобок нет разделения по контексту.
- При сжатии вложенных закрытий `> >` -> `>>` слияние разрешено только для
  пары `>` + `>`: tree-sitter-cpp в контексте шаблона лексит `>>` как два
  закрывающих токена, а C++11+ допускает такую запись. Для остальных пар
  защита от слияния токенов сохранена.

## Merge evidence

- RED (настройки): compile-time `C2039` для `inside_braces`,
  `inside_empty_braces`, `inside_angle_brackets`,
  `inside_empty_angle_brackets`.
- RED (форматирование): 521 тестов, 486 PASS, 35 FAILED.
- Ревью-фикс: `f(){)` до фикса -> `f( ){  )` (нестабильно), после -> `f( ){ )`.
- GREEN: 528/528 unit, 18/18 integration на чистой сборке.
