#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>

#include "Formatter/IndentDetection.h"
#include "TS/SpanSet.h"

namespace
{

TS::SpanSet make_spans(const std::initializer_list<TS::ByteSpan> spans)
{
    TS::SpanSet set;
    for (const TS::ByteSpan& span : spans)
    {
        set.add(span);
    }
    set.finalize();
    return set;
}

void expect_detected
(
      const std::optional<IndentDetection::DetectedIndent>& actual
    , const IndentStyle expected_style
    , const std::size_t expected_size
)
{
    ASSERT_TRUE(actual.has_value());
    EXPECT_EQ(actual->style, expected_style);
    EXPECT_EQ(actual->size, expected_size);
}

}  // namespace

TEST(IndentDetectionTest, MostCommonStepWins)
{
    expect_detected(IndentDetection::Detect("int a;\n    if (x) {\n        y();\n    }\n", make_spans({})), IndentStyle::Spaces, 4);
}

TEST(IndentDetectionTest, TiePicksTheSmallestStep)
{
    // Widths {4, 6}: the steps 4 and 2 both appear once, the smaller one wins.
    expect_detected(IndentDetection::Detect("    a;\n      b;\n", make_spans({})), IndentStyle::Spaces, 2);
}

TEST(IndentDetectionTest, SingleWidthIsItsOwnStep)
{
    expect_detected(IndentDetection::Detect("  a;\n", make_spans({})), IndentStyle::Spaces, 2);
}

TEST(IndentDetectionTest, TabsAreDetected)
{
    expect_detected(IndentDetection::Detect("\tif (x) {\n\t\ty();\n", make_spans({})), IndentStyle::Tabs, 1);
}

TEST(IndentDetectionTest, SpaceAndTabTieIsUndetermined)
{
    EXPECT_FALSE(IndentDetection::Detect("  a;\n\tb;\n", make_spans({})).has_value());
}

TEST(IndentDetectionTest, NoIndentIsUndetermined)
{
    EXPECT_FALSE(IndentDetection::Detect("a;\nb;\n", make_spans({})).has_value());
}

TEST(IndentDetectionTest, LinesInsideMultilineTokensAreIgnored)
{
    // The raw string embeds a code sample with 2- and 4-space indents.
    const std::string code =
        "int main() {\n"
        "    const char* s = R\"(\n"
        "  if (y) {\n"
        "    z();\n"
        "  }\n"
        ")\";\n"
        "    return 0;\n"
        "}\n";

    // Without spans the sample votes together with the code: size 2.
    expect_detected(IndentDetection::Detect(code, make_spans({})), IndentStyle::Spaces, 2);

    // With the raw string span the sample is token content: the code indent is 4.
    const std::size_t raw_start = code.find("R\"(");
    const std::size_t raw_end   = code.find(")\"") + 2;

    expect_detected
    (
          IndentDetection::Detect(code, make_spans({TS::ByteSpan{static_cast<uint32_t>(raw_start), static_cast<uint32_t>(raw_end)}}))
        , IndentStyle::Spaces
        , 4
    );
}
