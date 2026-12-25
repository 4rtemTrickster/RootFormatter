# TDD evidence: разделение настроек пустых строк у `{` и `}`

Источник: запрос `/orch-change-feature` (GATE 1, 2026-12-25). Размер: **standard** —
меняется публичный контракт настроек (2 ключа → 4).

Решения GATE 1 (утверждены пользователем):

- имена ключей: `RemoveBlankLinesAfterOpenBraceInDeclarations`,
  `RemoveBlankLinesBeforeCloseBraceInDeclarations`,
  `RemoveBlankLinesAfterOpenBraceInCode`, `RemoveBlankLinesBeforeCloseBraceInCode`;
- старые ключи `RemoveBlankLinesInsideCBInDeclarations` /
  `RemoveBlankLinesInsideCBInCode` удалены и игнорируются с предупреждением
  как неизвестные (без ошибки миграции);
- значения по умолчанию для всех четырёх новых ключей — `true`, поэтому
  поведение по умолчанию не изменилось;
- пустой блок (`{`, затем только пустые строки, `}`) имеет одну серию у обеих
  скобок и удаляется, если включён хотя бы один из двух применимых флагов.

## Пользовательские сценарии

- Как разработчик, я хочу независимо удалять пустые строки сразу после `{` и
  сразу перед `}` в блоках объявлений (класс, структура, union, namespace, enum).
- Как разработчик, я хочу независимо удалять пустые строки сразу после `{` и
  сразу перед `}` в блоках кода (тела функций, `if`/`for`/`while`, лямбды).
- Как разработчик, я хочу, чтобы старые ключи `RemoveBlankLinesInsideCBIn*`
  не читались и не меняли настройки (неизвестный ключ → warning).

## Отчёт по задачам

| # | Задача | Валидация | Результат |
|---|--------|-----------|-----------|
| 0 | Базовая линия до изменений | `cmake --build out/build/Debug --clean-first`; оба exe | PASS: 752/752 unit, 20/20 integration |
| 1 | Тесты первыми: обновлены `BlankLinesBracesTests` (+10 кейсов: независимые `AfterOpen`/`BeforeClose` для кода и объявлений, пустой блок в трёх комбинациях для кода и для объявлений, переименование флагов в `StructBodyInsideFunctionUsesDeclarationFlag`), `SettingsAccessorTests` (дефолты 4 флагов), `ValidSettingsTestCases` (+2 кейса: независимый разбор и игнорирование старых ключей), `InvalidSettingsTestCases` (не-булево значение нового ключа), `IndentKeepTests`, `WhitespaceAndLineEndingTests` | `cmake --build out/build/Debug --target RootFormatterTests` | RED (compile-time): `C2039`/`C2664` — новых полей `remove_after_open_brace_in_*` / `remove_before_close_brace_in_*` в `BlankLinesSettings` ещё нет |
| 2 | Реализация: `Settings.h` (4 новых поля), `SettingsValueParsing.*` (4 ключа, старые убраны из известных), `BlankLines.cpp` (раздельные флаги после `{` и перед `}`; для пустого блока удаление если включён любой применимый флаг) | `cmake --build out/build/Debug`; оба exe | GREEN: 766/766 unit, 20/20 integration |
| 3 | Документация: `config/format.example.yaml`, `Documentation/en/FORMATTING.md`, `Documentation/ru/FORMATTING.ru.md` (4 ключа, правило пустого блока, старые ключи — warning), `docs/TESTING.md` (766/766), этот отчёт | — | Обновлено; `SettingsExampleConfigTest.ShippedExampleConfigParses` проходит |
| 4 | `code-reviewer` на diff | ревью-агент | 0 CRITICAL/HIGH/MEDIUM; 3 LOW: (1) не было тестов пустого блока объявлений — добавлены 3 симметричных кейса; (2) предупреждение для старых ключей не проверяется перехватом лога — принято, как и для остальных неизвестных ключей; (3) исторические планы в `docs/plans/` упоминают старые ключи — оставлены как замороженная история |
| 5 | `security-reviewer` на diff | ревью-агент | 0 CRITICAL/HIGH/MEDIUM; 2 LOW: (1) старые ключи дают общее предупреждение и сбрасываются на дефолт — намеренное решение GATE 1; (2) запись текста ключа в `RF.log` без экранирования — существующее поведение для любых неизвестных ключей |
| 6 | Финальная чистая сборка и полный прогон | `cmake --build out/build/Debug --clean-first`; оба exe | PASS: 766/766 unit, 20/20 integration |

## Спецификация гарантий

