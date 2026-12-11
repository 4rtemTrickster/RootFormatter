#pragma once

#include <ostream>
#include <string>

/// Имя тестового кейса для параметризованных наборов gtest.
using test_case_name = std::string;

/// Генерирует operator<< для структур-параметров gtest с полем name.
#define DEFINE_TEST_PARAM_PRINT_OPERATOR(Type) \
std::ostream& operator << (std::ostream& stream, const Type& test_case) \
{ \
    return stream << test_case.name; \
}
