# TDD evidence: «не указано — не трогать» (no-op по умолчанию)

Источник плана: `docs/plans/unspecified-means-noop.plan.md` (одобрен на GATE 1).
Операция: orch-change-feature — смена поведения работающего функционала,
тесты обновлялись первыми.

Запрос: сдвинуть приоритет всех настроек к «не указано — не трогать» —
отсутствующая в файле настроек настройка не должна влиять на форматирование
отвечающей за неё части текста; пустой файл настроек — никаких изменений
текста (выход байт-в-байт идентичен входу).

## Пользовательские сценарии

- Как разработчик, я хочу, чтобы любая настройка, отсутствующая в YAML-файле
  настроек, оставляла соответствующий механизм форматирования выключенным.
- Как разработчик, я хочу, чтобы пустой файл настроек (или отсутствие
  `--settings`) не менял текст вообще.
- Как разработчик, я хочу, чтобы частично заданная секция `BlankLines`
  применяла только заданные правила.
- Как разработчик, я хочу, чтобы `Style: Keep` сохранял строку целиком:
  префикс отступа, хвостовые пробелы, пробельные строки.
- Как разработчик, я хочу, чтобы последняя строка без перевода строки не
  получала его при `FinalNewline: Keep` (сегодня он добавляется всегда).

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия (до изменений) | `cmake --build out/build/Debug`, оба exe | 766/766 unit, 20/20 integration |
| 1 | Срез 1 — дефолт отступа `Spaces`→`Keep`: тесты первыми (`SettingsIndentTest.DefaultIsKeep`, зеркала спеки в `TestSettings`/`SettingsAccessorTests`/`ValidSettingsTestCases`, пресет `make_active`/`ActiveOptions`, `format_source`→`make_active`, механический перевод ~90 сайтов, пекущих активные дефолты) | сборка + `RootFormatterTests.exe` | RED: 111 упавших (85 спеки-зеркала + 26 spacing-сайтов, пекущих ре-отступ); после production-флипа (2 строки: инициализатор `Settings.h` + локал парсера `SettingsParsing.cpp`) — 766/766; интеграция 17/20 → 3 CLI-кейса обновлены под новую семантику (`StdoutByDefault`, `CrlfLineEndings`, `KeepLineEndings`) → GREEN 766/766 + 20/20 |
| 2 | Срез 2 — `BlankLinesSettings`/`BlankLineCounts` → `std::optional` + `has_value()`; парсинг без дефолтов; пер-полевые гейты в `BlankLines.cpp`; гейт прохода в `Formatter.cpp` | `cmake --build --target RootFormatterTests` | RED (compile-time, ожидаемый сигнал смены типа): `C2228: слева от ".value_or" должен быть класс/структура`; после production (`Settings.h`, `Settings.cpp`, `SettingsValueParsing.*`, `BlankLines.cpp`, `Formatter.cpp`) — 771/775 → 4 кейса TypeModifierSpacing переведены на `make_active` (их входы пекли активные blank-правила) → 775/775; интеграция 19/20 → yaml кейса `BlankLinesCountsAndRemoval` явно закрепляет remove-флаги (поведение подтверждено прогоном CLI), ожидание не изменилось → 20/20 |
| 3 | Срез 3 — `Keep` = байт-сохранение: перенос ветки Keep в начало `format_line` (`preserve_line`), удаление старой ветки с обрезанием; `keep_byte_tail` в `format_cpp` — сырая выдача последней незавершённой строки при `Keep`+`Keep` | сборка + `RootFormatterTests.exe` | RED: ровно 5 намеченных (`KeepPreservesTrailingWhitespace`, `KeepBlankLinesKeepLineWhitespace`, `KeepPreservesWhitespaceOnlyLine`, `KeepPreservesFileWithoutFinalNewline`, `DefaultPreservesMissingNewline`); после production — 778/778 + 20/20 |
| 4 | Срез 4 — гарантия идентичности: `FormatterIdentityTests` (16 «грязных» входов × `Settings{}` и `FromString("")`, прямые `EXPECT_EQ`) + 2 CLI-интеграционных теста (без `-s` и с пустым файлом настроек; вход с «грязным» отступом, хвостовыми пробелами, сериями пустых строк и без финального перевода) | сборка + оба exe | приёмочные, сразу GREEN: 794/794 + 22/22 |
| 5 | Срез 5 — доки и чистая сборка: AGENTS.md §3 (дефолты без `--settings`), `config/format.example.yaml` (ключ = явный opt-in, `Size` без эффекта при `Keep`), `docs/TESTING.md` (счётчики, покрытие) | `cmake --build out/build/Debug --clean-first`, оба exe | PASS: 794/794 + 22/22; единственный warning — преждесуществующий в vendor `tree-sitter-cpp/src/scanner.c` |
| 6 | Ревью `code-reviewer` на весь дифф (запусками CLI-проб и повторным прогоном обоих exe подтверждено: 794/794 + 22/22) | ревью-агент | CRITICAL: 0. HIGH: FORMATTING.md (EN/RU) противоречил новому поведению (дефолты blank-строк, «`Keep` добавляет финальный перевод», «4-space по умолчанию») — исправлено в обоих файлах. MEDIUM: семантика общих границ счётчиков подтверждена как задуманная (незаданная сторона = 0, граница управляется при заданной любой стороне — прежнее правило max), комментарии в `Settings.h` переформулированы. LOW: комментарий `keep_byte_tail` (обход конвертации окончаний — by design), комментарий в `BlankLinesPartialSettingsTests` (неверно описывал механизм), запись в `docs/DELETION_LOG.md` об удалённом блоке Keep — исправлено; два nit-а оставлены (мертвое `!source_code.empty()`, имя флага `unterminated_token_tail`) |