| # | Что гарантируется | Тест | Тип | Результат |
|---|-------------------|------|-----|-----------|
| 1 | Дефолты четырёх новых флагов равны `true` | `SettingsBlankLinesTest.DefaultsMatchSpec` | unit | PASS |
| 2 | Все четыре ключа разбираются независимо; `null` даёт дефолт | `ValidDocuments/SettingsParseTest.ParsesDocument/BlankLinesRemoveInsideBraces`, `.../BlankLinesRemoveInsideBracesIndependent`, `.../BlankLinesExplicitNullKeepsDefault` (и файловые дубли `ReadsAndParsesFile/...`) | unit | PASS |
| 3 | Старые ключи `RemoveBlankLinesInsideCBIn*` игнорируются и оставляют дефолты | `ValidDocuments/SettingsParseTest.ParsesDocument/BlankLinesOldInsideBracesKeysIgnored` (и `ReadsAndParsesFile/...`) | unit | PASS |
| 4 | Не-булево значение нового ключа отклоняется | `InvalidDocuments/SettingsInvalidTest.ThrowsOnInvalidDocument/NonBoolRemoveBlankLines` (и `ThrowsOnInvalidFile/...`) | unit | PASS |
| 5 | В коде после `{` и перед `}` управляются независимо: выключенный `AfterOpenBrace` сохраняет только строку после `{`, выключенный `BeforeCloseBrace` — только строку перед `}` | `FormatterBlankLinesBracesTest`: `CodeAfterOpenBraceOffKeepsOnlyBlankAfterOpenBrace`, `CodeBeforeCloseBraceOffKeepsOnlyBlankBeforeCloseBrace`, `CodeFlagsOffKeepBlankLinesInsideBraces` | unit | PASS |
| 6 | То же независимое управление в блоках объявлений | `FormatterBlankLinesBracesTest`: `DeclarationsAfterOpenBraceOffKeepsOnlyBlankAfterOpenBrace`, `DeclarationsBeforeCloseBraceOffKeepsOnlyBlankBeforeCloseBrace`, `DeclarationsFlagsOffKeepBlankLinesInsideBraces` | unit | PASS |
| 7 | Пустой блок кода удаляется при включённом любом из двух применимых флагов и сохраняется, только когда оба выключены | `CodeEmptyBlockRemovedWhenBeforeCloseBraceOn`, `CodeEmptyBlockRemovedWhenAfterOpenBraceOn`, `CodeEmptyBlockKeptWhenBothBraceFlagsOff` | unit | PASS |
| 8 | То же правило пустого блока для объявлений | `DeclarationsEmptyBlockRemovedWhenBeforeCloseBraceOn`, `DeclarationsEmptyBlockRemovedWhenAfterOpenBraceOn`, `DeclarationsEmptyBlockKeptWhenBothBraceFlagsOff` | unit | PASS |
| 9 | Внутренний блок выбирает область по ближайшим скобкам: тело `struct` внутри функции подчиняется флагам объявлений | `StructBodyInsideFunctionUsesDeclarationFlag` | unit | PASS |
| 10 | Существующие тесты, полагавшиеся на сохранение пустых строк у скобок, переведены на новые флаги без потери смысла | `IndentKeepTests/KeepBlankLinesStayEmpty` (`AfterOpen` code off), `WhitespaceAndLineEndingTests/BlankLinesStayEmpty` (оба code-флага off) | unit | PASS |
| 11 | Пример конфигурации из репозитория с новыми ключами разбирается | `SettingsExampleConfigTest.ShippedExampleConfigParses` | unit | PASS |
| 12 | Idempotency и регрессии форматтера не сломаны | полный прогон `RootFormatterTests` и `RootFormatterIntegrationTests` | unit + integration | PASS: 766/766, 20/20 |

## Покрытие и известные пробелы

- Инструмент покрытия (gcov/llvm-cov) в проекте не настроен; процент не
  измеряется. Новые ветви: четыре флага, выбор области (код/объявления),
  пустой блок с OR-правилом, разбор YAML и ошибка не-булева значения,
  игнорирование старых ключей.
- Предупреждение в лог для старых ключей не проверяется тестом с перехватом
  лога (как и для остальных неизвестных ключей); тест проверяет, что ключи не
  влияют на разбор.
- Исторические документы `docs/plans/blank-lines.plan.md` и
  `docs/plans/blank-lines.tdd.md` не переписывались и упоминают старые ключи в
  контексте прошлого среза.

## Merge evidence

Чекпойнт-коммиты не создавались: правила репозитория (AGENTS.md, раздел 7)
запрещают агенту коммитить, а оркестратор требует подтверждения перед
коммитом (GATE 2). Сводка RED/GREEN сохранена в этом отчёте и будет включена
в тело коммита при слиянии.
