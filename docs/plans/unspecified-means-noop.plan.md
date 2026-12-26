# План: «не указано — не трогать» (no-op по умолчанию)

Статус: одобрен (GATE 1).

Операция: orch-change-feature (смена поведения работающего функционала,
тесты обновляются первыми).

## Цель

Сдвинуть приоритет всех настроек форматирования к «не указано — не трогать»:
любая настройка, отсутствующая в YAML-файле настроек, отключает соответствующий
механизм форматирования. Следствие: пустой файл настроек (или отсутствие
`--settings`) — выход байт-в-байт идентичен входу.

## Семантика

- Дефолт `IndentStyle`: `Spaces` → `Keep` (Settings.h + локал парсера —
  оба места дублируют дефолт, меняются согласованно; путь «секции Indent нет
  вообще» покрыт тестом).
- `Indent.Size` действует только при `Style: Spaces`/`Tabs`; при `Keep`
  игнорируется. `Style: Spaces` без `Size` — ширина 4 (DEFAULT_INDENT_SIZE).
- Все поля `BlankLinesSettings` / `BlankLineCounts` → `std::optional`,
  `nullopt` = не трогать. Агрегатный `has_value()` по образцу
  `TypeModifierSpacingSettings`. Частично заданная секция применяет только
  заданное — та же семантика, что у spacing-булов.
- Проход `BlankLines` гейтится в `Formatter::format` по
  `blank_lines().has_value()`; внутри `BlankLines.cpp` каждый подмеханизм
  (сжатие серий по keep_max, удаление рядом со скобками, вставка по счётчикам)
  применяется только если задано его поле.
- `FinalNewline` (живёт в YAML-секции `BlankLines`) не будит blank-проход.
- `IndentStyle::Keep` = истинное байт-сохранение строки: префикс отступа,
  хвостовые пробелы и пробельные строки сохраняются как есть (обрезание
  хвостовых пробелов и перезапись пробельных строк в `"\n"` остаются только
  для `Spaces`/`Tabs`/`Normalize`).
- Последняя строка без завершающего перевода строки не получает его при
  `FinalNewline: Keep` (сегодня перевод добавляется всегда —
  `DefaultAddsMissingNewline`). `Add`/`Remove` не меняются.
- Схема YAML не меняется (те же ключи, меняются только дефолты). Валидация
  (отступ 1..16, счётчики ≤16) — только для явно заданных значений.

## Архитектура

- `Settings.h` / `Settings.cpp`: дефолт `Keep` для `m_indent_style`;
  `BlankLineCounts` — 8 полей `std::optional<std::size_t>` + `has_value()`;
  `BlankLinesSettings` — 2 × `optional<size_t>` (keep_max), 4 × `optional<bool>`
  (remove-флаги) + агрегатный `has_value()`; `validate_blank_lines` —
  проверка только заданных значений.
- `SettingsParsing.cpp` / `SettingsValueParsing.*`: локал `style = Keep`;
  `parse_count` / `parse_bool` теряют параметр `default_value` и возвращают
  `optional` (отсутствует/null → `nullopt`).
- `BlankLines.cpp`: `count_for`, `wanted_between_items` → `optional`;
  гейты в `adjust_run` и `collect_item_edits` по факту заданности полей.
- `Formatter.cpp`: гейт blank-прохода; в `format_cpp` — сохранение хвостового
  сегмента без перевода строки при `Keep`+`Keep` (сырая выдача вместо
  терминатора).
- `LineIndent.cpp`: ветка `Keep` в `format_line` сводится к `preserve_line`
  сразу после проверки атомарных токенов.
- `TestSupport`: `Options::indent_style = Keep`; пресет `make_active()` /
  `active_blank_lines()` со старыми активными дефолтами (Spaces/4, keep_max 2,
  remove-флаги true, счётчики 1/1/1/0/1/0/1/1); `format_source` переводится
  на `make_active()` — ожидания существующих тестов активного форматирования
  не меняются.

## Task list (TDD)

| # | Задача | RED-тест |
|---|--------|----------|
| 1 | Settings: дефолт `Keep`; зеркала спеки (`TestSettings`, `SettingsAccessorTests`, `ValidSettingsTestCases`); пресет `make_active()`; `format_source` → `make_active()`; механический перевод тестов, пекущих активные дефолты (BlankLines\*, WhitespaceAndLineEnding, Idempotency и др.) | `SettingsIndentTest.DefaultIsKeep` (в т.ч. «нет секции Indent») |
| 2 | BlankLines → optional: типы, парсинг без дефолтов, валидация, гейт прохода + пер-полевые гейты | `DefaultsAreNoop`, `HasValueIsTrueWhenAnyFieldSet`, `FinalNewline` не будит проход, `BlankLinesPartialSettingsTests` (частичные секции), `NoBlankLinesSettingsIsNoop`, `KeepStyleWithBlankLinesActive` |
| 3 | `Keep` = байт-сохранение: `format_line` → `preserve_line`; хвост без перевода строки при `Keep`+`Keep`; `DefaultPreservesMissingNewline`, `SpacesStillTerminatesLastLine` | `KeepPreservesTrailingWhitespace`, `KeepBlankLinesKeepLineWhitespace`, `KeepPreservesWhitespaceOnlyLine`, `KeepPreservesFileWithoutFinalNewline` |
| 4 | Гарантия идентичности: `FormatterIdentityTests` (параметризованные «грязные» входы; прямые `EXPECT_EQ`, не `expect_formatting` — его `strip_whitespace`-инвариант не ловит байтовые регрессии; оба случая: `Settings{}` и `FromString("")`); CLI-интеграция: без `-s` и с пустым файлом настроек → выход байт-в-байт | новые файлы + `CliIntegrationTests` (+2) |
| 5 | Доки: AGENTS.md §3 (дефолты без `--settings`), `config/format.example.yaml` (ключ = явный opt-in), `docs/TESTING.md` (счётчики), README — только если упоминает дефолты; чистая сборка, оба exe, `code-reviewer`, дифф на GATE 2 | — |

## Риски и меры

- Два места дефолта отступа (инициализатор поля + локал парсера) — меняются
  в одном срезе, путь «нет секции» покрыт тестом.
- Точки чтения blank-полей перечислены греп-поиском полностью
  (`BlankLines.cpp` ×6 участков + вызов в `Formatter.cpp`), вне их поле
  никто не читает.
- Взаимодействие `Keep` + активный blank-проход: пробельные строки уже
  классифицируются как пустые (`find_first_not_of(" \t\r")`) — покрыто
  тестом в срезах 2–3.
- Остаточный риск: непрочитанные индивидуально ~3 call-site'а тестов
  (`FormatterLineEndingTests` L21, `BraceStyleInteractionTests` L19,
  `BlankLinesRobustnessTests` L63) — проверяются по месту при проходе
  среза 1 по правилу «ожидание печёт активное поведение → `make_active()`».

## Ограничения среза

- Не делаем: предупреждения о неэффективных ключах (например, `Size` при
  `Keep`), изменение схемы YAML, новые настройки, переработка README сверх
  упоминаний дефолтов.
- `expect_formatting` не ловит байтовые регрессии — идентичность
  проверяется только прямыми `EXPECT_EQ`.
- Коммиты делает только пользователь (правила репозитория); GATE 2 =
  дифф + предлагаемое сообщение коммита.
