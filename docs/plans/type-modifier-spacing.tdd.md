# TDD evidence: пробелы вокруг модификаторов типов

Источник плана: [type-modifier-spacing.plan.md](type-modifier-spacing.plan.md).

## Пользовательские сценарии

- Как разработчик, я хочу единообразно располагать пробелы вокруг `&`, `&&`
  и `*` в объявлениях (`int& x`, `int & x` или `int &x`), чтобы код не
  пестрел случайными пробелами.
- Как разработчик, я хочу по-разному оформлять модификаторы в объявлениях
  переменных, параметрах и типе возврата, потому что в этих местах разные
  соглашения.
- Как разработчик, я хочу `Keep` по умолчанию, чтобы форматтер не менял то,
  что я не просил.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия | `cmake --build out/build/Debug` | PASS (no work to do) |
| T1 | Settings: enum `TypeModifierSpacing`, `TypeModifierSpacingSettings`, секция `Spacing.TypeModifiers` | `cmake --build out/build/Debug` | RED: ошибки компиляции C3646/C2039/C2653 (`TypeModifierSpacing`/`type_modifiers` отсутствуют); GREEN: 9 тестов `*TypeModifiers*` PASS |
| T2-T3 | Проход в `Spacing` + включение в `Formatter` | `--gtest_filter='TypeModifierSpacing/FormatterTypeModifierSpacingTest.*'` | RED: 23/26 FAILED (правки не применялись, текст без изменений); первая реализация: 6 FAILED (пропуск пробела перед модификатором из-за обёртки `init_declarator` → переход на навигацию по токенам); GREEN: 26/26; после граничных кейсов и правок по ревью 41/41 |
| T4 | Полный набор тестов | `RootFormatterTests.exe` | 611/611 PASS |
| T5 | Документация | `README.md`, `Documentation/ru/README.ru.md`, `config/format.example.yaml`; `SettingsExampleConfigTest.ShippedExampleConfigParses` | PASS |
| 9 | Чистая сборка и все наборы | `cmake --build out/build/Debug --clean-first`; `RootFormatterTests.exe`; `RootFormatterIntegrationTests.exe` | 611/611 unit + 18/18 integration PASS |

## Спецификация гарантий

| # | Гарантия | Тест | Тип | Результат |
|---|----------|------|-----|-----------|
| 1 | По умолчанию все три места — `Keep` | `SettingsTypeModifiersTest.DefaultsAreKeep` | unit | PASS |
| 2 | `Left`/`Middle`/`Right`/`Keep` разбираются из YAML | `SettingsTypeModifiersTest.ParsesStyles`, `ValidDocuments/TypeModifiersStyles`, `TypeModifiersKeep` | unit | PASS |
| 3 | Неизвестный стиль и немаппинговая секция — исключение | `InvalidDocuments/UnknownTypeModifierStyle`, `NonMappingTypeModifiersSection` | unit | PASS |
| 4 | Неизвестный вложенный ключ игнорируется | `SettingsTypeModifiersTest.UnknownKeyIsIgnored` | unit | PASS |
| 5 | Пример конфигурации остаётся валидным | `SettingsExampleConfigTest.ShippedExampleConfigParses` | unit | PASS |
| 6 | Переменные: Left/Middle/Right/Keep | `VariablesLeft`, `VariablesMiddle`, `VariablesRight`, `VariablesKeep` | unit | PASS |
| 7 | Поля и range-for | `FieldsAndRangeForLeft` | unit | PASS |
| 8 | Квалификаторы и цепочки | `QualifierLeft`, `QualifierMiddle`, `QualifierRight`, `QualifiedChainRight` | unit | PASS |
| 9 | `(` перед модификатором: указатель на функцию приклеен к имени | `FunctionPointerVariableStaysAttached` | unit | PASS |
| 10 | Несколько деклараторов через запятую | `MultipleDeclaratorsLeft/Middle/Right` | unit | PASS |
| 11 | Закрывающий `>` списка шаблона не раздвигается | `TemplateArgumentCloserLeft` | unit | PASS |
| 12 | Параметры функций, лямбд, шаблонов; абстрактные параметры; цепочки; указатель на функцию | `ParametersLeft/Middle/Right`, `LambdaParameterLeft`, `TemplateParameterRight`, `AbstractParameterLeft/Middle`, `ParameterChainMiddle`, `FunctionPointerParameterLeft` | unit | PASS |
| 13 | Тип возврата, определение функции, trailing return, метод, оператор преобразования | `ReturnTypeLeft/Middle/Right`, `ReturnTypeDefinitionLeft`, `TrailingReturnLeft`, `MemberFunctionReturnTypeLeft`, `ConversionOperatorReturnType` | unit | PASS |
| 14 | Контексты независимы: настройка одного не трогает другие | `OnlyVariablesConfigured` | unit | PASS |
| 15 | Без настроек поведение не меняется | `KeepByDefault` | unit | PASS |
| 16 | Строки, комментарии, препроцессор не трогаются | `StringsAndCommentsAreNotTouched`, `PreprocessorIsNotTouched` | unit | PASS |
| 17 | Композиция с `AroundOperators`, `AfterComma`, `InsideParentheses` | `AroundOperatorsAndTypeModifiersCompose`, `AfterCommaAndTypeModifiersCompose`, `InsideParenthesesAndTypeModifiersCompose` | unit | PASS |
| 18 | Повторный прогон не меняет результат | инвариант `expect_formatting` | unit | PASS |
| 19 | Меняются только пробелы (остальные символы сохраняются) | инвариант `expect_formatting` | unit | PASS |
| 20 | `&&` в переменных | `RvalueReferenceMiddle`, `RvalueReferenceRight` | unit | PASS |
| 21 | Вложенная лямбда в default-аргументе: внутренняя переменная не считается параметром | `NestedLambdaDefaultArgumentIsVariable` | unit | PASS |
| 22 | Касты и `sizeof` внутри объявления не трогаются, template-аргументы форматируются | `CastAndSizeofInsideDeclarationAreNotTouched`, `TemplateArgumentCloserLeft` | unit | PASS |

