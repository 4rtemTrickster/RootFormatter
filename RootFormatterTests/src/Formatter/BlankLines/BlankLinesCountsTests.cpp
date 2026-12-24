#include <gtest/gtest.h>

#include <string>

#include "FormatterTestSupport.h"
#include "TestPrint.h"
#include "TestSettings.h"

using TestSettings::make;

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
        , make({.blank_lines = {.count_of_blank_lines = {.around_function_definitions = 2}}})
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
        , Settings{}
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
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_function_definitions = 0}}})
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
        , Settings{}
        , "void f()\r\n{\r\n}\r\nvoid g()\r\n{\r\n}\r\n"
        , "void f()\r\n{\r\n}\r\n\r\nvoid g()\r\n{\r\n}\r\n"
    },
    FormatSettingsCase{
          test_case_name("KeepMaxCapsExactCount")
        , make({.blank_lines = {.count_of_blank_lines = {.around_function_definitions = 3}}})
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
        , Settings{}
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
        , Settings{}
        , R"(int a() { return 1; }
int b() { return 2; }
)"
        , R"(int a() { return 1; }
int b() { return 2; }
)"
    },
    FormatSettingsCase{
          test_case_name("SingleLineFunctionDefinitionTakesLargerNeighbourCount")
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_single_line_function_definition = 2}}})
        , R"(int a() { return 1; }
int b() { return 2; }
)"
        , R"(int a() { return 1; }


int b() { return 2; }
)"
    },
    FormatSettingsCase{
          test_case_name("DefaultedSpecialMemberIsSingleLineDefinition")
        , make({.blank_lines = {.count_of_blank_lines = {.after_access_specifier = 0}}})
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_function_declarations = 2}}})
        , R"(void f();
void g();
)"
        , R"(void f();


void g();
)"
    },
    FormatSettingsCase{
          test_case_name("DefinitionNextToDeclarationUsesLargerCount")
        , make({.blank_lines = {.count_of_blank_lines = {.around_function_declarations = 0}}})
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
        , make({.blank_lines = {.count_of_blank_lines = {.after_access_specifier = 0}}})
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
        , Settings{}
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
        , Settings{}
        , R"(void (*f)();

void (*g)();
)"
        , R"(void (*f)();
void (*g)();
)"
    },
    FormatSettingsCase{
          test_case_name("ConversionOperatorDeclarationsAreFunctions")
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_class_struct_enum_definition = 2}}})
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
        , make({.blank_lines = {.keep_max_in_declarations = 3, .count_of_blank_lines = {.around_class_struct_enum_definition = 3}}})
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
        , Settings{}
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
        , Settings{}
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
        , Settings{}
        , R"(class A;

class B;
)"
        , R"(class A;
class B;
)"
    },
    FormatSettingsCase{
          test_case_name("TypedefIsOther")
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_namespaces = 2}}})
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
        , Settings{}
        , R"(namespace B = A;

namespace C = A;
)"
        , R"(namespace B = A;
namespace C = A;
)"
    },
    FormatSettingsCase{
          test_case_name("ItemsInsideNamespaceUseCounts")
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.before_access_specifier = 2, .after_access_specifier = 0}}})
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
        , Settings{}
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
        , Settings{}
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
        , Settings{}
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
        , Settings{}
        , R"(int a;

int b;
)"
        , R"(int a;
int b;
)"
    },
    FormatSettingsCase{
          test_case_name("OtherDeclarationsGetExactCount")
        , make({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
        , R"(int a;
int b;
)"
        , R"(int a;

int b;
)"
    },
    FormatSettingsCase{
          test_case_name("PreprocessorLinesAreOther")
        , Settings{}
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
        , Settings{}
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
        , Settings{}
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
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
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
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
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
        , Settings{}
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
        , make({.blank_lines = {.count_of_blank_lines = {.around_other_definitions_and_declarations = 1}}})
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
        , Settings{}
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
        , Settings{}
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
        , make({.blank_lines = {.keep_max_in_declarations = 2}})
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
        , Settings{}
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
        , Settings{}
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
