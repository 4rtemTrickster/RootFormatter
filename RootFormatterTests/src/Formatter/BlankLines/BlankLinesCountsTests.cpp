#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;
using TestSettings::make_active;

// The exact counts of BlankLines.CountOfBlankLines. The neighbours of a run
// are chosen so that only the setting under test decides its length.
class FormatterBlankLinesCountsTest : public FormatterParamTest<FormatSettingsCase> {};

TEST_P(FormatterBlankLinesCountsTest, FormatsWithSettings)
{
    expect_formatting(GetParam().settings, GetParam().input, GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(Counts, FormatterBlankLinesCountsTest, ::testing::Values
(
    // Function definitions.
    FormatSettingsCase{
          test_case_name("FunctionDefinitionsGetExactCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_function_definitions = 2}}})
        , R"(void f()
{
}

void g()
{
}
)"
        , R"(void f()
{
}


void g()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("FunctionDefinitionsDefaultAddsOneLine")
        , make_active()
        , R"(void f()
{
}
void g()
{
}
)"
        , R"(void f()
{
}

void g()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("FunctionDefinitionsRemoveExtraLines")
        , make_active()
        , R"(void f()
{
}



void g()
{
}
)"
        , R"(void f()
{
}

void g()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("FunctionDefinitionsZeroRemovesLines")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_function_definitions = 0}}})
        , R"(void f()
{
}

void g()
{
}
)"
        , R"(void f()
{
}
void g()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("FunctionDefinitionsInsertedLineUsesCrlf")
        , make_active()
        , "void f()\r\n{\r\n}\r\nvoid g()\r\n{\r\n}\r\n"
        , "void f()\r\n{\r\n}\r\n\r\nvoid g()\r\n{\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("KeepMaxCapsExactCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_function_definitions = 3}}})
        , R"(void f()
{
}
void g()
{
}
)"
        , R"(void f()
{
}


void g()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("TemplateFunctionDefinitionCountsAsFunction")
        , make_active()
        , R"(template <typename T>
void f()
{
}
void g()
{
}
)"
        , R"(template <typename T>
void f()
{
}

void g()
{
}
)"
    },

    // Single-line function definitions.
    FormatSettingsCase{
          test_case_name("SingleLineFunctionDefinitionsStayTogether")
        , make_active()
        , R"(int a() { return 1; }
int b() { return 2; }
)"
        , R"(int a() { return 1; }
int b() { return 2; }
)"
    },
    FormatSettingsCase{
          test_case_name("SingleLineFunctionDefinitionTakesLargerNeighbourCount")
        , make_active()
        , R"(void f()
{
}
int g() { return 1; }
)"
        , R"(void f()
{
}

int g() { return 1; }
)"
    },
    FormatSettingsCase{
          test_case_name("SingleLineFunctionDefinitionsGetExactCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_single_line_function_definition = 2}}})
        , R"(int a() { return 1; }
int b() { return 2; }
)"
        , R"(int a() { return 1; }


int b() { return 2; }
)"
    },
    FormatSettingsCase{
          test_case_name("DefaultedSpecialMemberIsSingleLineDefinition")
        , make_active({.blank_lines = {.count_of_blank_lines = {.after_access_specifier = 0}}})
        , R"(class A
{
public:
    A() = default;

    ~A() = default;
};
)"
        , R"(class A
{
public:
    A() = default;
    ~A() = default;
};
)"
    },

    // Function declarations.
    FormatSettingsCase{
          test_case_name("FunctionDeclarationsGetExactCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_function_declarations = 2}}})
        , R"(void f();
void g();
)"
        , R"(void f();


void g();
)"
    },
    FormatSettingsCase{
          test_case_name("DefinitionNextToDeclarationUsesLargerCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_function_declarations = 0}}})
        , R"(void f();

void g()
{
}

void h();
void i()
{
}
)"
        , R"(void f();

void g()
{
}

void h();

void i()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("PureVirtualMethodIsFunctionDeclaration")
        , make_active({.blank_lines = {.count_of_blank_lines = {.after_access_specifier = 0}}})
        , R"(class A
{
public:
    virtual void f() = 0;


    virtual void g() = 0;
};
)"
        , R"(class A
{
public:

    virtual void f() = 0;

    virtual void g() = 0;
};
)"
    },
    FormatSettingsCase{
          test_case_name("PointerAndReferenceReturningDeclarationsAreFunctions")
        , make_active()
        , R"(int* f();
int x;
int& g();
const char* h();
A& operator=(const A&);
)"
        , R"(int* f();