## Покрытие и известные пробелы

- Покрытие строками не измерялось: в репозитории не настроен
  coverage-инструмент для MSVC/CMake.
- Сознательно вне слайса (остаются как есть, задокументировано в README):
  касты `(int&)x`, `sizeof`, псевдонимы типов `using R = int&;` и
  `typedef int* ip;`, указатели на член `int A::* p`.
- Многострочные объявления не тестировались отдельно: правки идут только по
  чисто пробельным промежуткам (общий механизм `add_gap_edit`).
- MS-модификаторы указателя (`__ptr64`) отдельно не обрабатываются.

## Ревью

- Security-триггеры не затронуты (нет auth, БД, секретов, внешних путей) —
  `security-reviewer` по контракту пайплайна не требуется.
- `cpp-reviewer`: APPROVE с замечаниями, CRITICAL/HIGH нет. Исправлено
  TDD-циклом:
  - MEDIUM: `modifier_context` протекал через вложенные области — переменная
    внутри тела лямбды в default-аргументе классифицировалась как параметр.
    Обход теперь останавливается на ближайшем контексте
    (`declaration`/`field_declaration`/`for_range_loop`/`function_definition`),
    на `compound_statement` и на кастах/`sizeof`/`new`/псевдонимах.
    Регрессионный тест `NestedLambdaDefaultArgumentIsVariable`.
  - LOW: `contains_function_declarator` не учитывал
    `abstract_function_declarator` (операторы преобразования). Тест
    `ConversionOperatorReturnType`.
  - LOW: неточная формулировка README про касты/`sizeof` внутри объявления.
    Тест `CastAndSizeofInsideDeclarationAreNotTouched`, поведение разделено:
    template-аргументы в объявлении форматируются, касты/`sizeof` нет.
  - LOW: дублирование проверки «хотя бы один стиль задан» —
    `TypeModifierSpacingSettings::has_value()` используется в `Formatter` и
    `Spacing`.
  - LOW: добавлены кейсы Middle/Right для нескольких деклараторов, `&&`,
    параметра-указателя на функцию, типа возврата метода и композиции с
    `AfterComma`/`InsideParentheses`.
- Указатели на член и `typedef`-псевдонимы сознательно не покрыты;
  задокументированы в README и выше.

## Merge evidence

Checkpoint-коммиты не создавались: по правилам проекта коммиты делает только
человек. RED/GREEN зафиксированы в таблице выше и переносятся в тело
PR/squash-коммита.
