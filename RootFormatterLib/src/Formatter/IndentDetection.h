#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

#include "Settings/Settings.h"

namespace IndentDetection
{

/// Определённый по тексту стиль отступа: символ и размер.
struct DetectedIndent
{
    IndentStyle style = IndentStyle::Spaces;
    std::size_t size  = Settings::DEFAULT_INDENT_SIZE;
};

/// Определяет наиболее частый символ отступа по непустым строкам и размер
/// по наиболее частому шагу роста отступа (иначе — НОД ширин). Смешанные
/// отступы ("\t  ") не учитываются. Возвращает nullopt, если однозначного
/// чистого отступа в тексте нет.
[[nodiscard]]
std::optional<DetectedIndent> Detect(std::string_view source_code);

}  // namespace IndentDetection

