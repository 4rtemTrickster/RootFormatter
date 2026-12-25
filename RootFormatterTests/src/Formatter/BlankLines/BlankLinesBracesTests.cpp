#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;

class FormatterBlankLinesBracesTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBlankLinesBracesTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(InsideBraces, FormatterBlankLinesBracesTest, ::testing::Values
(
    FormatSettingsCase{
          test_case_name("CodeDefaultRemovesBlankLinesInsideBraces")
        , Settings{}
        , R"(void f()
{

    int x;
    int y;
    return;

}
)"
        , R"(void f()
{
    int x;
    int y;
    return;
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeFlagsOffKeepBlankLinesInsideBraces")
        , make({.blank_lines = {.remove_after_open_brace_in_code = false, .remove_before_close_brace_in_code = false}})
        , R"(void f()
{

    int x;
    return;

}
)"
        , R"(void f()
{

    int x;
    return;

}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeAfterOpenBraceOffKeepsOnlyBlankAfterOpenBrace")
        , make({.blank_lines = {.remove_after_open_brace_in_code = false}})
        , R"(void f()
{

    a();

}
)"
        , R"(void f()
{

    a();
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeBeforeCloseBraceOffKeepsOnlyBlankBeforeCloseBrace")
        , make({.blank_lines = {.remove_before_close_brace_in_code = false}})
        , R"(void f()
{

    a();

}
)"
        , R"(void f()
{
    a();

}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeEmptyBlockRemovedWhenBeforeCloseBraceOn")
        , make({.blank_lines = {.remove_after_open_brace_in_code = false}})
        , R"(void f()
{

}
)"
        , R"(void f()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeEmptyBlockRemovedWhenAfterOpenBraceOn")
        , make({.blank_lines = {.remove_before_close_brace_in_code = false}})
        , R"(void f()
{

}
)"
        , R"(void f()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeEmptyBlockKeptWhenBothBraceFlagsOff")
        , make({.blank_lines = {.remove_after_open_brace_in_code = false, .remove_before_close_brace_in_code = false}})
        , R"(void f()
{

}
)"
        , R"(void f()
{

}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeRemovesBlankLinesInsideNestedBlocks")
        , Settings{}
        , R"(void f()
{
    if (x) {

        y();

    }
}
)"
        , R"(void f()
{
    if (x) {
        y();
    }
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeRemovesBlankLinesAroundElseBlocks")
        , Settings{}
        , R"(void f()
{
    if (x)
    {

        a();

    }
    else
    {

        b();

    }
}
)"
        , R"(void f()
{
    if (x)
    {
        a();
    }
    else
    {
        b();
    }
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeRemovesBlankLinesInsideInitializerList")
        , Settings{}
        , R"(void f()
{
    int a[] = {

        1,

        2

    };
}
)"
        , R"(void f()
{
    int a[] = {
        1,

        2
    };
}
)"
    },
    FormatSettingsCase{
          test_case_name("CodeKeepsBlankLinesAwayFromBraces")
        , Settings{}
        , R"(void f()
{
    a();

    b();
}
)"
        , R"(void f()
{
    a();

    b();
}
)"
    },
    FormatSettingsCase{
          // The example from the request; the count after an access
          // specifier is pinned to 0 so that only the removal is checked.
          test_case_name("DeclarationsDefaultRemovesBlankLinesInsideClassBraces")
        , make({.blank_lines = {.count_of_blank_lines = {.after_access_specifier = 0}}})
        , R"(class A
{

public:
    int x;

private:
    int y;

};
)"
        , R"(class A
{
public:
    int x;

private:
    int y;
};
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsFlagsOffKeepBlankLinesInsideBraces")
        , make({.blank_lines = {.remove_after_open_brace_in_declarations = false, .remove_before_close_brace_in_declarations = false}})
        , R"(class A
{

    int x;

};
)"
        , R"(class A
{

    int x;

};
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsAfterOpenBraceOffKeepsOnlyBlankAfterOpenBrace")
        , make({.blank_lines = {.remove_after_open_brace_in_declarations = false}})
        , R"(class A
{

    int x;

};
)"
        , R"(class A
{

    int x;
};
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsBeforeCloseBraceOffKeepsOnlyBlankBeforeCloseBrace")
        , make({.blank_lines = {.remove_before_close_brace_in_declarations = false}})
        , R"(class A
{

    int x;

};
)"
        , R"(class A
{
    int x;

};
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsEmptyBlockRemovedWhenBeforeCloseBraceOn")
        , make({.blank_lines = {.remove_after_open_brace_in_declarations = false}})
        , R"(class A
{

};
)"
        , R"(class A
{
};
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsEmptyBlockRemovedWhenAfterOpenBraceOn")
        , make({.blank_lines = {.remove_before_close_brace_in_declarations = false}})
        , R"(class A
{

};
)"
        , R"(class A
{
};
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsEmptyBlockKeptWhenBothBraceFlagsOff")
        , make({.blank_lines = {.remove_after_open_brace_in_declarations = false, .remove_before_close_brace_in_declarations = false}})
        , R"(class A
{

};
)"
        , R"(class A
{

};
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsRemovesBlankLinesInsideNamespaceBraces")
        , Settings{}
        , R"(namespace N
{

    int x;

}
)"
        , R"(namespace N
{
    int x;
}
)"
    },
    FormatSettingsCase{
          test_case_name("DeclarationsRemovesBlankLinesInsideEnumBraces")
        , Settings{}
        , R"(enum E
{

    a,

    b

};
)"
        , R"(enum E
{
    a,

    b
};
)"
    },
    FormatSettingsCase{
          // The innermost block decides: the struct body is a declaration
          // region even inside a function.
          test_case_name("StructBodyInsideFunctionUsesDeclarationFlag")
        , make({.blank_lines = {.remove_after_open_brace_in_code = false, .remove_before_close_brace_in_code = false}})
        , R"(void f()
{

    struct S
    {

        int x;

    };

}
)"
        , R"(void f()
{

    struct S
    {
        int x;
    };

}
)"
    },
    FormatSettingsCase{
          test_case_name("InitializerBracesAtFileScopeUseDeclarationFlag")
        , Settings{}
        , R"(int a[] = {

    1,

    2

};
)"
        , R"(int a[] = {
    1,

    2
};
)"
    },
    FormatSettingsCase{
          test_case_name("BlankLineAfterBraceWithTrailingCommentIsKept")
        , Settings{}
        , R"(void f()
{ // start

    a();
}
)"
        , R"(void f()
{ // start

    a();
}
)"
    },
    FormatSettingsCase{
          test_case_name("BlankLineAfterTrailingCommentIsKept")
        , Settings{}
        , R"(void f()
{
    a(); // end

}
)"
        , R"(void f()
{
    a(); // end

}
)"
    },
    FormatSettingsCase{
          test_case_name("BlankLineBeforeCommentLineIsKept")
        , Settings{}
        , R"(void f()
{

    // comment
    a();
}
)"
        , R"(void f()
{

    // comment
    a();
}
)"
    }
),
::testing::PrintToStringParamName());
