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
```

Если `--settings` не передан, используются значения по умолчанию: отступ в 4 пробела.

```cmd
RootFormatter --settings config/format.example.yaml input.cpp
```

## Лицензия

MIT
