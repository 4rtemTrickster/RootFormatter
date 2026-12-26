#include <gtest/gtest.h>

#include "FormatterTestSupport.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

class FormatterBraceStyleSingleLineTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBraceStyleSingleLineTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected, GetParam().preserves_order);
}

INSTANTIATE_TEST_SUITE_P(BraceStyleSingleLine, FormatterBraceStyleSingleLineTest, ::testing::Values
(
    FormatSettingsCase{
        test_case_name("SingleLineAttachFunction"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(int main() { return 0; }
)",
        R"(int main() {
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAllmanFunction"),
        make_active({.single_line_brace_style = BraceStyle::Allman}),
        R"(int main() { return 0; }
)",
        R"(int main()
{
    return 0;
}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachIfElse"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(void f() { if (a) { x(); } else { y(); } }
)",
        R"(void f() {
    if (a) {
        x();
    } else {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAllmanIfElse"),
        make_active({.single_line_brace_style = BraceStyle::Allman}),
        R"(void f() { if (a) { x(); } else { y(); } }
)",
        R"(void f()
{
    if (a)
    {
        x();
    }
    else
    {
        y();
    }
}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachJoinsElseFromNextLine"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(if (x) { y(); }
else { z(); }
)",
        R"(if (x) {
    y();
} else {
    z();
}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachDoesNotExpandEmptyBlock"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(void f() {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachEnum"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(enum E { A, B };
)",
        R"(enum E {
    A, B
};
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachStruct"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(struct S { int x; };
)",
        R"(struct S {
    int x;
};
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachDoWhile"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(do { x(); } while (y);
)",
        R"(do {
    x();
} while (y);
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAllmanDoWhile"),
        make_active({.single_line_brace_style = BraceStyle::Allman}),
        R"(do { x(); } while (y);
)",
        R"(do
{
    x();
}
while (y);
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAllmanDoesNotExpandEmptyBlock"),
        make_active({.single_line_brace_style = BraceStyle::Allman}),
        R"(void f() {}
)",
        R"(void f() {}
)"
    },
    FormatSettingsCase{
        test_case_name("SingleLineAttachJoinsOpenBraceOnOwnLine"),
        make_active({.single_line_brace_style = BraceStyle::Attach}),
        R"(if (a)
{ x(); }
)",
        R"(if (a) {
    x();
}
)"
    }
),
::testing::PrintToStringParamName());
