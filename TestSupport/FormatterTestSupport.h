#pragma once

#include <gtest/gtest.h>

#include <boost/range/algorithm/sort.hpp>
#include <ostream>
#include <string>

#include "Formatter/Formatter.h"
#include "Settings/Settings.h"
#include "TestPrint.h"
#include "TestSettings.h"

/// Removes all whitespace: the formatter must not change anything else.
inline std::string strip_whitespace(const std::string& text)
{
    std::string result;
    result.reserve(text.size());

    for (const char ch : text)
    {
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
        {
            result.push_back(ch);
        }
    }

    return result;
}

/// Removes all whitespace and sorts the characters: an output that
/// intentionally reorders characters still must not lose or duplicate any.
inline std::string sorted_non_whitespace(const std::string& text)
{
    std::string result = strip_whitespace(text);
    boost::range::sort(result);
    return result;
}

/// Formatter test base: adds the shared format_source helper to any gtest base class.
template <typename Base>
class FormatterTestSupport : public Base
{
protected:
    std::string format_source(const std::string& source)
    {
        // Active defaults: format_source keeps exercising active formatting
        // (Spaces/4, active blank-line rules) now that the Settings defaults
        // are a no-op.
        Formatter formatter(TestSettings::make_active());
        return formatter.format(source);
    }

    /// Exact result plus two formatter invariants: non-whitespace characters
    /// are preserved, and the expected text is a fixed point.
    void expect_formatting(const std::string& input, const std::string& expected)
    {
        const std::string actual = format_source(input);

        EXPECT_EQ(expected, actual);
        EXPECT_EQ(strip_whitespace(input), strip_whitespace(actual));
        EXPECT_EQ(expected, format_source(expected));
    }

    /// @param preserves_order false when the expected output intentionally
    ///        reorders characters (e.g. an opening brace moved before a
    ///        trailing line comment).
    void expect_formatting
    (
          const Settings& settings
        , const std::string& input
        , const std::string& expected
        , const bool preserves_order = true
    )
    {
        Formatter formatter(settings);
        const std::string actual = formatter.format(input);

        EXPECT_EQ(expected, actual);

        if (preserves_order)
        {
            EXPECT_EQ(strip_whitespace(input), strip_whitespace(actual));
        }
        else
        {
            EXPECT_EQ(sorted_non_whitespace(input), sorted_non_whitespace(actual));
        }

        EXPECT_EQ(expected, formatter.format(expected));
    }
};

/// Base for non-parameterized formatter tests.
using FormatterTestBase = FormatterTestSupport<::testing::Test>;

/// Base for parameterized formatter tests.
template <typename Param>
using FormatterParamTest = FormatterTestSupport<::testing::TestWithParam<Param>>;

/// Parameter: source code and its expected formatting result.
struct FormatCase
{
    test_case_name name;
    std::string input;
    std::string expected;
};

inline std::ostream& operator << (std::ostream& stream, const FormatCase& test_case)
{
    return stream << test_case.name;
}

/// Parameter: settings, source code and expected formatting result.
struct FormatSettingsCase
{
    test_case_name name;
    Settings settings;
    std::string input;
    std::string expected;
    /// False when the expected output intentionally reorders characters
    /// (e.g. an opening brace moved before a trailing line comment).
    bool preserves_order = true;
};

inline std::ostream& operator << (std::ostream& stream, const FormatSettingsCase& test_case)
{
    return stream << test_case.name;
}