Особенность процесса: промежуточный пакетный PS-скрипт повредил 6 тестовых
файлов (замена каждого `m` на `a` — разворачивание вложенных массивов в
PowerShell); файлы восстановлены `git restore` до любых коммитов (репозиторий
был чист), конвертация повторена корректным скриптом; финальный дифф
содержит только намеренные изменения.

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат | Доказательство |
|---|-------------------|------|-----|-----------|----------------|
| 1 | Дефолт стиля отступа — `Keep`, включая пустой YAML и документ без секции `Indent` | `SettingsIndentTest.DefaultIsKeep` | unit | PASS | `RootFormatterTests.exe` |
| 2 | Все поля `BlankLinesSettings`/`BlankLineCounts` по умолчанию `nullopt`, `has_value()` false (в т.ч. для пустого YAML и неизвестных ключей) | `SettingsBlankLinesTest.DefaultsAreNoop` | unit | PASS | там же |
| 3 | Любое заданное blank-поле будит проход; `FinalNewline` — нет | `SettingsBlankLinesTest.HasValueIsTrueWhenAnyFieldSet` | unit | PASS | там же |
| 4 | Частичная секция применяет только заданное: только keep_max — сжимает серии; только remove-флаг — удаляет только у скобок; только счётчики — вставляет/подрезает только между элементами | `BlankLinesPartial/*` (`OnlyKeepMaxClampsRuns`, `OnlyRemoveFlagRemovesNextToBraces`, `OnlyCountsInsertAndTrim`) | unit | PASS | там же |
| 5 | Нет настроек BlankLines — макет пустых строк нетронут | `BlankLinesPartial/NoBlankLinesSettingsIsNoop` | unit | PASS | там же |
| 6 | `Keep` + активный blank-проход считает пробельные строки частью серии | `BlankLinesPartial/KeepStyleWithBlankLinesActive` | unit | PASS | там же |
| 7 | `Keep` сохраняет хвостовые пробелы, пробельные строки и байты строк | `IndentKeep/KeepPreserves*` | unit | PASS | там же |
| 8 | Последняя строка без перевода не получает его при дефолте; при явном `Spaces` — по-прежнему получает | `FinalNewline/DefaultPreservesMissingNewline`, `FinalNewline/SpacesStillTerminatesLastLine` | unit | PASS | там же |
| 9 | Байт-идентичность дефолта на 16 «грязных» входах (пустой вход, только пробелы, смешанные отступы/окончания, серии пустых строк, одинокий `\r`, незакрытая raw-строка, без финального перевода) — для `Settings{}` и `FromString("")` | `FormatterIdentityTest` (прямые `EXPECT_EQ`, не `expect_formatting`) | unit | PASS | там же |
| 10 | CLI без `-s` и с пустым `-s` выдаёт файл байт-в-байт | `NoSettingsLeaveMessyFileUnchanged`, `EmptySettingsFileLeavesMessyFileUnchanged`, `WritesFormattedSourceToStdoutByDefault` | integration | PASS | `RootFormatterIntegrationTests.exe` |
| 11 | Схема YAML не изменилась; валидация (0..16) — только для заданных значений; пример конфига парсится, blank-значения закреплены явно | `SettingsExampleConfigTest.ShippedExampleConfigParses`, `RejectsCountsOutOfRange`, Invalid-наборы | unit | PASS | `RootFormatterTests.exe` |
| 12 | Активное форматирование не сломано: все прежние активные дефолты доступны тестам через `make_active`/`active_blank_lines` | BlankLines/Braces/Indent/Spacing/LineEndings наборы | unit | PASS | там же |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен, процент не
  измеряется (как и раньше). Новые ветки покрыты: все три «частичные»
  семантики blank-прохода, оба источника дефолта отступа, 16 идентичностных
  входов, CLI-идентичность.
- `Indent.Size` без `Style` (или при `Keep`) молча не действует —
  предупреждение о неэффективном ключе сознательно вне среза (план,
  «Ограничения»).
- `keep_byte_tail` требует и `FinalNewline: Keep`, и `IndentStyle: Keep`:
  при явном `Style: Spaces` + `FinalNewline: Keep` последняя строка всё же
  терминируется — зафиксировано тестом `SpacesStillTerminatesLastLine` как
  неизменное активное поведение.
- `Keep` + вставленные строки (brace-проход): effective-стиль становится
  детектированным, вставленные строки форматируются нормально — прежнее
  поведение, не менялось.

## Merge evidence

Чекпойнт-коммиты не создавались: правила репозитория (AGENTS.md, раздел 7)
запрещают агенту коммитить. GATE 2 пройден: пользователь утвердил дифф и
делает коммит самостоятельно с предложенным сообщением. RED/GREEN-сводка по
срезам сохранена выше и может быть включена в тело коммита при слиянии.
