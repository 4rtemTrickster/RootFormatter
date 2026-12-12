# TDD evidence: нормализация пробелов (spacing)

Источник плана: [spacing.plan.md](spacing.plan.md).

## Пользовательские сценарии

- Как разработчик, я хочу приводить пробелы вокруг операторов к единому виду
  (`a + b`, `x = 1`), чтобы код не пестрел случайными пробелами.
- Как разработчик, я хочу управлять пробелом после запятой и перед скобкой
  ключевого слова независимо, потому что в разных проектах разные стили.
- Как разработчик, я хочу tri-state ключи: не указывать ключ (keep),
  `true` (канонический вид) или `false` (сжать), чтобы форматтер не менял
  то, что я не просил.
- Как разработчик, я хочу, чтобы форматтер никогда не менял содержимое
  строк, raw string, комментариев и препроцессора.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия | `RootFormatterTests.exe` | 268/268 PASS |
| T1 | Settings: `std::optional<bool>` + секция `spacing` | `cmake --build ... --target RootFormatterTests` | RED: compile-ошибка (`around_operators` отсутствует у `Settings`); GREEN: 276/276 PASS |
| T2 | Выделение `TextEdits` из `BraceLayout` | `RootFormatterTests.exe` | 276/276 PASS (поведение скобок не изменилось) |
| T3 | Проход `Spacing` + операторы | `--gtest_filter="Spacing/*"` | RED: 10 кейсов FAILED; GREEN: 15/15 PASS |
| T4 | Запятые и `;` в `for` | там же | RED: 6 кейсов FAILED; GREEN: 25/25 PASS |
| T5 | Скобки ключевых слов | там же | RED: новые кейсы падали; GREEN после исправления `catch` (скобка внутри `parameter_list`): 33/33 PASS, полный набор 309/309 PASS |
| T6 | Устойчивость и невмешательство | `--gtest_filter="*Spacing*"` | первая попытка: compile-ошибка (вложенный raw string с тем же разделителем) → разделитель `CPP`; затем 1 FAILED из-за неверного ожидания теста (raw string сохранён, а `=` нормализован) → GREEN: полный набор 318/318 PASS |
| T7 | Документация | визуальная проверка `README.md`, `config/format.example.yaml` | PASS |
| 9 | Чистая сборка и все наборы | `cmake --build out/build/Debug --clean-first`; `RootFormatterTests.exe`; `RootFormatterIntegrationTests.exe` | 318/318 unit + 17/17 integration PASS |

## Спецификация гарантий

| # | Гарантия | Тест | Тип | Результат |
|---|----------|------|-----|-----------|
| 1 | Дефолт — все ключи `nullopt` (keep) | `SettingsSpacingTest.DefaultsAreKeep` | unit | PASS |
| 2 | `true`/`false` разбираются; неизвестное значение — исключение; неизвестный ключ игнорируется | `SettingsSpacingTest`, `InvalidDocuments/NonBoolSpacingValue`, `NonMappingSpacingSection` | unit | PASS |
| 3 | Явный `null` в YAML = keep | `SettingsSpacingTest.ExplicitNullValueIsKeep` | unit | PASS |
| 4 | Все опции вместе читаются из файла | `ValidFiles/AllOptionsTogether` | unit | PASS |
| 5 | Пробелы вокруг бинарных, присваивающих, тернарных операторов и `=` в параметрах | `OperatorsAroundBinary`, `OperatorsAroundComparison`, `OperatorsAroundAssignment`, `OperatorsAroundTernary`, `OperatorsAroundDefaultArgument` | unit | PASS |
| 6 | Унарные операторы и доступ к члену приклеены | `OperatorsAttachUnary`, `OperatorsAttachMemberAccess` | unit | PASS |
| 7 | `false` сжимает пробелы, не сливая токены | `CompactBinary`, `CompactKeepsTokenBoundaries`, `CompactTernary` | unit | PASS |
| 8 | Пробел рядом с `<`/`>` при сжатии сохраняется | `CompactKeepsSpacesAroundAngles` | unit | PASS |
| 9 | Запятая: пробел после, ничего перед; хвостовая запятая не превращается в `, }` | `CommaAfterArguments`, `CommaAfterTemplateArguments`, `CommaAfterInitializerList`, `CommaKeepsTrailingComma`, `CommaRemovedWhenFalse` | unit | PASS |
| 10 | `;` в заголовке `for`: пробел после, `for(;;)` не меняется | `ForSemicolonsSpaced`, `ForSemicolonsCompact`, `ForEmptyHeaderKeepsCompact` | unit | PASS |
| 11 | Скобки ключевых слов: пробел при `true`, удаление при `false`, включая `catch`, `if constexpr`, do-while | `KeywordParensSpaced`, `KeywordParensSpacedFor`, `KeywordParensSpacedCatch`, `KeywordParensSpacedIfConstexpr`, `KeywordParensSpacedDoWhile`, `KeywordParensRemovedWhenFalse` | unit | PASS |
| 12 | Строки, raw string, комментарии, препроцессор, шаблоны, `operator<<`, `operator,` не трогаются | `SpacingDoesNotTouchStringAndComment`, `SpacingDoesNotTouchRawString`, `SpacingDoesNotTouchPreprocessor`, `SpacingDoesNotTouchTemplates`, `OperatorsDoNotTouchOperatorName`, `CommaDoesNotTouchMacroParameters`, `CommaDoesNotTouchOperatorName`, `KeywordParensDoNotTouchMacroDirectives` | unit | PASS |
| 13 | Переводы строк не склеиваются и не вставляются | `OperatorsDoNotJoinLines` | unit | PASS |
| 14 | CRLF сохраняется | `SpacingCrlfPreserved` | unit | PASS |
| 15 | Повторный прогон не меняет результат (для каждого кейса) | инвариант `expect_formatting` | unit | PASS |
| 16 | Битый вход не бросает исключение | `FormatterSpacingRobustnessTest.MalformedInputDoesNotThrow` | unit | PASS |
| 17 | Большой вход обрабатывается и идемпотентен | `FormatterSpacingLargeInputTest.FormatsManyLines` (5000 строк) | unit | PASS |

