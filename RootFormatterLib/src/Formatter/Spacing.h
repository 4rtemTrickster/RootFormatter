#pragma once

#include <string>

#include "Settings/Settings.h"
#include "TS/Types.h"

namespace Spacing
{

/// Нормализует горизонтальные промежутки между токенами по настройкам spacing.
/// Переводы строк не вставляет и не удаляет: строки остаются как были.
[[nodiscard]]
std::string Apply(const std::string& source_code, TSNode root, const Settings& settings);

}  // namespace Spacing