int x;

int& g();

const char* h();

A& operator=(const A&);
)"
    },
    FormatSettingsCase{
          test_case_name("FunctionPointerVariableIsOther")
        , make_active()
        , R"(void (*f)();

void (*g)();
)"
        , R"(void (*f)();
void (*g)();
)"
    },
    FormatSettingsCase{
          test_case_name("ConversionOperatorDeclarationsAreFunctions")
        , make_active()
        , R"(struct S
{
    S();
    ~S();
    explicit operator bool() const;
    operator int() const;
    int x;
    static int y;
};
)"
        , R"(struct S
{
    S();

    ~S();

    explicit operator bool() const;

    operator int() const;

    int x;
    static int y;
};
)"
    },

    // Classes, structs and enums.
    FormatSettingsCase{
          test_case_name("ClassDefinitionsGetExactCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_class_struct_enum_definition = 2}}})
        , R"(class A
{
};
class B
{
};
)"
        , R"(class A
{
};


class B
{
};
)"
    },
    FormatSettingsCase{
          test_case_name("StructAndEnumDefinitionsUseClassCount")
        , make_active({.blank_lines = {.keep_max_in_declarations = 3, .count_of_blank_lines = {.around_class_struct_enum_definition = 3}}})
        , R"(struct S
{
    int x;
};
enum E
{
    a
};
)"
        , R"(struct S
{
    int x;
};



enum E
{
    a
};
)"
    },
    FormatSettingsCase{
          test_case_name("TemplateClassDefinitionCountsAsClass")
        , make_active()
        , R"(template <typename T>
class A
{
};
int x;
)"
        , R"(template <typename T>
class A
{
};

int x;
)"
    },
    FormatSettingsCase{
          test_case_name("NestedClassStructEnumInClassAreTypeDefinitions")
        , make_active()
        , R"(class A
{
    class B
    {
    };
    struct S
    {
    };
    enum E
    {
        a
    };
    int x;
};
)"
        , R"(class A
{
    class B
    {
    };

    struct S
    {
    };

    enum E
    {
        a
    };

    int x;
};
)"
    },
    FormatSettingsCase{
          test_case_name("ForwardDeclarationIsOther")
        , make_active()
        , R"(class A;

class B;
)"
        , R"(class A;
class B;
)"
    },
    FormatSettingsCase{
          test_case_name("TypedefIsOther")
        , make_active()
        , R"(typedef int A;

typedef int B;
)"
        , R"(typedef int A;
typedef int B;
)"
    },

    // Namespaces.
    FormatSettingsCase{
          test_case_name("NamespacesGetExactCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_namespaces = 2}}})
        , R"(namespace A
{
}
namespace B
{
}
)"
        , R"(namespace A
{
}


namespace B
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("NamespaceAliasIsOther")
        , make_active()
        , R"(namespace B = A;

namespace C = A;
)"
        , R"(namespace B = A;
namespace C = A;
)"
    },
    FormatSettingsCase{
          test_case_name("ItemsInsideNamespaceUseCounts")
        , make_active()
        , R"(namespace N
{
void f();
void g();
}
)"
        , R"(namespace N
{
void f();

void g();
}
)"
    },

    // Access specifiers.
    FormatSettingsCase{
          test_case_name("AccessSpecifiersGetExactCounts")
        , make_active({.blank_lines = {.count_of_blank_lines = {.before_access_specifier = 2, .after_access_specifier = 0}}})
        , R"(class A
{
    int x;
public:
    int y;
private:
    int z;
};
)"
        , R"(class A
{
    int x;


public:
    int y;


private:
    int z;
};
)"
    },
    FormatSettingsCase{
          test_case_name("AccessSpecifiersDefaultAddLineBeforeAndAfter")
        , make_active()
        , R"(class A
{
    int x;
public:
    int y;
};
)"
        , R"(class A
{
    int x;

public:

    int y;
};
)"
    },
    FormatSettingsCase{
          test_case_name("AccessSpecifierRemovesExtraLines")
        , make_active()
        , R"(class A
{
public:



    int y;
};
)"
        , R"(class A
{
public:

    int y;
};
)"
    },
    FormatSettingsCase{
          test_case_name("SpecifierOnSameLineAsMemberCountsBeforeIt")
        , make_active()
        , R"(class A
{
    int x;
public: int y;
};
)"
        , R"(class A
{
    int x;

public: int y;
};
)"
    },

    // Other declarations and preprocessor lines.
    FormatSettingsCase{
          test_case_name("OtherDeclarationsDefaultHaveNoBlankLines")
        , make_active()
        , R"(int a;

int b;
)"
        , R"(int a;
