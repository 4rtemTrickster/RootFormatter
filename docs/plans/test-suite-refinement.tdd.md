# Test Suite Refinement - TDD Evidence

- **Date:** 2026-12-19
- **Operation:** refactor (behavior-neutral) via `orch-refine-code`
- **Scope:** `RootFormatterTests`, `TestSupport`, `RootFormatterTests/CMakeLists.txt`
- **Production code:** not touched

## Source and goals

The request came from the user (no `*.plan.md` file): improve the test suite
without changing its assertions.

1. Verify the tests cover the maximum possible number of cases, invent nothing,
   and have no duplicates - including **semantic** duplicates under different
   names (gtest already forbids duplicate names inside one suite).
2. Split every test file over 500 lines into a semantic subfolder, like
   `Formatter/Spacing/`.
3. Give `Settings` a common construction function - some call sites are too
   verbose.
4. Unify the helper functions used by tests and keep them in shared files.

## Safety net

| Checkpoint | Unit tests | Integration tests |
|------------|-----------|-------------------|
| Baseline before any change | 463/463 PASS | 18/18 PASS |
| After T1 (shared support) | 463/463 PASS | - |
| After T2 (braces split) | 463/463 PASS | - |
| After T3 (indent split) | 463/463 PASS | - |
| After T4 (core split) | 463/463 PASS | - |
| After T5 (settings split) | 463/463 PASS | - |
| After T6 (duplicate removal) | 457/457 PASS | - |
| After review fixes (T8, one support guard test added) | 458/458 PASS | - |
| Final clean build (`--clean-first`) | 458/458 PASS | 18/18 PASS |

Commands:

```cmd
cmake --build out/build/Debug --clean-first
out\build\Debug\RootFormatterTests\RootFormatterTests.exe --gtest_brief=1
out\build\Debug\RootFormatterIntegrationTests\RootFormatterIntegrationTests.exe --gtest_brief=1
```

The net change 463 -> 458 is the six removed duplicates below plus one
support guard test (`TestSettingsFactoryTest.DefaultsMatchSettingsDefaults`,
which pins the factory defaults to the `Settings` defaults). No case was lost
in a split: each split script verified that every case name was assigned
exactly once, and the per-file name sets were re-checked against `HEAD`.

## Task report

| # | Slice | What was done | Verification |
|---|-------|---------------|--------------|
| T1 | Shared support | Added `TestSupport/TestSettings.h` (`Options` + `make()` + `expect_eq()`); moved `FormatterTestSupport.h` to `TestSupport/`; deleted `Spacing/SpacingTestSupport.h`; removed the local `with_final_newline()` from the end-of-file tests; converted every positional `Settings(...)` call to `make({...})` | build + 463/463 |
| T2 | `Formatter/Braces/` | 729-line file split into 4: Allman (16), Attach (19), SingleLine (12), Interaction (3) | build + 463/463 |
| T3 | `Formatter/Indent/` | 604-line file split into 4: Style (7), Keep (19), Normalize (14), Namespace (11) | build + 463/463 |
| T4 | `Formatter/Core/` | 557-line file split into 6: Basic (13), ControlFlow (5), Continuation (7), Preprocessor (5), CommentAndLiteral (8), WhitespaceAndLineEnding (6) | build + 463/463 |
| T5 | `Settings/` | 669-line file split into `SettingsTestCases.h` (28 valid + 24 invalid cases, expected values now built with `TestSettings::make`) plus Parse, File and Accessor test files | build + 463/463 |
| T6 | Duplicate removal | Six exact duplicates removed (see register); near-duplicates reviewed and kept | 457/457 |
| T7 | This report + `AGENTS.md` structure/count update | - | reviewed |
| T8 | Review | Independent `code-reviewer` pass over the diff. No CRITICAL/HIGH findings; MEDIUM (mixed line endings, missing final newline) and LOW (overlong line, blank-line style, defaults guard, example-config coupling, report counts) items were fixed | 458/458 |

## Test file map after the split

| File | Lines | Cases / content |
|------|-------|-----------------|
| `Formatter/Braces/BraceStyleAllmanTests.cpp` | 271 | 15 brace cases |
| `Formatter/Braces/BraceStyleAttachTests.cpp` | 307 | 18 brace cases |
| `Formatter/Braces/BraceStyleSingleLineTests.cpp` | 153 | 12 single-line cases |
| `Formatter/Braces/BraceStyleInteractionTests.cpp` | 59 | 3 interaction cases |
| `Formatter/Indent/IndentStyleTests.cpp` | 100 | 7 cases |
| `Formatter/Indent/IndentKeepTests.cpp` | 229 | 19 cases |
| `Formatter/Indent/IndentNormalizeTests.cpp` | 176 | 14 cases |
| `Formatter/Indent/IndentNamespaceTests.cpp` | 168 | 11 cases |
| `Formatter/Core/BasicIndentTests.cpp` | 149 | 12 cases |
| `Formatter/Core/ControlFlowIndentTests.cpp` | 115 | 5 cases |
| `Formatter/Core/ContinuationIndentTests.cpp` | 119 | 7 cases |
| `Formatter/Core/PreprocessorIndentTests.cpp` | 102 | 5 cases |
| `Formatter/Core/CommentAndLiteralTests.cpp` | 102 | 8 cases |
| `Formatter/Core/WhitespaceAndLineEndingTests.cpp` | 53 | 4 cases |
| `Settings/SettingsTestCases.h` | 394 | shared case tables |
| `Settings/SettingsParseTests.cpp` | 29 | `FromString` valid/invalid |
| `Settings/SettingsFileTests.cpp` | 59 | `FromFile` valid/invalid/missing/example |
| `Settings/SettingsAccessorTests.cpp` | 88 | defaults, constructor, spacing, factory guard |

