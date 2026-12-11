#include "Tools.h"

#include <iostream>

namespace
{

constexpr const char* EXCEPTION_LABEL = "exception: ";
constexpr const char* NEW_LINE = "\n";

}  // namespace

namespace Tools
{

void print_exceptions(const std::exception& ex, int level)
{
    std::cerr << std::string(level, ' ') << EXCEPTION_LABEL << ex.what() << NEW_LINE;
    try
    {
        std::rethrow_if_nested(ex);
    }
    catch (const std::exception& nested_exception)
    {
        print_exceptions(nested_exception, level + 1);
    }
    catch (...) {}
}

}  // namespace Tools
