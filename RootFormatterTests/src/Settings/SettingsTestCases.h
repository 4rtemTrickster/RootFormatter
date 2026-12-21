#pragma once

#include <string>
#include <vector>

#include "Settings/Settings.h"
#include "TestPrint.h"
#include "TestSettings.h"

/// Parameter: a valid YAML document and the settings it must parse to.
struct ValidSettingsCase
{
    test_case_name name;
    std::string yaml;
    Settings expected;
};

DEFINE_TEST_PARAM_PRINT_OPERATOR(ValidSettingsCase)

inline std::vector<ValidSettingsCase> valid_settings_cases()
{
    using TestSettings::make;

    return
    {
        ValidSettingsCase{
              "DefaultsOnEmptyDocument"
            , ""
            , make()
        },
        ValidSettingsCase{
              "DefaultsWithoutIndentSection"
            , R"(Other: Value
)"
            , make()
        },
        ValidSettingsCase{
              "SpacesStyle"
            , R"(Indent:
  Style: Spaces
  Size: 2
)"
            , make({.indent_size = 2})
        },
        ValidSettingsCase{
              "TabsStyle"
            , R"(Indent:
  Style: Tabs
  Size: 8
)"
            , make({.indent_style = IndentStyle::Tabs, .indent_size = 8})
        },
        ValidSettingsCase{
              "KeepStyle"
            , R"(Indent:
  Style: Keep
)"
            , make({.indent_style = IndentStyle::Keep})
        },
        ValidSettingsCase{
              "NormalizeStyle"
            , R"(Indent:
  Style: Normalize
)"
            , make({.indent_style = IndentStyle::Normalize})
        },
        ValidSettingsCase{
              "BraceStyleAttach"
            , R"(Braces:
  Style: Attach
)"
            , make({.brace_style = BraceStyle::Attach})
        },
        ValidSettingsCase{
              "BraceStyleAllman"
            , R"(Braces:
  Style: Allman
)"
            , make({.brace_style = BraceStyle::Allman})
        },
        ValidSettingsCase{
              "BraceStyleKeepExplicit"
            , R"(Braces:
  Style: Keep
)"
            , make()
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAttach"
            , R"(Braces:
  SingleLine: Attach
)"
            , make({.single_line_brace_style = BraceStyle::Attach})
        },
        ValidSettingsCase{
              "SingleLineBraceStyleAllman"
            , R"(Braces:
  SingleLine: Allman
)"
            , make({.single_line_brace_style = BraceStyle::Allman})
        },
        ValidSettingsCase{
              "AllOptionsTogether"
            , R"(Indent:
  Style: Tabs
  Size: 2
Braces:
  Style: Allman
  SingleLine: Attach
LineEndings: Crlf
FinalNewline: Remove
Spacing:
  AroundOperators: true
  AfterComma: false
  BeforeKeywordParens: true
  InsideParentheses: false
  InsideEmptyParentheses: true
  InsideBraces: true
  InsideEmptyBraces: false
  InsideAngleBrackets: false
  InsideEmptyAngleBrackets: true
  BeforeAngleBrackets: true
  TypeModifiers:
    Variables: Left
    Parameters: Middle
    ReturnType: Right
)"
            , make
              ({
                    .indent_style = IndentStyle::Tabs
                  , .indent_size = 2
                  , .brace_style = BraceStyle::Allman
                  , .single_line_brace_style = BraceStyle::Attach
                  , .line_ending = LineEndingStyle::Crlf
                  , .around_operators = true
                  , .after_comma = false
                  , .before_keyword_parens = true
                  , .inside_parentheses = false
                  , .inside_empty_parentheses = true
                  , .inside_braces = true
                  , .inside_empty_braces = false
                  , .inside_angle_brackets = false
                  , .inside_empty_angle_brackets = true
                  , .before_angle_brackets = true
                  , .type_modifiers =
                    {
                          .variables = TypeModifierSpacing::Left
                        , .parameters = TypeModifierSpacing::Middle
                        , .return_type = TypeModifierSpacing::Right
                    }
                  , .final_newline = FinalNewlineStyle::Remove
              })
        },
        ValidSettingsCase{
              "InsideParenthesesTrue"
            , R"(Spacing:
  InsideParentheses: true
)"
            , make({.inside_parentheses = true})
        },
        ValidSettingsCase{
              "InsideEmptyParenthesesFalse"
            , R"(Spacing:
  InsideEmptyParentheses: false
)"
            , make({.inside_empty_parentheses = false})
        },
        ValidSettingsCase{
              "InsideBracesTrue"
            , R"(Spacing:
  InsideBraces: true
)"
            , make({.inside_braces = true})
        },
        ValidSettingsCase{
              "InsideEmptyBracesFalse"
            , R"(Spacing:
  InsideEmptyBraces: false
)"
            , make({.inside_empty_braces = false})
        },
        ValidSettingsCase{
              "InsideAngleBracketsTrue"
            , R"(Spacing:
  InsideAngleBrackets: true
)"
            , make({.inside_angle_brackets = true})
        },
        ValidSettingsCase{
              "InsideEmptyAngleBracketsFalse"
            , R"(Spacing:
  InsideEmptyAngleBrackets: false
)"
            , make({.inside_empty_angle_brackets = false})
        },
        ValidSettingsCase{
              "BeforeAngleBracketsTrue"
            , R"(Spacing:
  BeforeAngleBrackets: true
)"
            , make({.before_angle_brackets = true})
        },
        ValidSettingsCase{
              "BeforeAngleBracketsFalse"
            , R"(Spacing:
  BeforeAngleBrackets: false
)"
            , make({.before_angle_brackets = false})
        },
        ValidSettingsCase{
              "TypeModifiersStyles"
            , R"(Spacing:
  TypeModifiers:
    Variables: Left
    Parameters: Middle
    ReturnType: Right
)"
            , make({.type_modifiers =
              {
                    .variables = TypeModifierSpacing::Left
                  , .parameters = TypeModifierSpacing::Middle
                  , .return_type = TypeModifierSpacing::Right
              }})
        },
        ValidSettingsCase{
              "TypeModifiersKeep"
            , R"(Spacing:
  TypeModifiers:
    Variables: Keep
)"
            , make({.type_modifiers = {.variables = TypeModifierSpacing::Keep}})
        },
        ValidSettingsCase{
              "MaxIndentSizeAccepted"
            , R"(Indent:
  Size: 16
)"
            , make({.indent_size = Settings::MAX_INDENT_SIZE})
        },
        ValidSettingsCase{
              "UnknownKeysAreIgnored"
            , R"(Indent:
  Banana: 1
)"
            , make()
        },
        ValidSettingsCase{
              "NullRootUsesDefaults"
            , R"(~
)"
            , make()
        },
        ValidSettingsCase{
              "LineEndingsLf"
            , R"(LineEndings: Lf
)"
            , make({.line_ending = LineEndingStyle::Lf})
        },
        ValidSettingsCase{
              "LineEndingsCrlf"
            , R"(LineEndings: Crlf
)"
            , make({.line_ending = LineEndingStyle::Crlf})
        },
        ValidSettingsCase{
              "LineEndingsKeep"
            , R"(LineEndings: Keep
)"
            , make()
        },
        ValidSettingsCase{
              "LineEndingsNormalize"
            , R"(LineEndings: Normalize
)"
            , make({.line_ending = LineEndingStyle::Normalize})
        },
        ValidSettingsCase{
              "NamespaceIndentKeepStyle"
            , R"(Indent:
  NamespaceIndent: Keep
)"
            , make()
        },
        ValidSettingsCase{
              "NamespaceIndentIndentStyle"
            , R"(Indent:
  NamespaceIndent: Indent
)"
            , make({.namespace_style = NamespaceStyle::Indent})
        },
        ValidSettingsCase{
              "NamespaceIndentNoIndentStyle"
            , R"(Indent:
  NamespaceIndent: NoIndent
)"
            , make({.namespace_style = NamespaceStyle::NoIndent})
        },
        ValidSettingsCase{
              "FinalNewlineAdd"
            , R"(FinalNewline: Add
)"
            , make({.final_newline = FinalNewlineStyle::Add})
        },
        ValidSettingsCase{
              "FinalNewlineRemove"
            , R"(FinalNewline: Remove
)"
            , make({.final_newline = FinalNewlineStyle::Remove})
        },
        ValidSettingsCase{
              "FinalNewlineKeep"
            , R"(FinalNewline: Keep
)"
            , make()
        },
        ValidSettingsCase{
              "NamespaceIndentUnknownKeyIgnored"
            , R"(Indent:
  NamespaceIndent: Keep
  Banana: 1
)"
            , make()
        }
    };
}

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
              "UnknownFinalNewlineStyle"
            , R"(FinalNewline: Bananas
)"
        },
        InvalidSettingsCase{
              "NonStringFinalNewlineStyle"
            , R"(FinalNewline: 4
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
