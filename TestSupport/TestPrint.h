#pragma once

#include <ostream>
#include <string>

/// Test case name for parameterized gtest suites.
using test_case_name = std::string;

/// Generates operator<< for gtest parameter structs with a name field.
#define DEFINE_TEST_PARAM_PRINT_OPERATOR(Type) \
std::ostream& operator << (std::ostream& stream, const Type& test_case) \
{ \
    return stream << test_case.name; \
}
