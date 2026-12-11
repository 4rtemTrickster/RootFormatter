#pragma once

#include <exception>
#include <string>


namespace Tools
{

void print_exceptions(const std::exception& ex, int level = 0);

}  // namespace Tools
