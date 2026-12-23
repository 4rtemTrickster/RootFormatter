# RootFormatter

A C++ source code formatter built on [tree-sitter](https://tree-sitter.github.io/tree-sitter/).

Russian version: [Documentation/ru/README.ru.md](Documentation/ru/README.ru.md).

## Building

Build instructions and dependencies are described in [AGENTS.md](AGENTS.md).

## Usage

```text
RootFormatter [options] <input>
```

| Option | Description |
|--------|-------------|
| `-h, --help` | Show help |
| `-v, --version` | Show version |
| `-s, --settings <file>` | YAML formatting settings file |
| `-o, --output <file>` | Output file (stdout by default) |
| `<input>` | Input C++ file |

### Settings

Example configuration: [config/format.example.yaml](config/format.example.yaml)

```yaml
Indent:
  Style: Spaces        # Spaces | Tabs | Keep | Normalize
  Size: 4
  NamespaceIndent: Keep    # Keep | Indent | NoIndent - indentation inside namespace blocks
Braces:
  Style: Attach        # Keep | Attach | Allman
  SingleLine: Keep     # Keep | Attach | Allman
LineEndings: Keep      # Lf | Crlf | Keep | Normalize
FinalNewline: Keep     # Keep | Add | Remove
Spacing:
  AroundOperators: true      # true | false | omitted (keep)
  AfterComma: true           # true | false | omitted (keep)
  BeforeKeywordParens: true  # true | false | omitted (keep)
  InsideParentheses: true    # true | false | omitted (keep)
  InsideEmptyParentheses: false  # true | false | omitted (keep)
  InsideBraces: true         # true | false | omitted (keep)
  InsideEmptyBraces: false   # true | false | omitted (keep)
  InsideAngleBrackets: true  # true | false | omitted (keep)
  InsideEmptyAngleBrackets: false  # true | false | omitted (keep)
  BeforeAngleBrackets: true  # true | false | omitted (keep)
  TypeModifiers:             # Keep | Left | Middle | Right - per location
    Variables: Keep          #   int& x | int & x | int &x
    Parameters: Keep
    ReturnType: Keep
```

`Indent.Size` sets the number of characters per indentation level: `2` means
two spaces with `Style: Spaces` or two tabs with `Style: Tabs`.
`style: keep` preserves leading indentation from the source file (including
mixed tabs and spaces). With `keep`, trailing whitespace is trimmed and empty
lines stay empty.

`style: normalize` derives indentation from the file itself: the character
(spaces or tabs) is chosen from the most frequent leading whitespace of
non-empty lines, and the size from the most frequent indentation step (if
there are no steps, as the GCD of widths), but no more than a technical limit
(16 characters). Mixed indentation such as `"\t  "` is ignored during
detection. If the file has no clean indentation, spaces with the configured
`indent.size` are used.

`Keep` does not disable brace line breaks: if `Braces.Style` or
`Braces.SingleLine` insert new lines (moving a brace, splitting a single-line
block), the indentation style is derived from the text the same way as with
`Normalize` (falling back to spaces with the configured `Indent.Size`), and
the file is re-indented with it. If no new lines appear (for example,
`Attach` only joins lines), indentation is left as is.

Note: with `style: tabs` the indentation size is now applied as well - there
used to be always one tab per level, now it is `size` tabs per level (default
`size: 4` means four tabs per level).

`Braces.Style` controls brace placement for multi-line constructs,
`Braces.SingleLine` for single-line blocks of the form `header { ... }`:

| Value | `Braces.Style` | `Braces.SingleLine` |
|-------|----------------|---------------------|
| `Keep` | keep as is | keep as is |
| `Attach` | brace on the header line (`} else {`) | split the block, braces on the header line |
| `Allman` | brace on its own line (`else` too) | split the block, brace moved to a new line |

`LineEndings` controls line endings:

| Value | Behavior |
|-------|----------|
| `Lf` | every line ends with `\n` |
| `Crlf` | every line ends with `\r\n` |
| `Keep` | preserve the source endings; a uniform file keeps its style entirely, a mixed one is preserved line by line |
| `Normalize` | convert to the most frequent ending in the source (`\n` on a tie) |

`FinalNewline` controls the end of file:

| Value | Behavior |
|-------|----------|
| `Keep` | do not touch the end of file (default) |
| `Add` | end with exactly one line break (trailing blank lines are removed) |
| `Remove` | end without a line break |

The line pass always terminates the last line, so with `Keep` a missing final
newline is still added - use `Remove` to strip it. The final line break is
never touched when it belongs to an unterminated token (a raw string or a
comment at the end of the file): the content of the literal would change
otherwise. An empty file stays empty. With `Remove`, a trailing
line-continuation backslash is no longer a splice.

### Spacing

Every key is optional and has three states: **omitted** - change nothing
(keep), **`true`** - normalize to the canonical form, **`false`** - the reverse
action (collapse spaces).

| Key | `true` | `false` | Omitted |
|-----|--------|---------|---------|
| `AroundOperators` | `a + b`, `x = 1`, `x ? 1 : 2`; unary operators and member access stay attached (`-x`, `*p`, `++i`, `p->x`, `A::b`) | `a+b`, `x=1`, `x?1:2`; unary operators and member access stay attached | leave as is |
| `AfterComma` | `f(a, b)`, `std::map<int, int>`; no space before the comma; a space after `;` in a `for` header | `f(a,b)`; `for(int i=0;i<n;++i)` | leave as is |
| `BeforeKeywordParens` | `if (x)`, `for (...)`, `while (x)`, `switch (x)`, `catch (...)` | `if(x)`, `for(...)` | leave as is |
| `InsideParentheses` | `f( a )`, `if( x )`; not forced next to `,` and `;` | `f(a)`, `if(x)` | leave as is |
| `InsideEmptyParentheses` | `f( )` | `f()` | leave as is |
| `InsideBraces` | `{ a }`; not forced next to `,` | `{a}` | leave as is |
| `InsideEmptyBraces` | `{ }` | `{}` | leave as is |
| `InsideAngleBrackets` | `< a >` in template lists (`vector< int >`, `template< typename T >`); not forced next to `,` | `<a>` | leave as is |
| `InsideEmptyAngleBrackets` | `template< >` | `template<>` | leave as is |
| `BeforeAngleBrackets` | `vector <int>`, `template <typename T>` (one space before `<` of a template list) | `vector<int>`, `template<typename T>` | leave as is |

`TypeModifiers` formats the space around pointer/reference modifiers (`*`,
`&`, `&&`) in declarators. Each location is configured separately and takes
one of four values: `Keep` (default), `Left` (`int& x`), `Middle`
(`int & x`) or `Right` (`int &x`):

| Location | What it covers |
|----------|----------------|
| `Variables` | variable and field declarations (`int& r = x;`, `struct S { int* p; };`), range-for bindings, function pointer variables |
| `Parameters` | function, lambda and template parameters (`void f(int& x)`) |
| `ReturnType` | function and method return types, including trailing return types (`int& f();`, `auto g() -> int&;`) |

In a chain of modifiers the modifiers stay together (`int*& p`): the style
applies to the outer edges - `Left` gives `int*& p`, `Middle` `int *& p`,
`Right` `int *&p`. A qualifier is treated as a regular neighbour:
`int* const p` (`Left`), `int * const p` (`Middle`), `int *const p` (`Right`).
Casts (`(int&)x`), `sizeof`, type aliases (`using R = int&;`,
`typedef int* ip;`) and pointer-to-member declarators (`int A::* p`) are left
as is.

Only horizontal whitespace between tokens on the same line is changed: line
breaks are neither inserted nor removed. The contents of string literals
(including raw strings), character literals, comments, and preprocessor
directives are left untouched. When collapsing spaces, adjacent tokens do not
merge into a different token (`a - -b` does not become `a--b`), and a space is
kept around `<`/`>` so that a comparison does not turn into a template-id
(`a < b > c`).

The contents of multi-line tokens (raw string literals, block comments) are
not converted: line breaks inside them are preserved as in the source,
otherwise the value of a string literal would change.

If `--settings` is not passed, defaults are used: 4-space indentation, brace
placement unchanged, and line endings preserved from the source.

```cmd
RootFormatter --settings config/format.example.yaml input.cpp
```

## License

MIT
