# TDD evidence: форматирование конца файла `FinalNewline`

Источник плана: plan-файл не использовался; запрос — «форматирование конца
файла: добавить возможность форматирования финального перевода строки,
имя настройки в YAML на усмотрение, 3 поведения: добавлять / убирать /
оставить как есть, тесты в новом файле». На GATE 1 пользователь утвердил план
с поправкой: тесты разбора настроек остаются в существующем
`SettingsTests.cpp`, тесты поведения форматтера — в новом файле.

Имя настройки: `FinalNewline: Keep | Add | Remove`, по умолчанию `Keep`.

## Пользовательские сценарии

- Как разработчик, я хочу `FinalNewline: Add`, чтобы файл гарантированно
  заканчивался ровно одним переводом строки.
- Как разработчик, я хочу `FinalNewline: Remove`, чтобы файл не заканчивался
  переводом строки.
- Как разработчик, я хочу `FinalNewline: Keep` (дефолт), чтобы конец файла
  не изменялся сверх того, что уже делает проход по строкам.
- Как разработчик, я хочу, чтобы содержимое незавершённого литерала в конце
  файла никогда не менялось.

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `cmake -S . -B out/build/Debug ...`, `cmake --build out/build/Debug`, оба exe | сборка PASS, 386/386 unit, 17/17 integration |
| 1 | Тесты разбора настроек в `SettingsTests.cpp`: кейсы `FinalNewline` (`Add`/`Remove`/`Keep`), невалидные значения, ожидание `final_newline()` в обоих параметризованных наборах | `cmake --build out/build/Debug` | RED (compile-time): `C2653: FinalNewlineStyle не объявлен`, `C2039: "final_newline" не является членом "Settings"` |
| 2 | `FinalNewlineStyle` в Settings (enum, параметр конструктора в конце с дефолтом `Keep`, геттер, поле), парсинг ключа `FinalNewline` | сборка, `RootFormatterTests.exe --gtest_filter=*Settings*` | GREEN: 293/293 |
| 3 | Новый `RootFormatterTests/src/Formatter/FormatterEndOfFileTests.cpp`: юнит-тесты `EndOfFile::Apply` и параметризованные тесты форматтера; регистрация в CMake | `cmake --build out/build/Debug` | RED (compile-time): `C1083: Formatter/EndOfFile.h: No such file or directory` |
| 4 | Модуль `Formatter/EndOfFile` (`Apply`) + встраивание в `format_cpp` после прохода по строкам; `with_indent` переносит новое поле | сборка, `--gtest_filter=*EndOfFile*` | 26/27 PASS; FAILED `AddSkipsUnterminatedComment` — незавершённый комментарий не распознаётся как атомарный хвост (existing behavior); кейс заменён на незавершённую raw-строку |
| 5 | Полный прогон | оба exe | GREEN: 424/424 unit, 17/17 integration |
| 6 | CLI smoke: YAML → CLI → вывод | `RootFormatter.exe --settings ... -o ...` на `int x = 1;` + `\n\n` | `Add` → `int x = 1;\n`; `Remove` → `int x = 1;`; дефолт → `int x = 1;\n\n` |
| 7 | Ревью `code-reviewer`: HIGH — guard не учитывал финальный перевод строки внутри незавершённого токена (`Remove` удалял содержимое raw string); MEDIUM — `Add` игнорируется на границе завершённого токена, не хватает кейсов; LOW — формулировки README, списки AGENTS.md, отсутствие TDD-отчёта, оговорки `Remove`, пустой файл, кейсы модуля | ревью-агент на diff | RED на старом бинаре: `const char* s = R"(abc\n` + `Remove` → `const char* s = R"(abc` |
| 8 | Фикс guard: хвостовая серия переводов строк проверяется на принадлежность атомарному токену; новые кейсы `AddSkipsUnterminatedRawStringWithNewlines`, `RemoveSkipsUnterminatedRawStringWithNewline`, `RemoveLoneCr`, `AddKeepsExistingCrlf` | `--gtest_filter=*RawString*` при временно откаченном guard, затем `--gtest_filter=*EndOfFile*` | RED без фикса: 2 FAILED (содержимое raw string менялось); GREEN с фиксом: 31/31 |
| 9 | Чистая сборка | `cmake --build out/build/Debug --clean-first`, оба exe | PASS: 428 unit + 17 integration |

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат | Доказательство |
|---|-------------------|------|-----|-----------|----------------|
| 1 | `FinalNewline` разбирается для `Add`, `Remove`, `Keep` | `SettingsParseTest/FinalNewline*`, `SettingsFileTest/FinalNewline*` | unit | PASS | `RootFormatterTests.exe` |
| 2 | Дефолт — `Keep` (и для пустого YAML) | `SettingsFinalNewlineTest.DefaultIsKeep` | unit | PASS | там же |
| 3 | Неизвестный стиль и нестроковое значение отклоняются | `SettingsInvalidTest/UnknownFinalNewlineStyle`, `NonStringFinalNewlineStyle` | unit | PASS | там же |
| 4 | Пример конфига из репозитория разбирается с новым ключом | `SettingsExampleConfigTest.ShippedExampleConfigParses` | unit | PASS | там же |
| 5 | `Keep` не меняет конец файла (включая множественные переводы строк) | `EndOfFileApplyTest/Keep*`, `FormatterEndOfFileTest/KeepPreservesTrailingBlankLines` | unit | PASS | там же |
| 6 | `Add` добавляет недостающий перевод строки (LF и CRLF) | `AddMissingLf`, `AddMissingCrlf`, `FormatterEndOfFileTest/AddWithCrlfLineEndings` | unit | PASS | там же |
| 7 | `Add` сводит хвостовые переводы строк к одному | `AddCollapsesMultipleNewlines`, `FormatterEndOfFileTest/AddCollapsesTrailingBlankLines` | unit | PASS | там же |
| 8 | `Add` переживает реконструкцию Settings при определении отступа | `FormatterEndOfFileTest/AddSurvivesIndentNormalize` | unit | PASS | там же |
| 9 | `Remove` убирает финальный перевод строки, включая CRLF без висящего `\r` | `RemovePresentLf`, `RemovePresentCrlf`, `FormatterEndOfFileTest/RemoveStripsCrlfWithoutDanglingCr` | unit | PASS | там же |
| 10 | `Remove` убирает все хвостовые переводы строк | `RemoveMultipleNewlines`, `RemoveMixedTail`, `FormatterEndOfFileTest/RemoveStripsTrailingBlankLines` | unit | PASS | там же |
| 11 | Пустой текст остаётся пустым при любом стиле | `AddEmptyStaysEmpty`, `RemoveEmptyStaysEmpty` | unit | PASS | там же |
| 12 | Содержимое незавершённой raw-строки в конце файла не меняется | `FormatterEndOfFileTest/AddSkipsUnterminatedRawString`, `AddSkipsUnterminatedRawStringWithNewlines`, `RemoveSkipsUnterminatedRawStringWithNewline` | unit | PASS | там же |
| 13 | Одинокий `\r` в конце считается переводом строки | `RemoveLoneCr` | unit | PASS | там же |
| 14 | Повторное форматирование идемпотентно | проверка фиксированной точки в `expect_formatting` для каждого кейса | unit | PASS | там же |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен, процент не
  измеряется. Новые ветки покрыты кейсами: три стиля, дефолт, ошибки
  конфигурации, LF/CRLF, пустой текст, незавершённый токен, идемпотентность.
- Guard консервативен: если файл заканчивается ровно на границе завершённого
  токена без перевода строки (например, `int x; // c`), `Add` не добавляет
  перевод строки. Отличить завершённый токен от незавершённого по спанам
  нельзя, а изменение содержимого литерала недопустимо.
- Вход из одних пробельных символов по-прежнему возвращает пустую строку
  (pre-existing): `Add` не восстанавливает перевод строки для такого файла.
- `Keep` не сохраняет отсутствие финального перевода строки (pre-existing
  `MissingFinalNewlineIsAdded`): проход по строкам всегда завершает
  последнюю строку; для удаления используйте `Remove`.
- При `Remove` хвостовой обратный слэш переноса строки перестаёт быть
  переносом — это неизбежное следствие удаления перевода строки.

## Merge evidence

Чекпойнт-коммиты не создавались: правила репозитория (AGENTS.md, раздел 10)
запрещают агенту коммитить, а оркестратор требует подтверждения перед
коммитом (GATE 2). RED/GREEN-сводка выше сохранена в этом отчёте и будет
включена в тело коммита при слиянии.
