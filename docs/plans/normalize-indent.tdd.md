# TDD evidence: стиль отступа `normalize` и детекция для `keep` + переносы скобок

Источник плана: plan-файл не использовался; запрос — «добавить стиль `normalize`
и применить тот же механизм для `keep` при переносе фигурных скобок».
Сценарии выведены в ходе этого TDD-прогона.

## Пользовательские сценарии

- Как разработчик, я хочу `indent.style: normalize`, чтобы форматтер сам
  определял по файлу, табы там или пробелы и какой размер отступа, не задавая
  это вручную.
- Как разработчик, я хочу, чтобы `keep` сохранял отступы, но при переносе
  фигурной скобки на новую строку новая строка использовала привычный для
  файла символ и размер отступа, а не жёстко пробелы.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `RootFormatterTests.exe`, `RootFormatterIntegrationTests.exe` | 179 unit + 9 integration PASS |
| 1 | Тесты новой семантики (normalize, keep+allman с детекцией) и обновление `KeepPlusAllmanReindentsMixedSourceIndent` | `cmake --build out/build/Debug --target RootFormatterTests` | RED (compile-time): `C2838/C2065: "Normalize" не является членом IndentStyle` в 4 файлах тестов |
| 2 | Добавить `IndentStyle::Normalize` и парсинг `normalize` в Settings | сборка тестов, прогон | RED (runtime): 7 FAILED — normalize вёл себя как spaces с заданным size, keep-fallback оставался жёсткими пробелами |
| 3 | Модуль `IndentDetection` + интеграция в `Formatter::format` | сборка, полный прогон | GREEN: 190/190 unit |
| 4 | Ревью `cpp-reviewer` №1: HIGH — НОД схлопывался к 1 из-за неструктурных отступов (продолжения комментариев, выравненные продолжения); MEDIUM — не покрыты крайние случаи | новые тесты `NormalizeHandlesAlignedContinuation` и др. | RED: `NormalizeHandlesAlignedContinuation` FAILED под голым НОД |
| 5 | Алгоритм размера: наиболее частый шаг роста отступа от монотонного максимума, иначе НОД ширин; ограничение сверху `MAX_INDENT_SIZE` | сборка, оба exe | GREEN: 195/195 unit, 10/10 integration |
| 6 | Ревью `cpp-reviewer` №2: MEDIUM — Doxygen-шапка всё ещё даёт size 1; LOW — зависимость от порядка строк, устаревший комментарий, README, guard, include | новые тесты `NormalizeIgnoresBlockCommentContinuation`, `NormalizeIsOrderIndependent` | RED: оба FAILED |
| 7 | Ширины сортируются; строки-продолжения блочных комментариев (` * ...`) не учитываются; guard на пустой вектор; комментарий и README обновлены | сборка, оба exe | GREEN: 197/197 unit, 10/10 integration |
| 8 | Чистая сборка | `cmake --build out/build/Debug --clean-first`, оба exe | PASS |

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат | Доказательство |
|---|-------------------|------|-----|-----------|----------------|
| 1 | `indent.style: normalize` разбирается из YAML | `SettingsParseTest/NormalizeStyle`, `SettingsFileTest/NormalizeStyle` | unit | PASS | `RootFormatterTests.exe` |
| 2 | `normalize` берёт размер из файла (2), а не из настроек (8) | `NormalizeUsesSpacesAndDetectedSize` | unit | PASS | там же |
| 3 | `normalize` определяет табы, размер 1 | `NormalizeUsesTabs` | unit | PASS | там же |
| 4 | `normalize` для табов берёт размер из шагов вложения (2 из 2 и 4) | `NormalizeUsesDetectedSizeForTabs` | unit | PASS | там же |
| 5 | `normalize`: большинство голосов решает символ при смешанном файле | `NormalizeMajorityWinsOverTabs` | unit | PASS | там же |
| 6 | `normalize` без чистых отступов откатывается к пробелам + заданному size | `NormalizeFallsBackToConfiguredSizeWithoutIndent` | unit | PASS | там же |
| 7 | `normalize` не схлопывается к 1 из-за выравненного продолжения (НОД(4,9)=1, но шаг 4) | `NormalizeHandlesAlignedContinuation` | unit | PASS | RED до правки, GREEN после |
| 8 | `normalize` ограничивает размер сверху `MAX_INDENT_SIZE` (20 → 16) | `NormalizeClampsTooLargeSize` | unit | PASS | там же |
| 9 | `normalize`: ничья голосов → fallback на пробелы + заданный size | `NormalizeTieFallsBackToConfigured` | unit | PASS | там же |
| 10 | `normalize` корректно обрабатывает CRLF | `NormalizeWithCrlf` | unit | PASS | там же |
| 11 | `keep` + allman: новые строки получают детектированные табы | `KeepPlusAllmanUsesDetectedTabs` | unit | PASS | там же |
| 12 | `keep` + allman: новые строки получают детектированный размер пробелов (2) | `KeepPlusAllmanUsesDetectedSpacesSize` | unit | PASS | там же |
| 13 | `keep` + allman: смешанный исходник игнорируется при голосовании, размер — по чистым отступам | `KeepPlusAllmanReindentsMixedSourceIndent` | unit | PASS | там же |
| 14 | Повторный прогон не меняет результат при `normalize` (пробелы и табы) | `FormatterIdempotencyTest/NormalizeIndent`, `NormalizeTabsIndent` | unit | PASS | там же |
| 15 | `normalize` сохраняется в настройках форматтера | `FormatterSettingsAccessorTest/NormalizeIndent` | unit | PASS | там же |
| 16 | CLI применяет `style: normalize` из YAML | `CliIntegrationFormatTest/NormalizeIndent` | integration | PASS | `RootFormatterIntegrationTests.exe` |
| 17 | `normalize` не учитывает продолжения блочных комментариев (` *`, ` */`) | `NormalizeIgnoresBlockCommentContinuation` | unit | PASS | `RootFormatterTests.exe` |
| 18 | Результат детекции не зависит от порядка строк в файле | `NormalizeIsOrderIndependent` | unit | PASS | там же |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен, процент не
  измеряется. Новые ветки покрыты кейсами: пробелы, табы, размер из шагов,
  смешанное голосование, ничья, отсутствие отступов (fallback), выравненное
  продолжение, ограничение размера, CRLF, `keep` + allman с детекцией,
  идемпотентность, CLI.
- Детекция работает по исходному тексту до brace-проходов и не исключает
  содержимое многострочных токенов (raw string, многострочные комментарии) —
  это эвристика, а не парсинг. Строки с чистыми отступами внутри таких токенов
  могут повлиять на голосование символа.
- Строки, первым непробельным символом которых является `*` (продолжения
  блочных комментариев), при определении не учитываются. Это же правило
  пропускает редкую строку-выражение вида `*ptr = x;` с отступом.
- Смешанные ведущие отступы (`"\t  "`) не участвуют ни в голосовании символа,
  ни в расчёте размера.
- Ничья голосов (равное число строк с пробелами и табами) трактуется как
  «не определено»: fallback к пробелам и заданному `indent.size`.
- Размер детекции ограничен сверху `Settings::MAX_INDENT_SIZE` (16).

## Merge evidence

Чекпойнт-коммиты не создавались: оркестратор требует подтверждения перед
коммитом (GATE 2). RED/GREEN-сводка выше сохранена в этом отчёте и будет
включена в тело коммита при слиянии.
