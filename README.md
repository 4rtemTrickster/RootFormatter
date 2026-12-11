# RootFormatter

Форматтер исходного кода C++ на базе [tree-sitter](https://tree-sitter.github.io/tree-sitter/).

## Сборка

Инструкции по сборке и зависимости описаны в [AGENTS.md](AGENTS.md).

## Использование

```text
RootFormatter [options] <input>
```

| Опция | Описание |
|-------|----------|
| `-h, --help` | Показать справку |
| `-v, --version` | Показать версию |
| `-s, --settings <file>` | YAML-файл настроек форматирования |
| `-o, --output <file>` | Выходной файл (по умолчанию stdout) |
| `<input>` | Входной C++ файл |

### Настройки

Пример конфигурации: [config/format.example.yaml](config/format.example.yaml)

```yaml
indent:
  style: spaces   # spaces | tabs
  width: 4
braces:
  style: attach        # leave | attach | allman
  single_line: leave   # leave | attach | allman
```

`braces.style` управляет расположением скобок многострочных конструкций,
`braces.single_line` — однострочных блоков вида `header { ... }`:

| Значение | `braces.style` | `braces.single_line` |
|----------|----------------|----------------------|
| `leave` | не трогать | не трогать |
| `attach` | скобка на строке заголовка (`} else {`) | разбить блок, скобки на строке заголовка |
| `allman` | скобка на отдельной строке (`else` тоже) | разбить блок, скобка с переносом |

Если `--settings` не передан, используются значения по умолчанию: отступ в 4
пробела, расположение скобок не меняется.

```cmd
RootFormatter --settings config/format.example.yaml input.cpp
```

## Лицензия

MIT
