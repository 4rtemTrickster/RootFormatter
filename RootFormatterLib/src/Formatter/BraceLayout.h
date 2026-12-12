#pragma once

#include <string>

#include "Settings/Settings.h"
#include "TS/Types.h"

namespace BraceLayout
{

/// Результат перестройки скобок: новый текст и признак того, что хотя бы одна
/// правка вставила перевод строки (нужен для детекции отступа в режиме keep).
struct LayoutResult
{
    std::string source_code;
    bool inserted_newline = false;
};

/// Перестраивает расположение скобок многострочных блоков под заданный стиль.
/// Возвращает исходник без изменений, если перестраивать нечего.
[[nodiscard]]
LayoutResult ApplyMultilineStyle(const std::string& source_code, TSNode root, BraceStyle style);

/// Перестраивает однострочные блоки вида header { ... } под заданный стиль.
/// Возвращает исходник без изменений, если перестраивать нечего.
[[nodiscard]]
LayoutResult ApplySingleLineStyle(const std::string& source_code, TSNode root, BraceStyle style);

}  // namespace BraceLayout
