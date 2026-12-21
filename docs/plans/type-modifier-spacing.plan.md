# План: пробелы вокруг модификаторов типов (`&`, `&&`, `*`)

Размер: **standard**. Утверждено на GATE 1: имена ключей и места применения.

## Настройки

```yaml
Spacing:
  TypeModifiers:
    Variables: Left     # переменные и поля
    Parameters: Left    # параметры функций, лямбд, шаблонов
    ReturnType: Left    # тип возврата (включая trailing return)
```

Значения стиля: `Keep` (по умолчанию, не трогать), `Left` (`int& x`),
`Middle` (`int & x`), `Right` (`int &x`).

```cpp
enum class TypeModifierSpacing { Keep, Left, Middle, Right };
```

## Поведение

- Действует на `&`, `&&`, `*` в `pointer_declarator` / `reference_declarator`.
- В цепочке модификаторов сами модификаторы слитны (`int*& x`), стиль
  применяется к внешним краям: Left `int*& x`, Middle `int *& x`,
  Right `int *&x`.
- Квалификаторы участвуют как обычный следующий токен:
  Left `int* const p`, Middle `int * const p`, Right `int *const p`.
- Пробел перед модификатором не ставится после `(`, `,` и т.п.; после
  модификатора - перед `,`, `)`, `;`, `[`, `=` и т.п.
- Ограничения как у остальных spacing-настроек: только горизонтальные
  пробелы в одной строке, строки/комментарии/препроцессор не трогаются,
  токены не сливаются.
- Не покрыто в этом слайсе: касты `(int&)x`, `sizeof`, `using R = int&;`.

## Семантическая классификация

| Контекст | Правило |
|----------|---------|
| `Parameters` | есть предок `parameter_declaration` / `optional_parameter_declaration` / `variadic_parameter_declaration` |
| `ReturnType` | есть предок `trailing_return_type`, или модификатор обёртывает `function_declarator` (спуск по полю `declarator`) |
| `Variables` | предок `declaration` / `field_declaration` / `for_range_loop` |
| прочее | не трогается |

## task_list

| # | Задача | Файлы |
|---|--------|-------|
| T1 | Settings: enum, `TypeModifierSpacingSettings`, YAML-секция `Spacing.TypeModifiers` | `Settings/Settings.h/.cpp`, `TestSupport/TestSettings.h`, `SettingsTestCases.h`, `SettingsAccessorTests.cpp` |
| T2 | Проход в `Spacing`: gap-правки вокруг модификаторов с классификацией контекста | `Formatter/Spacing.cpp` |
| T3 | Включить проход в `Formatter` (`has_spacing_passes`) | `Formatter/Formatter.cpp` |
| T4 | Тесты форматирования: матрица контекст x стиль, цепочки, квалификаторы, Keep, сохранность строк/комментариев/препроцессора, идемпотентность | новый `SpacingTypeModifiersTests.cpp` |
| T5 | Документация: README (EN + RU), `config/format.example.yaml`, TDD-отчёт | `README.md`, `Documentation/ru/README.ru.md`, `config/format.example.yaml`, `docs/plans/` |