int b;
)"
    },
    FormatSettingsCase{
          test_case_name("OtherDeclarationsGetExactCount")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , R"(int a;
int b;
)"
        , R"(int a;

int b;
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorLinesAreOther")
        , make_active()
        , R"(#include <a>

#include <b>

int x;
)"
        , R"(#include <a>
#include <b>
int x;
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorLineNextToFunctionUsesLargerCount")
        , make_active()
        , R"(#include <a>
void f()
{
}
)"
        , R"(#include <a>

void f()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("ItemsInsideIfdefBlockUseCounts")
        , make_active()
        , R"(#ifdef X
void f();
void g();
#endif
)"
        , R"(#ifdef X
void f();

void g();
#endif
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorBlockCountsAsOtherItem")
        , make_active()
        , R"(int x;

#ifdef X
void f();
#endif

int y;
)"
        , R"(int x;
#ifdef X
void f();
#endif
int y;
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorBlockGetsBlankLinesWhenOtherCountIsOne")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , R"(int x;
#ifdef X
void f();
#endif
int y;
)"
        , R"(int x;

#ifdef X
void f();
#endif

int y;
)"
    },
    FormatSettingsCase{
          test_case_name("ExternCBlockCountsAsOtherItem")
        , make_active()
        , R"(int x;

extern "C"
{
    void f();
}

int y;
)"
        , R"(int x;
extern "C"
{
    void f();
}
int y;
)"
    },
    FormatSettingsCase{
          test_case_name("ExternCBlockGetsBlankLinesWhenOtherCountIsOne")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , R"(int x;
extern "C"
{
    void f();
}
int y;
)"
        , R"(int x;

extern "C"
{
    void f();
}

int y;
)"
    },
    FormatSettingsCase{
          // #if inside a function body is code: blank lines in it are preserved.
          test_case_name("PreprocessorInsideFunctionIsCode")
        , make_active()
        , R"(void f()
{
    a();
#if X
    b();

    c();
#endif
}
)"
        , R"(void f()
{
    a();
#if X
    b();

    c();
#endif
}
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorInsideFunctionDoesNotInsertStatementBlanks")
        , make_active({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , R"(void f()
{
    a();
#if X
    b();
    c();
#endif
}
)"
        , R"(void f()
{
    a();
#if X
    b();
    c();
#endif
}
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorInsideEnumKeepsEnumeratorBlanks")
        , make_active()
        , R"(enum E
{
    a,
#if X
    b,

    c
#endif
};
)"
        , R"(enum E
{
    a,
#if X
    b,

    c
#endif
};
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorInsideInitializerListKeepsElementBlanks")
        , make_active()
        , R"(int a[] = {
    1,
#if X
    2,

    3
#endif
};
)"
        , R"(int a[] = {
    1,
#if X
    2,

    3
#endif
};
)"
    },

    // Comments keep the author's layout.
    // Comments keep the author's layout, but KeepMax still applies to their runs.
    FormatSettingsCase{
          test_case_name("CommentAdjacentRunIsClampedByKeepMax")
        , make_active({.blank_lines = {.keep_max_in_declarations = 2}})
        , R"(void f()
{
}



// about g



void g()
{
}
)"
        , R"(void f()
{
}


// about g


void g()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("CommentLineKeepsBlankLinesAroundIt")
        , make_active()
        , R"(void f()
{
}


// about g


void g()
{
}
)"
        , R"(void f()
{
}


// about g


void g()
{
}
)"
    },
    FormatSettingsCase{
          test_case_name("CommentAttachedToFunctionStaysAttached")
        , make_active()
        , R"(void f()
{
}
// about g
void g()
{
}
)"
        , R"(void f()
{
}
// about g
void g()
{
}
)"
    }
),
::testing::PrintToStringParamName());
