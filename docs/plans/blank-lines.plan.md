# План: форматирование пустых строк (blank lines)

Размер: **large**. Новый проход `BlankLines` и секция настроек `BlankLines`
(12 ключей, включая перенесённый `FinalNewline`). Проход меняет вывод по
умолчанию, поэтому часть существующих тестов адаптируется к новым правилам,
сохраняя исходную семантику.

Решения, принятые на GATE 1 (2026-12-24):

- имена ключей пишутся правильно: `...Definition`, а не `...Defenition`;
- `AfterAccessSpecifier` задаёт точное число пустых строк (пример в запросе
  иллюстрирует только удаление пустых строк внутри скобок);
- строки препроцессора (`#include`, `#endif`, `#define`) считаются
  «остальными» объявлениями: пустые строки рядом с ними подчиняются
  `AroundOtherDefinitionsAndDeclarations`;
- корневой ключ `FinalNewline` игнорируется с предупреждением, как любой
  неизвестный ключ; в C++ API `Settings::final_newline()` остаётся на месте.

```yaml
BlankLines:
  FinalNewline: Keep
  KeepMaxBlankLinesInDeclarations: 2
  KeepMaxBlankLinesInCode: 2
  RemoveBlankLinesInsideCBInDeclarations: true
  RemoveBlankLinesInsideCBInCode: true
  CountOfBlankLines:
    AroundClassStructEnumDefinition: 1
    AroundFunctionDeclarations: 1
    AroundFunctionDefinitions: 1
    AroundSingleLineFunctionDefinition: 0
    AroundNamespaces: 1
    AroundOtherDefinitionsAndDeclarations: 0
    BeforeAccessSpecifier: 1
    AfterAccessSpecifier: 1
```

## Правила

Проход выполняется после проходов скобок и интервалов и перед проходом по
строкам. Он только удаляет или вставляет целые пустые строки.

| Серия пустых строк | Результат |
|--------------------|-----------|
| В начале или в конце файла | не трогается (конец файла остаётся за `FinalNewline`) |
| Рядом с комментарием (строка-комментарий или комментарий в конце строки) | сохраняется, ограничивается только `KeepMaxBlankLines…` |
| Внутри комментария, raw-строки или после строки с переносом `\` | не считается пустой строкой |
| Сразу после `{` или сразу перед `}` | удаляется, если включён соответствующий `RemoveBlankLinesInsideCB…` |
| Внутри тела функции (код) | сохраняется, не более `KeepMaxBlankLinesInCode` |
| Между элементами области объявлений | ровно `max(после предыдущего, до следующего)` по виду элементов |

Область объявлений — файл, тело namespace, класса, enum или блок
`#if`/`#else`. Вид элемента определяется по дереву; `template<>` не считается
отдельным элементом.

| Элемент | Настройка | По умолчанию |
|---------|-----------|--------------|
| Определение функции | `AroundFunctionDefinitions` | 1 |
| Однострочное определение функции (тело на одной строке, `= default`, `= delete`) | `AroundSingleLineFunctionDefinition` | 0 |
| Объявление функции | `AroundFunctionDeclarations` | 1 |
| Класс, структура, union или enum с телом | `AroundClassStructEnumDefinition` | 1 |
| Определение namespace | `AroundNamespaces` | 1 |
| Спецификатор доступа | `BeforeAccessSpecifier` / `AfterAccessSpecifier` | 1 / 1 |
| Остальное (переменные, typedef, препроцессор, …) | `AroundOtherDefinitionsAndDeclarations` | 0 |

Защита от неверных значений: каждое числовое значение — целое число от 0 до
`Settings::MAX_BLANK_LINES` (16); иное значение (отрицательное, дробное, не
число, не скаляр) — ошибка с именем ключа. Булевы ключи должны быть булевыми.
`KeepMaxBlankLines…` применяется после точного числа и остаётся верхней
границей.

## task_list

| # | Задача | Файлы |
|---|--------|-------|
| T1 | Settings: `BlankLinesSettings` (с подсекцией `CountOfBlankLines`), разбор YAML, проверка значений, корневой `FinalNewline` | `Settings/Settings.h`, `Settings.cpp`, `SettingsParsing.cpp`, `SettingsValueParsing.*`, `TestSettings.h`, тесты настроек |
| T2 | Каркас прохода и `KeepMaxBlankLinesInDeclarations` / `KeepMaxBlankLinesInCode` | `Formatter/BlankLines/*`, `Formatter.cpp`, `CMakeLists.txt` |
| T3 | Удаление пустых строк после `{` и перед `}` в объявлениях и в коде | `Formatter/BlankLines/*`, тесты |
| T4 | Точное число пустых строк вокруг элементов и спецификаторов доступа | `Formatter/BlankLines/*`, тесты |
| T5 | Устойчивость: комментарии, raw-строки, препроцессор, CRLF, пустой и битый вход, идемпотентность, большой вход, CLI | тесты |
| T6 | Адаптация существующих тестов под новое поведение по умолчанию | тесты |
| T7 | Документация: план и TDD-отчёт, `FORMATTING.md` (en/ru), пример конфигурации, `AGENTS.md`, `ARCHITECTURE.md`, `TESTING.md` | `docs/`, `config/` |
| T8 | Ревью (`code-reviewer`, `security-reviewer` для разбора настроек), чистая сборка, полный прогон тестов | — |

## Изменения вывода по умолчанию

- пустая строка между двумя «остальными» объявлениями удаляется
  (`int a;`, пустая строка, `int b;` становятся вплотную);
- между функциями без пустой строки добавляется одна пустая строка;
- после `public:` / `private:` / `protected:` добавляется одна пустая строка;
- пустые строки сразу внутри скобок удаляются.

Коммиты создаёт только пользователь (AGENTS.md, раздел 7): на GATE 2 агент
показывает сводку изменений и предлагает сообщение коммита.
