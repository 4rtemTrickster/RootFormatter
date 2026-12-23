# TDD evidence: настройка окончаний строк `line_endings`

Источник плана: plan-файл не использовался; запрос — «добавить возможность
работы с окончаниями строк (LF, CRLF) аналогично существующим параметрам:
LF→CRLF, CRLF→LF, keep, normalize (наиболее встречающийся)». Сценарии
выведены в ходе этого TDD-прогона. Дефолт по решению пользователя на GATE 1 —
`keep`.

## Пользовательские сценарии

- Как разработчик, я хочу `line_endings.style: crlf`, чтобы привести файл к
  окончаниям строк Windows.
- Как разработчик, я хочу `line_endings.style: lf`, чтобы привести файл к
  окончаниям строк Unix.
- Как разработчик, я хочу `line_endings.style: keep` (дефолт), чтобы
  форматтер не менял окончания строк исходника.
- Как разработчик, я хочу `line_endings.style: normalize`, чтобы смешанный
  файл приводился к наиболее частому окончанию.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `cmake --build out/build/Debug`, `RootFormatterTests.exe` | сборка актуальна, 248/248 unit PASS |
| 1 | Новый `src/Formatter/FormatterLineEndingTests.cpp` (поведение форматтера), кейсы настроек в `SettingsTests.cpp` и `FormatterSettingsTests.cpp`, обновление CRLF-ожиданий существующих тестов под дефолт `keep` | `cmake --build out/build/Debug --target RootFormatterTests` | RED (compile-time): `C2065/C2653: LineEndingStyle не объявлен`, `C2039: "line_ending" не является членом "Settings"` |
| 2 | `LineEndingStyle` в Settings, парсинг секции `line_endings.style` | сборка, `RootFormatterTests.exe --gtest_filter=*LineEnding*` | 8 тестов настроек PASS; 9 тестов форматтера FAILED (runtime RED: окончания не применялись) |
| 3 | Модуль `Formatter/LineEndings` (`Detect`/`Terminator`/`OwnTerminator`/`Apply`) + применение терминатора в `format_cpp`, `Detect` по исходному тексту до brace-проходов | сборка, полный прогон | GREEN: 260/260 unit |
| 4 | CLI-интеграционные кейсы `CrlfLineEndings`, `KeepLineEndings` | `RootFormatterIntegrationTests.exe` | GREEN: 17/17 integration |
| 5 | Ревью `cpp-reviewer`: APPROVE, CRITICAL/HIGH нет. MEDIUM — `lf`/`crlf`/`normalize` переписывали содержимое raw string (менялось значение литерала). LOW — покрытие, стиль тестовых данных, `reserve`, длинная сигнатура, include-гигиена | новые/обновлённые тесты `CrlfConvertsMultilineRawString`, `KeepPreservesRawStringContentInCrlfFile`, `LfConvertsMixedInput`, `NormalizeUsesMostFrequentLf`, `NonScalarStyleThrows` | RED до правки: `CrlfConvertsMultilineRawString` ожидал конвертацию внутри raw string |
| 6 | Перевод строки внутри атомарного токена сохраняет исходное окончание (`OwnTerminator`); `Apply` перенесён в `LineEndings`; includes и оформление | сборка, оба exe | GREEN: 264/264 unit, 17/17 integration |
| 7 | Чистая сборка | `cmake --build out/build/Debug --clean-first`, оба exe | PASS: 264 unit + 17 integration |

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат | Доказательство |
|---|-------------------|------|-----|-----------|----------------|
| 1 | `line_endings.style` разбирается для `lf`, `crlf`, `keep`, `normalize` | `SettingsParseTest/LineEndings*`, `SettingsFileTest/LineEndings*` | unit | PASS | `RootFormatterTests.exe` |
| 2 | Дефолт — `keep` (и для пустого YAML) | `SettingsLineEndingTest.DefaultIsKeep` | unit | PASS | там же |
| 3 | Неизвестный стиль и не-map секция отклоняются | `SettingsInvalidTest/UnknownLineEndingStyle`, `NonMappingLineEndingsSection` | unit | PASS | там же |
| 4 | `style` не-скалярного типа отклоняется | `SettingsInvalidTest/NonScalarLineEndingStyle` | unit | PASS | там же |
| 5 | Неизвестный ключ секции игнорируется | `SettingsLineEndingTest.UnknownKeyIsIgnored` | unit | PASS | там же |
| 6 | Форматтер хранит сконфигурированный стиль | `FormatterSettingsAccessorTest/CrlfLineEndings` | unit | PASS | там же |
| 7 | По умолчанию CRLF-файл остаётся CRLF, LF-файл — LF | `FormatterLineEndingTest/DefaultKeepsCrlf`, `DefaultKeepsLf` | unit | PASS | там же |
| 8 | `lf` конвертирует CRLF-вход в LF | `FormatterLineEndingTest/LfConvertsCrlfInput` | unit | PASS | там же |
| 9 | `crlf` конвертирует LF-вход в CRLF | `FormatterLineEndingTest/CrlfConvertsLfInput` | unit | PASS | там же |
| 10 | `lf` конвертирует смешанный вход в LF | `FormatterLineEndingTest/LfConvertsMixedInput` | unit | PASS | там же |
| 11 | `keep` сохраняет смешанный файл построчно | `FormatterLineEndingTest/KeepPreservesMixedLineEndings` | unit | PASS | там же |
| 12 | `normalize` выбирает CRLF при его большинстве | `FormatterLineEndingTest/NormalizeUsesMostFrequent` | unit | PASS | там же |
| 13 | `normalize` выбирает LF при его большинстве | `FormatterLineEndingTest/NormalizeUsesMostFrequentLf` | unit | PASS | там же |
| 14 | `normalize` при ничьей выбирает LF | `FormatterLineEndingTest/NormalizeTiePrefersLf` | unit | PASS | там же |
| 15 | `keep` + allman: вставленные строки получают CRLF однородного файла | `FormatterLineEndingTest/KeepWithAllmanKeepsCrlf` | unit | PASS | там же |
| 16 | `keep` + attach: склейка сохраняет CRLF | `FormatterLineEndingTest/KeepWithAttachKeepsCrlf` | unit | PASS | там же |
| 17 | Отсутствующий финальный перевод строки добавляется нужным терминатором | `FormatterLineEndingTest/CrlfWithMissingFinalNewline` | unit | PASS | там же |
| 18 | Пустые строки остаются пустыми с CRLF | `FormatterLineEndingTest/CrlfBlankLinesStayEmpty` | unit | PASS | там же |
| 19 | Содержимое raw string не конвертируется, окружающий код конвертируется | `FormatterLineEndingTest/CrlfConvertsMultilineRawString` | unit | PASS | там же |
| 20 | `keep` сохраняет LF внутри raw string CRLF-файла | `FormatterLineEndingTest/KeepPreservesRawStringContentInCrlfFile` | unit | PASS | там же |
| 21 | CLI применяет `line_endings.style` из YAML к выходному файлу | `CliIntegrationFormatTest/CrlfLineEndings`, `KeepLineEndings` | integration | PASS | `RootFormatterIntegrationTests.exe` |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен, процент не
  измеряется. Новые ветки покрыты кейсами: все 4 стиля, дефолт, ошибки
  конфигурации, смешанный вход, ничья, raw string, brace-проходы, CLI.
- `keep` в смешанном файле решает построчно по строкам уже после
  brace-проходов: у строки, разрезанной вставкой переноса, окончание может
  отличаться от исходной (для однородного файла стиль берётся целиком, это не
  затрагивает).
- Вход из одних пробельных символов по-прежнему возвращает пустую строку
  (pre-existing): окончание такой строки настройкой не восстанавливается.
- Отсутствие финального перевода строки в исходнике не сохраняется
  (pre-existing `MissingFinalNewlineIsAdded`).
- В смешанном файле `keep` сохраняет окончания по строкам, а не байт в байт
  при нестандартных окончаниях (одиночный `\r` не является терминатором).

## Merge evidence

Чекпойнт-коммиты не создавались: оркестратор требует подтверждения перед
коммитом (GATE 2). RED/GREEN-сводка выше сохранена в этом отчёте и будет
включена в тело коммита при слиянии.