## Покрытие и известные пробелы

- Покрытие строками не измерялось: в репозитории не настроен coverage-инструмент
  для MSVC/CMake. Матрица кейсов покрывает основные ветки каждой категории
  (true/false/keep), но не все комбинации настроек и граничные случаи: полный
  список непокрытых кейсов собран нативным `cpp-reviewer` (словесные операторы,
  `false`-ветки всех ключевых слов, взаимодействие spacing × braces × indent,
  многострочный CRLF, табы в промежутках, юнит-тесты `SpanSet` и др.).
- Скобки вызовов/`sizeof`/кастов (`foo (x)` → `foo(x)`) сознательно вне v1:
  с tri-state семантикой это отдельный флаг (см. план).
- Комментарий между оператором и операндом не переставляется: правки только
  на чисто пробельных промежутках.

## Ревью

- Security-триггеры не затронуты (нет auth, БД, секретов, внешних путей) —
  `security-reviewer` по контракту пайплайна не требуется.
- Нативное ревью ветки (`cpp-reviewer`, orch-review workflow в окружении
  недоступен): 1 HIGH + 3 MEDIUM + LOW. HIGH/MEDIUM исправлены TDD-циклом:
  - HIGH: словесные операторы (`not`, `compl`, `and`, `or`, `xor`, `not_eq`)
    слипались с операндами (`notx`, `aandc`). Guard расширен на пары
    «идентификатор + идентификатор».
  - MEDIUM: guard слияния токенов дополнен pp-number (`1.`), `->*`, `.*` и
    digraph-парами.
  - MEDIUM: скан заголовка `for` больше не заходит в тело лямбды (проверка по
    предкам токена).
  - MEDIUM: `TextEdits::Apply` пропускает пересекающиеся и выходящие за
    границы правки вместо underflow.
  - Регрессионные тесты: `WordOperatorsKeepSpaces`,
    `CompactWordOperatorsKeepSpaces`, `CompactKeepsPointerToMember`,
    `CompactKeepsNumberMemberAccess`, `ForHeaderLambdaBodyIsNotTouched`,
    `TextEditsTest` (5 кейсов). Итог: 328/328 unit PASS.
  - LOW-замечания также исправлены: склейка `{` в single_line attach,
    инварианты `SpanSet` (пустые диапазоны, идемпотентный finalize,
    contains_start_in до finalize), parent-поиск только для ':', русские
    комментарии, boost-алгоритмы вместо std, незакрытый литерал в конце файла
    без '\n'. Новые тесты: `SingleLineAttachJoinsOpenBraceOnOwnLine`,
    `SpanSetTest` (3 кейса), `UnterminatedRawStringIsNotCompleted`.
    Итог: 333/333 unit PASS.

## Merge evidence

Checkpoint-коммиты не создавались: ворота Gate 2 требуют подтверждения перед
коммитом. RED/GREEN по задачам зафиксированы в таблице выше; их можно перенести
в тело PR/squash-коммита.
