# Code Deletion Log

## [2026-12-26] No-op defaults: the old Keep trim block

### Removed
- `RootFormatterLib/src/Formatter/Indent/LineIndent.cpp` - the old `IndentStyle::Keep` branch of `format_line` that trimmed trailing whitespace and rewrote whitespace-only lines to `"\n"`. Keep now means byte-preservation: the branch moved to the top of the function and reduces to `preserve_line(line)` (indent prefix, trailing whitespace and whitespace-only lines are kept; `LineEndings::Apply` restores each line's own terminator).

### Impact
- Files deleted: 0 (a code block removed, the mechanism itself stays).
- Behavior: with default settings the output is now byte-identical to the input (the point of the change); `KeepTrimsTrailingWhitespace` became `KeepPreservesTrailingWhitespace`, `KeepBlankLinesStayEmpty` became `KeepBlankLinesKeepLineWhitespace` (expectations inverted), `DefaultAddsMissingNewline` became `DefaultPreservesMissingNewline`.
- Tests: 778 unit / 20 integration at the end of the slice, all pass on a clean build.

### Rollback
- `git revert` of the commit that introduced the change (plan slice 3 of `docs/plans/unspecified-means-noop.plan.md`).

## [2026-12-23] Refine pass: settings copy, shared node types, linear lookups

### Moved / Restructured
- `RootFormatterLib/src/Formatter/Formatter.cpp` - the free `with_indent()` that re-listed every Settings field -> `Settings::with_indent()` member (copy + two fields); a new setting can no longer be dropped silently.
- `RootFormatterLib/src/TS/NodeTypes.h` (new) - the whole tree-sitter C++ vocabulary (node types, tokens, keywords, field names, preprocessor prefixes) and the block-node, atomic-token and identifier-char classification. `IndentSpans`, `SpacingCommon`, `CommaSpacing`, `BracePairs` and the spacing passes use it instead of their local copies; no node name is defined anywhere else.
- `RootFormatterLib/src/TS/TokenText.h` (new) - text of elements tree-sitter does not expose as named nodes: `NEW_LINE`, `CRLF`, `LINE_COMMENT`, `BLOCK_COMMENT_START`, `BLOCK_COMMENT_END`; used by the brace, line-ending and indent passes.
- `TS/SpanSet.h` - `find_covering` keeps a running maximum of span ends, so the backward walk stops at the first span that can still cover.
- `Indent/LineIndent.cpp` - `count_continuation` uses `block_spans.find_covering` instead of scanning every block span.

### Behavior Fixes (each covered by a new regression test)
- `Spacing/SpacingCommon.cpp` - `add_gap_edit` extends the gap over the whole whitespace run: a braced default argument (`S s = {}`) no longer gains one space per run.
- `Braces/OpenBraceEdits.cpp` - `previous_line` skips blank lines, so Attach joins a brace separated from its header by an empty line.
- `Formatter/IndentDetection.*` - lines inside multiline tokens are excluded from the indent vote: embedded code samples in raw strings no longer skew the size.
- `FileWriter/FileWriter.cpp` - writes to `<path>.tmp` and renames it into place; a failed write no longer truncates the target.
- `Formatter/Formatter.cpp` - whitespace-only input goes through the line pass instead of returning an empty string: spaces are trimmed, the line count is kept and `LineEndings`/`FinalNewline` apply.

### Build
- `CMakeLists.txt` - CMake 3.14 minimum (`FetchContent_MakeAvailable`), `include(CTest)`, tests only with `BUILD_TESTING`, GTest lookup next to the tests.
- `vcpkg.json` - the Boost meta-package replaced by `boost-algorithm`, `boost-program-options`, `boost-range`.

### Impact
- Files deleted: 0
- Dependencies removed: 1 meta-package (Boost -> the three Boost libraries actually used)
- Tests: 611 -> 625 unit tests, 18 integration tests; all pass on a clean build

### Rollback
- `git revert` of the commit that introduced the change.

## [2026-12-19] Spacing test suite split

### Moved / Restructured
- `RootFormatterTests/src/Formatter/FormatterSpacingTests.cpp` (one 628-line file) -> `RootFormatterTests/src/Formatter/Spacing/`: `SpacingOperatorTests.cpp`, `SpacingCommaTests.cpp`, `SpacingKeywordParenTests.cpp`, `SpacingParenthesesTests.cpp`, `SpacingPreservationTests.cpp`, `SpacingRobustnessTests.cpp` and the shared `SpacingTestSupport.h`.
- The shared helper now takes a named-field options struct instead of positional `std::optional<bool>` arguments.
- All pre-existing cases moved with identical input/expected text; new cases cover the `InsideParentheses` and `InsideEmptyParentheses` settings.

### Impact
- Files removed: 1 (its content lives on in the new files)
- Tests: none lost (the suite was 428 before the split and grows with the new paren cases)
- Dependencies removed: 0

### Rollback
- `git revert` of the commit that introduced the split.

## [2026-12-11] Refactor cleanup session

### Unused Files Deleted
- `RootFormatterLib/src/TS/Types.cpp` - empty translation unit (only included `Types.h`); the TS types are header-only

### Unused Exports / Declarations Removed
- `RootFormatterLib/src/TS/Types.h` - aliases `ParserRef`, `TreeRef` (exact duplicates of `ParserPtr`/`TreePtr`, zero references anywhere)
- `RootFormatterLib/src/Tools/Tools.h` / `Tools.cpp` - `print_tree()` debug helper (zero callers; restorable from git history)
- `RootFormatterLib/src/Cli/CommandLine.h` - `CommandLine::kProgramName` (zero references; `main.cpp` keeps its own local constant)

### Duplicate Code Consolidated
- `RootFormatterLib/src/Formatter/Formatter.cpp` - two identical "preserve original line" blocks (multiline token, preprocessor arg) -> extracted `preserve_line()` helper

### Redundant Includes / Declarations Removed
- `RootFormatterLib/src/Formatter/Formatter.h` - redundant `#include "tree_sitter/api.h"` (already provided by `TS/Types.h`)
- `RootFormatterLib/src/Logger/Logger.h` - redundant `spdlog::logger` forward declaration (`spdlog/logger.h` already included)
- `RootFormatterLib/src/Tools/Tools.cpp` - `<boost/range/algorithm/replace.hpp>` (only used by the removed `print_tree`)

### Remaining (manual review needed)
- `RootFormatterLib/src/Logger/Logger.h` - `LOG_INFO` and `LOG_CRITICAL` macros have no uses; kept to preserve the complete logging macro family
- `RootFormatterLib/CMakeLists.txt` - `Boost::boost` link target is no longer used by any translation unit; left intact because `Boost::program_options` needs Boost anyway and `vcpkg.json` pulls the full `boost` package

### Impact
- Files deleted: 1
- Lines of code removed: ~60
- Dependencies removed: 0 (`vcpkg.json` unchanged)

### Testing
- Clean build (`--clean-first`, warnings-as-errors): PASS
- Unit tests: 90/90 PASS
- Integration tests: 5/5 PASS
- CLI smoke test: formats input correctly, exit code 0

### Rollback
- Pre-cleanup working tree backup: `git update-ref` ref `refs/backup/pre-cleanup` (created from `git stash create`)
