#pragma once

#include <string>

#include "Settings/Settings.h"
#include "TS/Types.h"

namespace BraceLayout
{

/// Перестраивает расположение скобок многострочных блоков под заданный стиль.
/// Возвращает исходник без изменений, если перестраивать нечего.
[[nodiscard]]
std::string ApplyMultilineStyle(const std::string& source_code, TSNode root, BraceStyle style);

/// Перестраивает однострочные блоки вида header { ... } под заданный стиль.
/// Возвращает исходник без изменений, если перестраивать нечего.
[[nodiscard]]
std::string ApplySingleLineStyle(const std::string& source_code, TSNode root, BraceStyle style);

}  // namespace BraceLayout
