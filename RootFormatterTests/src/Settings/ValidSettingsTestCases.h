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
            , make({.indent_style = IndentStyle::Spaces, .indent_size = 2})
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
BlankLines:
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
            , R"(BlankLines:
  FinalNewline: Add
)"
            , make({.final_newline = FinalNewlineStyle::Add})
        },
        ValidSettingsCase{
              "FinalNewlineRemove"
            , R"(BlankLines:
  FinalNewline: Remove
)"
            , make({.final_newline = FinalNewlineStyle::Remove})
        },
        ValidSettingsCase{
              "FinalNewlineKeep"
            , R"(BlankLines:
  FinalNewline: Keep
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
        },
        ValidSettingsCase{
              "BlankLinesKeepMax"
            , R"(BlankLines:
  KeepMaxBlankLinesInDeclarations: 1
  KeepMaxBlankLinesInCode: 3
)"
            , make({.blank_lines = {.keep_max_in_declarations = 1, .keep_max_in_code = 3}})
        },
        ValidSettingsCase{
              "BlankLinesRemoveInsideBraces"
            , R"(BlankLines:
  RemoveBlankLinesAfterOpenBraceInDeclarations: false
  RemoveBlankLinesBeforeCloseBraceInDeclarations: false
  RemoveBlankLinesAfterOpenBraceInCode: false
  RemoveBlankLinesBeforeCloseBraceInCode: false
)"
            , make({.blank_lines = {
                  .remove_after_open_brace_in_declarations = false
                , .remove_before_close_brace_in_declarations = false
                , .remove_after_open_brace_in_code = false
                , .remove_before_close_brace_in_code = false
              }})
        },
        ValidSettingsCase{
              "BlankLinesRemoveInsideBracesIndependent"
            , R"(BlankLines:
  RemoveBlankLinesAfterOpenBraceInDeclarations: false
  RemoveBlankLinesBeforeCloseBraceInCode: false
)"
            , make({.blank_lines = {
                  .remove_after_open_brace_in_declarations = false
                , .remove_before_close_brace_in_code = false
              }})
        },
        ValidSettingsCase{
              "BlankLinesOldInsideBracesKeysIgnored"
            , R"(BlankLines:
  RemoveBlankLinesInsideCBInDeclarations: false
  RemoveBlankLinesInsideCBInCode: false
)"
            , make()
        },
        ValidSettingsCase{
              "BlankLinesCounts"
            , R"(BlankLines:
  CountOfBlankLines:
    AroundClassStructEnumDefinition: 2
    AroundFunctionDeclarations: 3
    AroundFunctionDefinitions: 4
    AroundSingleLineFunctionDefinition: 5
    AroundNamespaces: 6
    AroundOtherDefinitionsAndDeclarations: 7
    BeforeAccessSpecifier: 8
    AfterAccessSpecifier: 9
)"
            , make
              ({
                  .blank_lines =
                    {
                        .count_of_blank_lines =
                          {
                              .around_class_struct_enum_definition       = 2
                            , .around_function_declarations              = 3
                            , .around_function_definitions               = 4
                            , .around_single_line_function_definition    = 5
                            , .around_namespaces                         = 6
                            , .around_other_definitions_and_declarations = 7
                            , .before_access_specifier                   = 8
                            , .after_access_specifier                    = 9
                          }
                    }
              })
        },
        ValidSettingsCase{
              "BlankLinesZeroCounts"
            , R"(BlankLines:
  KeepMaxBlankLinesInDeclarations: 0
  CountOfBlankLines:
    AroundFunctionDefinitions: 0
)"
            , make({.blank_lines = {.keep_max_in_declarations = 0, .count_of_blank_lines = {.around_function_definitions = 0}}})
        },
        ValidSettingsCase{
              "BlankLinesMaxCountAccepted"
            , R"(BlankLines:
  KeepMaxBlankLinesInCode: 16
)"
            , make({.blank_lines = {.keep_max_in_code = Settings::MAX_BLANK_LINES}})
        },
        ValidSettingsCase{
              "BlankLinesExplicitNullIsUnset"
            , R"(BlankLines:
  RemoveBlankLinesAfterOpenBraceInCode:
  RemoveBlankLinesBeforeCloseBraceInCode:
)"
            , make()
        },
        ValidSettingsCase{
              "BlankLinesPartialSection"
            , R"(BlankLines:
  CountOfBlankLines:
    AroundNamespaces: 2
)"
            , make({.blank_lines = {.count_of_blank_lines = {.around_namespaces = 2}}})
        },
        ValidSettingsCase{
              "BlankLinesUnknownKeyIgnored"
            , R"(BlankLines:
  Banana: 1
  CountOfBlankLines:
    Banana: 1
)"
            , make()
        },
        ValidSettingsCase{
              // The key moved under BlankLines: the old place is an unknown key now.
              "RootFinalNewlineIsIgnored"
            , R"(FinalNewline: Add
)"
            , make()
        }
    };
}
