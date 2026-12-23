# TDD evidence: пробел перед списком параметров шаблона

Источник плана: [before-angle-brackets.plan.md](before-angle-brackets.plan.md)
(GATE 1 одобрен). Запрос: «Форматирование пробелов. Добавление возможности
форматирования пробела между ключевым словом и списком параметров темплейта
(как пример std::vector <blabla> -> std::vector<blabla> и
std::vector<blabla> -> std::vector <blabla>, std::vector тут для примера,
нужно для всех темплейтов)».

Имя настройки: `BeforeAngleBrackets` (`Settings::before_angle_brackets()`) —
по аналогии с `InsideAngleBrackets`. Tri-state: `true` | `false` | отсутствует
(keep).

## Пользовательские сценарии

- Как разработчик, я хочу включать пробел перед `<` в списках шаблонов
  (`vector <int>`, `template <typename T>`), чтобы соблюдать стиль с пробелом.
- Как разработчик, я хочу выключать его (`vector<int>`, `template<typename T>`),
  чтобы соблюдать стиль без пробела.
- Как разработчик, я хочу, чтобы сравнения (`a < b`), `operator<`,
  `#include <...>`, комментарии и многострочные списки не менялись.
- Как разработчик, я хочу, чтобы результат был идемпотентным.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `cmake --build out/build/Debug --clean-first`, оба exe | PASS: 528 unit, 18 integration |
| 1 | Тесты настроек: поле `TestSettings::Options`, `expect_eq`, кейсы `BeforeAngleBracketsTrue/False` и `AllOptionsTogether` в `SettingsTestCases.h`, дефолты и разбор в `SettingsAccessorTests.cpp`, ожидания примера конфига в `SettingsFileTests.cpp` | `cmake --build out/build/Debug` | RED (compile-time): `C2039: "before_angle_brackets" не является членом "Settings"` |
| 2 | Settings: поле `std::optional<bool>`, аксессор, ключ YAML `BeforeAngleBrackets`; `with_indent` переносит его; ключ в `has_spacing_passes` | сборка, полный `RootFormatterTests.exe` | GREEN: 532/532 |
| 3 | Новые кейсы `before_angle_brackets` в `SpacingAngleBracketsTests.cpp` (+ идемпотентность в `FormatterIdempotencyTests.cpp`) | сборка, `--gtest_filter=*BeforeAngles*` | RED: 20 тестов, 9 PASS, 11 FAILED |
| 4 | `Spacing.cpp`: `collect_template_prefix_edits` (зазор перед `<` у `template_argument_list` / `template_parameter_list`) | `--gtest_filter=*BeforeAngles*` | 19/20: `BeforeAnglesKeepsComment` падал — зазор после комментария сжимался |
| 5 | Правило как у `BeforeKeywordParens`: менять зазор, только если слева имя (identifier char), комментарий не перепрыгивать | `--gtest_filter=*BeforeAngles*`, полный прогон | GREEN: 552/552 unit |
| 6 | Пример конфига, README (EN/RU), CLI smoke | `SettingsExampleConfigTest.ShippedExampleConfigParses`; `RootFormatter.exe` на примере с обоими значениями | PASS |
| 7 | Интеграционные тесты | `RootFormatterIntegrationTests.exe` | PASS: 18/18 |
| 8 | Ревью `cpp-reviewer` и `code-reviewer` | оба агента на diff; ручной `clang-tidy` по `Spacing.cpp`; 32 комбинации соседних ключей на идемпотентность | APPROVE: CRITICAL/HIGH нет. MEDIUM: robustness-тесты без нового ключа. LOW: дублирование блока «зазор-префикс» с `BeforeKeywordParens`, вложенность 30 > 25, нет кейсов `#define`, `false + InsideAngleBrackets`, сжатия при `false`, границы lambda-шаблона |
| 9 | Правки по ревью: общий helper `add_prefix_gap_edit` (оба прохода), вынос обработки списка в `collect_template_list_prefix_edit` (вложенность), новые кейсы `BeforeAnglesCollapsedToNoSpace`, `BeforeAnglesRemovedWithInsideAngles`, `BeforeAnglesDoesNotTouchDefine`, `BeforeAnglesFormatsIfBody`, `BeforeAnglesDoesNotTouchLambdaParameterList`, ключ и malformed-входы в `SpacingRobustnessTests.cpp`, ограничения в план | сборка, полный прогон | GREEN: 559/559 unit |
| 10 | Чистая сборка + полный прогон | `cmake --build out/build/Debug --clean-first`, оба exe | PASS: 559 unit + 18 integration |

CLI smoke (файл с `template <typename T>`, `std::vector <T>`, `Box <int>`,
`std::map <std::vector <int>, int>`, `#include <vector>`, `a < b`):

