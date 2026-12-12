#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace TextEdits
{

/// Замена диапазона [start, end) исходника на text.
struct Edit
{
    std::size_t start = 0;
    std::size_t end   = 0;
    std::string text;
};

/// Применяет непересекающиеся правки за один прямой проход по исходнику.
/// Правки сортируются по началу; при совпадении начала сохраняется порядок.
[[nodiscard]]
std::string Apply(const std::string& source, std::vector<Edit> edits);

/// true, если хотя бы одна правка вставляет перевод строки.
[[nodiscard]]
bool InsertsNewline(const std::vector<Edit>& edits);

}  // namespace TextEdits
