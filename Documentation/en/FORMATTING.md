# Formatting Capabilities and Settings

Reference for what RootFormatter can do and how to configure it. CLI usage is described in [README.md](../../README.md); a ready-to-use configuration is [config/format.example.yaml](../../config/format.example.yaml).

## Settings

Example configuration: [config/format.example.yaml](../../config/format.example.yaml)

```yaml
Indent:
  Style: Spaces        # Spaces | Tabs | Keep | Normalize
  Size: 4
  NamespaceIndent: Keep    # Keep | Indent | NoIndent - indentation inside namespace blocks
Braces:
  Style: Attach        # Keep | Attach | Allman
  SingleLine: Keep     # Keep | Attach | Allman
LineEndings: Keep      # Lf | Crlf | Keep | Normalize
BlankLines:
  FinalNewline: Keep                          # Keep | Add | Remove - end of file handling
  KeepMaxBlankLinesInDeclarations: 2           # at most N blank lines between declarations
  KeepMaxBlankLinesInCode: 2                   # at most N blank lines inside function bodies
  RemoveBlankLinesAfterOpenBraceInDeclarations: true # remove blank lines after '{' of declaration blocks
  RemoveBlankLinesBeforeCloseBraceInDeclarations: true # remove blank lines before '}' of declaration blocks
  RemoveBlankLinesAfterOpenBraceInCode: true
  RemoveBlankLinesBeforeCloseBraceInCode: true
  CountOfBlankLines:                           # exact number of blank lines around an item
    AroundClassStructEnumDefinition: 1
    AroundFunctionDeclarations: 1
    AroundFunctionDefinitions: 1
    AroundSingleLineFunctionDefinition: 0
    AroundNamespaces: 1
    AroundOtherDefinitionsAndDeclarations: 0
    BeforeAccessSpecifier: 1
    AfterAccessSpecifier: 1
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

`BlankLines` controls empty lines between declarations and inside function
bodies. The pass removes or inserts only whole empty lines; every other
character is kept. Every key is optional: an omitted key leaves its rule off
("unspecified = don't touch"), and with no `BlankLines` key set the whole pass
is skipped.

| Key | `BlankLines` |
|-----|--------------|
| `KeepMaxBlankLinesInDeclarations` | maximum number of consecutive blank lines at file, namespace, class and enum scope (and around preprocessor lines) |
| `KeepMaxBlankLinesInCode` | maximum number of consecutive blank lines inside function bodies and other code blocks |
| `RemoveBlankLinesAfterOpenBraceInDeclarations` | remove blank lines directly after `{` of declaration blocks (class, struct, union, namespace, enum) |
| `RemoveBlankLinesBeforeCloseBraceInDeclarations` | remove blank lines directly before `}` of declaration blocks (class, struct, union, namespace, enum) |
| `RemoveBlankLinesAfterOpenBraceInCode` | remove blank lines directly after `{` of code blocks (function bodies, `if`/`for`/`while`, lambdas) |
| `RemoveBlankLinesBeforeCloseBraceInCode` | remove blank lines directly before `}` of code blocks (function bodies, `if`/`for`/`while`, lambdas) |

`CountOfBlankLines` sets the exact number of blank lines around a declaration
or definition; where two items meet, the larger of the two counts applies. An
unset count means no opinion: the boundary between two items is governed when
either side is set, and an unset side counts as `0`:

| Key | Applies around |
|-----|----------------|
| `AroundClassStructEnumDefinition` | class, struct, union and enum definitions with a body |
| `AroundFunctionDeclarations` | function declarations (`void f();`, pure virtual methods) |
| `AroundFunctionDefinitions` | multi-line function definitions |
| `AroundSingleLineFunctionDefinition` | one-line function definitions and `= default` / `= delete` |
| `AroundNamespaces` | namespace definitions |
| `AroundOtherDefinitionsAndDeclarations` | variables, typedefs, aliases, preprocessor lines and everything else |
| `BeforeAccessSpecifier` | before `public:`, `private:`, `protected:` |
| `AfterAccessSpecifier` | after `public:`, `private:`, `protected:` |

Numeric values (`KeepMax...` and every `CountOfBlankLines` key) must be whole
numbers from `0` to `16`; any other value is a configuration error that names
the key. `KeepMax...` is applied after the exact counts, so it always stays an
upper limit.

Runs at the start and at the end of the file are not touched (the end of file
belongs to `FinalNewline`). Blank lines next to comments keep the author's layout
(only the `KeepMax...` limit applies). Empty-looking lines inside comments, raw
strings and character/string literals are token content and never change. A
blank line directly after a line continuation (`\`) stays: removing it would
splice the next line into the preprocessor directive. `template<...>` is not an
item of its own: the declaration it wraps decides the count. A preprocessor block
(`#if` / `#ifdef` / `#else` ...) or a braced `extern "C" { ... }` block is an
"other" item of the enclosing declaration scope, and the items inside it are
compared with each other; a preprocessor block inside function bodies, enums and
initializer lists is ordinary code and only `KeepMax...` applies. The brace rule
is textual: a line whose last non-space character is `{`
or whose first non-space character is `}` counts as a brace line (including
macro lines). An empty block (`{`, blank lines only, `}`) has a single run next
to both braces: it is removed when either of the two applicable flags is `true`.
The old `RemoveBlankLinesInsideCBInDeclarations` / `RemoveBlankLinesInsideCBInCode`
keys are no longer read; they are reported as unknown keys with a warning.
`FinalNewline` is part of `BlankLines`; a `FinalNewline` key at the
root is ignored with a warning.

`FinalNewline` controls the end of file:

| Value | Behavior |
|-------|----------|
| `Keep` | do not touch the end of file (default) |
| `Add` | end with exactly one line break (trailing blank lines are removed) |
| `Remove` | end without a line break |

With `Keep` a missing final newline is not added: the end of file is
preserved as is. An explicitly set indent style (`Spaces`/`Tabs`/`Normalize`)
still terminates the last line - use `Remove` to strip the final line break.
The final line break is never touched when it belongs to an unterminated
token (a raw string or a comment at the end of the file): the content of the
literal would change otherwise. An empty file stays empty. A whitespace-only
file is preserved byte-for-byte, including the spaces. With `Remove`, a
trailing line-continuation backslash is no longer a splice.

## Spacing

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

If `--settings` is not passed (or the settings file is empty), nothing is
formatted: the output is byte-identical to the input. Every key above is an
explicit opt-in.

```cmd
RootFormatter --settings config/format.example.yaml input.cpp
```
