#pragma once

#include <string>
#include <vector>

#include "TestPrint.h"

/// Parameter: an invalid YAML document.
struct InvalidSettingsCase
{
    test_case_name name;
    std::string yaml;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(InvalidSettingsCase)

inline std::vector<InvalidSettingsCase> invalid_settings_cases()
{
    return
    {
        InvalidSettingsCase{
              "UnknownIndentStyle"
            , R"(Indent:
  Style: Bananas
)"
        },
        InvalidSettingsCase{
              "RenamedIndentWidthKey"
            , R"(Indent:
  Width: 2
)"
        },
        InvalidSettingsCase{
              "NonMappingDocument"
            , R"(- a
- b
)"
        },
        InvalidSettingsCase{
              "NonMappingIndentSection"
            , R"(Indent: 4
)"
        },
        InvalidSettingsCase{
              "ZeroIndentSize"
            , R"(Indent:
  Size: 0
)"
        },
        InvalidSettingsCase{
              "ZeroIndentSizeWithKeep"
            , R"(Indent:
  Style: Keep
  Size: 0
)"
        },
        InvalidSettingsCase{
              "NegativeIndentSize"
            , R"(Indent:
  Size: -1
)"
        },
        InvalidSettingsCase{
              "NonNumericIndentSize"
            , R"(Indent:
  Size: abc
)"
        },
        InvalidSettingsCase{
              "IndentSizeTooLarge"
            , R"(Indent:
  Size: 17
)"
        },
        InvalidSettingsCase{
              "MalformedYamlSyntax"
            , R"(Indent: [unclosed
)"
        },
        InvalidSettingsCase{
              "UnknownBraceStyle"
            , R"(Braces:
  Style: Bananas
)"
        },
        InvalidSettingsCase{
              "RemovedLeaveBraceStyle"
            , R"(Braces:
  Style: Leave
)"
        },
        InvalidSettingsCase{
              "UnknownSingleLineBraceStyle"
            , R"(Braces:
  SingleLine: Bananas
)"
        },
        InvalidSettingsCase{
              "NonMappingBracesSection"
            , R"(Braces: 4
)"
        },
        InvalidSettingsCase{
              "UnknownLineEndingStyle"
            , R"(LineEndings: Bananas
)"
        },
        InvalidSettingsCase{
              "NonStringLineEndingStyle"
            , R"(LineEndings: 4
)"
        },
        InvalidSettingsCase{
              "NonMappingBlankLinesSection"
            , R"(BlankLines: 4
)"
        },
        InvalidSettingsCase{
              "NonMappingCountOfBlankLines"
            , R"(BlankLines:
  CountOfBlankLines: 4
)"
        },
        InvalidSettingsCase{
              "NegativeKeepMaxBlankLines"
            , R"(BlankLines:
  KeepMaxBlankLinesInDeclarations: -1
)"
        },
        InvalidSettingsCase{
              "FractionalBlankLineCount"
            , R"(BlankLines:
  KeepMaxBlankLinesInCode: 2.5
)"
        },
        InvalidSettingsCase{
              "NonNumericBlankLineCount"
            , R"(BlankLines:
  KeepMaxBlankLinesInDeclarations: abc
)"
        },
        InvalidSettingsCase{
              "NonScalarBlankLineCount"
            , R"(BlankLines:
  KeepMaxBlankLinesInCode: [1]
)"
        },
        InvalidSettingsCase{
              "NegativeAroundCount"
            , R"(BlankLines:
  CountOfBlankLines:
    AroundFunctionDefinitions: -2
)"
        },
        InvalidSettingsCase{
              "BlankLineCountTooLarge"
            , R"(BlankLines:
  CountOfBlankLines:
    AroundNamespaces: 17
)"
        },
        InvalidSettingsCase{
              "NonBoolRemoveBlankLines"
            , R"(BlankLines:
  RemoveBlankLinesAfterOpenBraceInCode: Banana
)"
        },
        InvalidSettingsCase{
              "UnknownFinalNewlineStyle"
            , R"(BlankLines:
  FinalNewline: Bananas
)"
        },
        InvalidSettingsCase{
              "NonStringFinalNewlineStyle"
            , R"(BlankLines:
  FinalNewline: 4
)"
        },
        InvalidSettingsCase{
              "LowercaseBlankLinesSection"
            , R"(blanklines:
  keepmaxblanklinesincode: 2
)"
        },
        InvalidSettingsCase{
              "LowercaseCountOfBlankLinesKey"
            , R"(BlankLines:
  CountOfBlankLines:
    aroundnamespaces: 2
)"
        },
        InvalidSettingsCase{
              "NonMappingSpacingSection"
            , R"(Spacing: 4
)"
        },
        InvalidSettingsCase{
              "NonBoolSpacingValue"
            , R"(Spacing:
  AroundOperators: Banana
)"
        },
        InvalidSettingsCase{
              "NonMappingTypeModifiersSection"
            , R"(Spacing:
  TypeModifiers: 4
)"
        },
        InvalidSettingsCase{
              "UnknownTypeModifierStyle"
            , R"(Spacing:
  TypeModifiers:
    Variables: Bananas
)"
        },
        InvalidSettingsCase{
              "UnknownNamespaceStyle"
            , R"(Indent:
  NamespaceIndent: Bananas
)"
        },
        InvalidSettingsCase{
              "RemovedLeaveNamespaceStyle"
            , R"(Indent:
  NamespaceIndent: Leave
)"
        },
        InvalidSettingsCase{
              "NonScalarNamespaceStyle"
            , R"(Indent:
  NamespaceIndent: [1]
)"
        },
        InvalidSettingsCase{
              "LowercaseSectionName"
            , R"(indent:
  style: spaces
  size: 2
)"
        },
        InvalidSettingsCase{
              "LowercaseNestedKey"
            , R"(Indent:
  style: Spaces
)"
        },
        InvalidSettingsCase{
              "LowercaseRenamedWidthKey"
            , R"(Indent:
  width: 2
)"
        }
    };
}
