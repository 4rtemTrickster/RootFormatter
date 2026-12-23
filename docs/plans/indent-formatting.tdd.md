# TDD evidence: переработка форматирования отступов

Источник плана: plan-файл не использовался; сценарии выведены в ходе этого TDD-прогона
по запросу на переработку механизма отступов.

## Пользовательские сценарии

- Как разработчик, я хочу задавать число символов на один уровень отступа одним
  параметром `indent.size`, чтобы `2` означало ровно два пробела при
  `style: spaces` и ровно две табуляции при `style: tabs`.
- Как разработчик, я хочу `style: keep`, чтобы форматтер не пересчитывал
  отступы, а сохранял их как в исходном файле (включая смешанные табы и
  пробелы).
- Как разработчик, я хочу понятные имена параметров (`indent_size`,
  `DEFAULT_INDENT_SIZE`, YAML `indent.size`), чтобы конфиг и API читались
  без догадок.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `RootFormatterTests.exe`, `RootFormatterIntegrationTests.exe` | 145 unit + 8 integration PASS |
| 1 | Тесты новой семантики ширины для табов и смешанного отступа (старый API) | `cmake --build out/build/Debug --target RootFormatterTests`, `RootFormatterTests.exe --gtest_filter='*FormatterIndent*'` | RED: `TabsWidthTwo`, `TabsWidthFour`, `MixedLeadingWhitespaceIsNormalizedToTabs` FAILED (табы игнорировали ширину: 1 таб вместо N); 3 теста PASS |
| 2 | Тесты нового API: `indent_size`, `DEFAULT_INDENT_SIZE`, `IndentStyle::Keep`, YAML `indent.size`/`style: keep` | сборка `RootFormatterTests` | RED (compile-time): `C2838/C2065: "Keep" не является членом IndentStyle`, `C2039: "DEFAULT_INDENT_SIZE" не является членом Settings` |
| 3 | Реализация: переименование, `Keep`, ширина для табов, явная ошибка на `width`, лимит `indent.size` ≤ 16, единая валидация `size` | `cmake --build out/build/Debug`, оба тестовых exe | GREEN: 179/179 unit, 9/9 integration |
| 4 | Чистая сборка | `cmake --build out/build/Debug --clean-first` | PASS |

## Спецификация гарантий

| # | Гарантия | Тест | Тип | Результат | Доказательство |
|---|----------|------|-----|-----------|----------------|
| 1 | `style: spaces`, size N → N пробелов на уровень (2, 3, 8) | `FormatterIndentSettingsTest/SpacesSizeTwo`, `SpacesSizeThree`, `FormatterSettingsAccessorTest/SpacesSizeEight` | unit | PASS | `RootFormatterTests.exe` |
| 2 | `style: tabs`, size N → N табов на уровень (2 и 4) | `TabsSizeTwo`, `TabsSizeFour`, `CliIntegrationFormatTest/TabsSizeFour` | unit + integration | PASS | RED до реализации: 1 таб на уровень; GREEN после |
| 3 | Смешанный ведущий whitespace (`" \t "`) нормализуется в пробелы | `MixedLeadingWhitespaceIsNormalizedToSpaces` | unit | PASS | `RootFormatterTests.exe` |
| 4 | Смешанный ведущий whitespace нормализуется в табы | `MixedLeadingWhitespaceIsNormalizedToTabs` | unit | PASS | RED до реализации (1 таб), GREEN после |
| 5 | `keep` сохраняет отступ дословно, включая смешанные `"\t  \t"` | `KeepPreservesMixedIndentation` | unit | PASS | `RootFormatterTests.exe` |
| 6 | `keep` не меняет вложенные отступы | `KeepPreservesNestedIndentation` | unit | PASS | там же |
| 7 | `keep` всё равно убирает хвостовые пробелы | `KeepTrimsTrailingWhitespace` | unit | PASS | там же |
| 8 | `keep`: пустые строки остаются пустыми | `KeepBlankLinesStayEmpty` | unit | PASS | там же |
| 9 | `keep` сохраняет исходный отступ `#`-директив | `KeepPreprocessorKeepsOriginalIndent` | unit | PASS | там же |
| 10 | `keep` не разбивает строку из нескольких `}` | `KeepDoesNotSplitClosingBraces` | unit | PASS | там же |
| 11 | YAML `indent.size` разбирается для spaces и tabs, `style: keep` разбирается | `SettingsParseTest`, `SettingsFileTest` (`SpacesStyle`, `TabsStyle`, `KeepStyle`, `AllOptionsTogether`) | unit | PASS | `RootFormatterTests.exe` |
| 12 | `size: 0/-1/abc` и неизвестный стиль — исключение | `SettingsInvalidTest`, `SettingsInvalidFileTest` (`ZeroIndentSize`, `NegativeIndentSize`, `NonNumericIndentSize`, `UnknownIndentStyle`) | unit | PASS | там же |
| 13 | `width` (старое имя) — явная ошибка с указанием переименования в `size` | `SettingsInvalidTest` (`RenamedIndentWidthKey`) | unit | PASS | там же |
| 14 | `size` больше максимума (16) — исключение | `SettingsInvalidTest` (`IndentSizeTooLarge`) | unit | PASS | там же |
| 15 | Повторный прогон не меняет результат для tabs и keep | `FormatterIdempotencyTest/TabsIndent`, `KeepIndent` | unit | PASS | там же |
| 16 | `keep` не выключает переносы скобок: при вставке строк отступ считается пробелами с заданным `size`, без переноса (в т.ч. attach-склейка) — сохраняется | `KeepPlusAllmanUsesDefaultIndentAfterBraceMove`, `KeepPlusSingleLineAttachUsesDefaultIndentAfterExpansion`, `KeepPlusAllmanKeepsIndentWhenNoBraceMove`, `KeepPlusAllmanUsesUserIndentSize`, `KeepPlusAttachJoinKeepsIndentation`, `KeepPlusAllmanReindentsMixedSourceIndent` | unit | PASS | `RootFormatterTests.exe` |
| 17 | CLI применяет `indent.size` и `style: keep` из YAML | `CliIntegrationFormatTest/SpacesSizeTwo`, `TabsSizeFour`, `KeepIndent` | integration | PASS | `RootFormatterIntegrationTests.exe` |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен, процент не
  измеряется. Новые ветки покрыты кейсами: оба стиля, `keep`, смешанный
  whitespace, обе ширины, табы с `size: 1`, ошибки парсинга (`size: 0/-1/abc/100`,
  `width`, неизвестный стиль), идемпотентность, `keep` + brace-стили,
  `keep` + CRLF, `keep` + мульtiline-комментарий.
