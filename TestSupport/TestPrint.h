#pragma once

#include <ostream>
#include <string>

/// Test case name for parameterized gtest suites.
using test_case_name = std::string;

/// Generates operator<< for gtest parameter structs with a name field.
/// Inline: the macro may be used in a header shared by several test files.
#define DEFINE_TEST_PARAM_PRINT_OPERATOR(Type) \
inline std::ostream& operator << (std::ostream& stream, const Type& test_case) \
{ \
    return stream << test_case.name; \
}
