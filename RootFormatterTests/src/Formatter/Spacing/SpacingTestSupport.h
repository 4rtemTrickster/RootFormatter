#pragma once

#include <optional>

#include "Formatter/FormatterTestSupport.h"
#include "Settings/Settings.h"

namespace SpacingTest
{

/// Tri-state spacing options: nullopt leaves the source text as is.
struct Options
{
    std::optional<bool> around_operators;
    std::optional<bool> after_comma;
    std::optional<bool> before_keyword_parens;
    std::optional<bool> inside_parentheses;
    std::optional<bool> inside_empty_parentheses;
};

/// Builds settings that differ from the defaults only in the spacing keys.
inline Settings settings(const Options& options = {})
{
    return Settings
    (
          IndentStyle::Spaces
        , Settings::DEFAULT_INDENT_SIZE
        , BraceStyle::Leave
        , BraceStyle::Leave
        , LineEndingStyle::Keep
        , options.around_operators
        , options.after_comma
        , options.before_keyword_parens
        , options.inside_parentheses
        , options.inside_empty_parentheses
    );
}

}  // namespace SpacingTest