- `BeforeAngleBrackets: false` -> `template<typename T>`,
  `std::vector<T>`, `Box<int>`, `std::map<std::vector<int>, int>`;
  `#include <vector>` и `a < b` не изменились.
- `BeforeAngleBrackets: true` -> `template <typename T>`,
  `std::vector <T>`, `Box <int>`, `std::map <std::vector <int>, int>`;
  `#include <vector>` и `a < b` не изменились.

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат | Доказательство |
|---|-------------------|------|-----|-----------|----------------|
| 1 | Дефолт — keep (nullopt) | `SettingsSpacingTest.DefaultsAreKeep` | unit | PASS | `RootFormatterTests.exe` |
| 2 | YAML `BeforeAngleBrackets: true/false` разбирается | `SettingsSpacingTest.ParsesExplicitTrueAndFalse`, `ValidDocuments/SettingsParseTest/BeforeAngleBrackets*` | unit | PASS | там же |
| 3 | Пример конфига из репозитория разбирается | `SettingsExampleConfigTest.ShippedExampleConfigParses` | unit | PASS | там же |
| 4 | Пробел добавляется (`vector<int>` -> `vector <int>`) | `BeforeAnglesAdded`, `BeforeAnglesTemplateParameterListAdded` | unit | PASS | там же |
| 5 | Пробел удаляется (`vector <int>` -> `vector<int>`) | `BeforeAnglesRemoved`, `BeforeAnglesNestedRemoved`, `BeforeAnglesTemplateParameterListRemoved`, `BeforeAnglesEmptyTemplateParameterList`, `BeforeAnglesFunctionTemplate`, `BeforeAnglesCast` | unit | PASS | там же |
| 6 | Несколько пробелов сжимаются до одного | `BeforeAnglesCollapsedToSingleSpace` | unit | PASS | там же |
| 7 | Сравнения не меняются | `BeforeAnglesDoesNotTouchComparison`, `BeforeAnglesDoesNotTouchComparisonChain` | unit | PASS | там же |
| 8 | `#include <...>` не меняется | `BeforeAnglesDoesNotTouchInclude` | unit | PASS | там же |
| 9 | `operator<` не меняется | `BeforeAnglesDoesNotTouchOperatorName` | unit | PASS | там же |
| 10 | Многострочный список не меняется | `BeforeAnglesDoesNotTouchMultiLine` | unit | PASS | там же |
| 11 | Зазор после комментария не меняется | `BeforeAnglesKeepsComment` | unit | PASS | там же |
| 12 | Комбинируется с `InsideAngleBrackets` | `BeforeAnglesWithInsideAngles` | unit | PASS | там же |
| 13 | CRLF сохраняется | `BeforeAnglesCrlfPreserved` | unit | PASS | там же |
| 14 | Без ключа — keep | `BeforeAnglesKeepWhenUnset` | unit | PASS | там же |
| 15 | Второй прогон не меняет результат | `Inputs/FormatterIdempotencyTest.SecondPassIsUnchanged/BeforeAnglesRemoved`, `.../BeforeAnglesAdded` | unit | PASS | там же |
| 16 | Директивы препроцессора не меняются, тело `#if` форматируется | `BeforeAnglesDoesNotTouchDefine`, `BeforeAnglesFormatsIfBody` | unit | PASS | там же |
| 17 | Сочетание `false` + `InsideAngleBrackets: true` не конфликтует | `BeforeAnglesRemovedWithInsideAngles` | unit | PASS | там же |
| 18 | Сжатие нескольких пробелов при `false` | `BeforeAnglesCollapsedToNoSpace` | unit | PASS | там же |
| 19 | Битый вход с незакрытым списком шаблона не падает и стабилен | `MalformedInputs/FormatterSpacingMalformedInputTest.FormattingIsStable/UnclosedTemplateParameterList`, `.../UnclosedTemplateArgumentList` | unit | PASS | там же |

## Покрытие и известные пробелы

- Прогон: 559/559 unit, 18/18 integration.
- Нет отдельного integration-кейса на новый ключ: CLI-путь настроек покрыт
  интеграционными тестами в целом, а новый ключ проверен юнит-тестом примера
  конфига и CLI smoke.
- Зазор после закрывающей `>` не регулируется (вне среза).
- Отдельного ключа для аргументов и параметров шаблона нет: один ключ на оба.

## Merge evidence

По правилам репозитория коммиты делает только человек, поэтому RED/GREEN
checkpoint-коммиты агентом не создавались. Сводка для squash/PR: RED
(compile-time) -> GREEN 532/532 (настройки) -> RED 11 FAILED (поведение) ->
GREEN 552/552 unit -> ревью APPROVE -> правки по ревью -> GREEN 559/559 unit
+ 18/18 integration.