- Старый YAML-ключ `width` больше не читается: выбрасывается явная ошибка
  с указанием переименования в `size`. Обратная совместимость не добавлялась,
  т.к. проект на ранней стадии; пример конфига и README обновлены на `size`.
- При `style: keep` строка из нескольких `}` сохраняется как есть (не
  разбивается по уровням) — это осознанная семантика «не трогать отступы».
- Отступ для `#`-директив при `keep` сохраняется как в файле; при
  `spaces`/`tabs` директива по-прежнему ставится в колонку 0.
- `keep` нормализует концовки строк в `\n` (как и остальные стили): `keep`
  касается ведущего whitespace (отступа), а не конца строки.
- Дефолт для табов изменился: раньше всегда один таб на уровень, теперь
  `size` табов на уровень (дефолт `size: 4` → четыре таба). Это задано
  требованием «size работает одинаково для пробелов и табов».
- `size` валидируется одинаково для всех стилей, включая `keep`: 1..16.

## Дополнение: `keep` не выключает brace-проходы

Изменение поведения: ранее `keep` полностью пропускал `braces.style` и
`braces.single_line`. Теперь проходы выполняются; если проход вставил новые
строки (перенос скобки, разбиение однострочного блока), весь файл
переиндентируется «видом по умолчанию» (пробелы) с пользовательским
`indent.size` (временная реализация); если новые строки не появились
(например, `attach` только склеивает), `keep` сохраняет отступы.

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 1 | Обновить/добавить unit-тесты: keep+allman, keep+single_line attach, keep+allman без переноса, keep+allman с size 2, идемпотентность | `RootFormatterTests.exe --gtest_filter='*FormatterIndent*'` | RED: `KeepPlusAllmanUsesDefaultIndentAfterBraceMove`, `KeepPlusSingleLineAttachUsesDefaultIndentAfterExpansion`, `KeepPlusAllmanUsesUserIndentSize` FAILED; 16 PASS |
| 2 | Убрать пропуск brace-проходов при `keep`, добавить fallback-настройки при вставке строк | `cmake --build out/build/Debug`, оба exe | GREEN: 173/173 unit, 9/9 integration |
| 3 | Ревью: сузить триггер fallback до вставки строк, единая валидация `size`, сохранить brace-настройки в fallback, убрать лишнюю копию, тесты keep+attach-склейки, смешанных табов, макроса и raw string | оба exe | GREEN: 179/179 unit, 9/9 integration |
| 4 | Чистая сборка | `cmake --build out/build/Debug --clean-first` | PASS |

## Merge evidence

Чекпойнт-коммиты не создавались: оркестратор требует подтверждения перед
коммитом (GATE 2). RED/GREEN-сводка выше сохранена в этом отчёте и будет
включена в тело коммита при слиянии.
