# План: нормализация пробелов (spacing)

Размер: **standard**. Три независимых tri-state ключа: отсутствует — keep,
`true` — канонический вид, `false` — обратное действие (сжатие).

```yaml
spacing:
  around_operators: true
  after_comma: true
  before_keyword_parens: true
```

## task_list

| # | Задача | Файлы |
|---|--------|-------|
| T1 | Settings: `std::optional<bool>` поля и YAML-секция `spacing` | `Settings/Settings.h/.cpp`, `SettingsTests.cpp` |
| T2 | Общий модуль текстовых правок | `Formatter/TextEdits.h/.cpp`, `BraceLayout.cpp` |
| T3 | Проход `Spacing` + операторы (бинарные/присваивание/тернарный/`=` в параметрах; унарные и доступ приклеены) | `Formatter/Spacing.h/.cpp`, `Formatter.cpp`, `FormatterSpacingTests.cpp` |
| T4 | Запятые и `;` в заголовке `for` | `Spacing.cpp`, тесты |
| T5 | Скобки ключевых слов (`if|for|while|switch|catch|do`) | `Spacing.cpp`, тесты |
| T6 | Устойчивость: строки, raw string, комментарии, препроцессор, шаблоны, лямбды, CRLF, битый и большой вход | тесты |
| T7 | Документация | `README.md`, `config/format.example.yaml` |

## Поведение

- Меняются только горизонтальные пробелы между токенами на одной строке;
  переводы строк не вставляются и не удаляются.
- Содержимое строковых/символьных литералов (включая raw string),
  комментариев и директив препроцессора не трогается.
- При сжатии не сливаются токены (`a - -b` не станет `a--b`), а рядом с
  `<`/`>` пробел сохраняется (защита от template-неоднозначности).
