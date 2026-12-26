# Testing

Developer reference split out of [AGENTS.md](../AGENTS.md). Read it before writing or changing tests.

## Current State

- **Framework:** Google Test (via vcpkg)
- **Unit tests:** `RootFormatterTests` - 794/794 tests PASS (as of a clean build on 2026-12-26)
- **Integration tests:** `RootFormatterIntegrationTests` - 22/22 tests PASS
- **Coverage:** unit tests cover Formatter (braces, indentation, spacing, blank lines, line endings, settings, idempotency, byte-identity of the no-op default, robustness against large and malformed inputs), IndentDetection, FileReader, FileWriter, Settings, SpanSet, TextEdits, CLI

## How to Run Tests

```cmd
:: From the test exe directory (so the DLLs are nearby)
cd out/build/Debug\RootFormatterTests
RootFormatterTests.exe

cd out/build/Debug\RootFormatterIntegrationTests
RootFormatterIntegrationTests.exe
```

## Gtest Parameterized Test Conventions

All parameterized tests are written with Google Test facilities:

- If a test suite can be parameterized (same logic, different inputs), it must be parameterized via `TEST_P`/`INSTANTIATE_TEST_SUITE_P` - do not duplicate nearly identical `TEST_F`/`TEST`.
- Parameterization is done via `TEST_P` and `INSTANTIATE_TEST_SUITE_P` (not via manual loops or macros outside gtest).
- Shared functionality for a group of tests goes through a Gtest fixture (a base class inheriting from `::testing::Test` or from `FormatterTestSupport<::testing::TestWithParam<Param>>`).
- Parameterized tests print the **test case name**, not its index - via `::testing::PrintToStringParamName()` in `INSTANTIATE_TEST_SUITE_P`.
- The case name is defined via the alias `using test_case_name = std::string;` (declared in `TestSupport/TestPrint.h`), not via `std::string` directly.
- When specifying the test name in a test case description, use the alias `test_case_name("...")`, not a raw string `"..."`.

Example (already used in the repository):

```cpp
class FormatterBraceStyleTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(BraceStyle, FormatterBraceStyleTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("AllmanFunctionBody"),
        ...
    },
    ...
),
::testing::PrintToStringParamName());
```

## Test Data: Raw String Literals

Test data strings containing line breaks are written as raw string literals
`R"()"`, not as regular strings with `\n`:

```cpp
// CORRECT
FormatCase{"NestedBlocks", R"(void f() {
if (x) {
y();
}
}
)", ...};

// WRONG
FormatCase{"NestedBlocks", "void f() {\nif (x) {\ny();\n}\n}\n", ...};
```

Exception: cases where the escape sequence is the point of the test or cannot
be reliably expressed as a raw string (`\r\n` for CRLF, `\t`, `\0`, strings
consisting only of spaces or with trailing spaces). Those keep a regular
literal. If the content includes `)"`, use a custom delimiter, e.g.
`R"CPP(...)CPP"`.