All test files are now below 500 lines (previous maximum: 736).

## Duplicate register

### Removed (identical settings, input and expected output)

| Removed case (pre-split name) | Kept equivalent |
|-------------------------------|-----------------|
| `FormatterBraceStyleTests.AllmanCrlfInput` | `FormatterLineEndingTests.KeepWithAllmanKeepsCrlf` |
| `FormatterBraceStyleTests.AttachCrlfInput` | `FormatterLineEndingTests.KeepWithAttachKeepsCrlf` |
| `FormatterTests.MissingFinalNewlineIsAdded` | `FormatterEndOfFileTests.DefaultAddsMissingNewline` |
| `FormatterTests.CrlfLineEndingsAreKeptByDefault` | `FormatterLineEndingTests.DefaultKeepsCrlf` |
| `FormatterTests.NamespaceBody` | `FormatterIndentTests.NamespaceLeavePreservesOriginal` |
| `FormatterLineEndingTests.DefaultKeepsLf` | `FormatterTests.UnderIndentedFunctionBody` |

### Reviewed and kept (same output, different settings - each guards a distinct behavior)

| Cases | Why both stay |
|-------|---------------|
| `SingleLineAttachFunction` / `KeepPlusSingleLineAttachUsesDefaultIndentAfterExpansion` | default spaces vs `Keep` + indent detection |
| `SingleLineAttachDoesNotExpandEmptyBlock` / `SingleLineAllmanDoesNotExpandEmptyBlock` | Attach vs Allman single-line style |
| `NamespaceLeavePreservesOriginal` / `NamespaceNoIndentDoesNotIndentContent` | `Leave` vs `NoIndent` |
| `ForEmptyHeaderKeepsCompact` / `ParensInsideDoesNotPadForSemicolons` | `after_comma` vs `inside_parentheses` under test |
| `KeywordParensDoNotTouchMacroDirectives` / `ParensInsideDoesNotTouchDirectiveParens` | `before_keyword_parens` vs `inside_parentheses` |
| `DefaultAddsMissingNewline` / `AddEnsuresFinalNewline` / `AddSurvivesIndentNormalize` | default vs `Add` vs `Add` + `Normalize` |
| `AddWithCrlfLineEndings` / `CrlfWithMissingFinalNewline` | `Add` + CRLF vs `Keep` + CRLF |

Names that repeat across different suites (`TabsSizeTwo`, `KeepIndent`,
`NormalizeIndent`, `Output`) were checked too: they assert different things
(settings accessor vs idempotency; CLI parse vs help text).

## Coverage register

No case was added - "maximum coverage" is verified as "every documented option
value is exercised at least once". The register below was checked against the
suite.

| Option | Values exercised | Where |
|--------|------------------|-------|
| `Indent.Style` | Spaces, Tabs, Keep, Normalize | `Formatter/Indent/*` |
| `Indent.Size` | 1, 2, 3, 4, 8, 16 (invalid: 0, 17) | `Formatter/Indent/*`, `Settings/*` |
| `Indent.NamespaceIndent` | Leave, Indent, NoIndent | `Formatter/Indent/IndentNamespaceTests.cpp` |
| `Braces.Style` | Leave, Attach, Allman | `Formatter/Braces/*` |
| `Braces.SingleLine` | Leave, Attach, Allman | `Formatter/Braces/BraceStyleSingleLineTests.cpp` |
| `LineEndings` | Lf, Crlf, Keep, Normalize | `Formatter/FormatterLineEndingTests.cpp` |
| `FinalNewline` | Keep, Add, Remove | `Formatter/FormatterEndOfFileTests.cpp` |
| `Spacing` (5 keys) | true, false, unset for every key | `Formatter/Spacing/*` |

## Known gaps

- The project has no coverage-instrumentation target (gcov/lcov); the coverage
  register above is the executable substitute.
- Splitting the parameterized suites changes full gtest test names (suite names
  changed). Any saved `--gtest_filter` strings need updating; case names are
  unchanged.

## Merge evidence

No commits were created: per `AGENTS.md` only the user commits. The final diff
is presented at Gate 2 with the proposed message
`refactor: split and deduplicate the test suite`.
