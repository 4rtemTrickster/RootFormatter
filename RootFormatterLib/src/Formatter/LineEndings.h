#pragma once

#include <string_view>

#include "Settings/Settings.h"

namespace LineEndings
{

enum class LineEnding
{
    Lf,
    Crlf,
};

/// Сводка окончаний строк исходного текста.
struct DetectedEndings
{
    /// Наиболее частое окончание; при ничьей — LF.
    LineEnding dominant = LineEnding::Lf;
    bool has_crlf = false;
    /// Одиночный LF (не вторая половина CRLF).
    bool has_lf = false;
};

/// Считает окончания строк по исходному тексту.
[[nodiscard]]
DetectedEndings Detect(std::string_view source_code);

/// Терминатор строки по настройке и сводке исходника.
/// keep: строка сохраняет своё окончание; если файл однородный, его стиль
/// сохраняется целиком, включая строки, вставленные форматированием.
[[nodiscard]]
std::string_view Terminator(std::string_view line, const DetectedEndings& detected, LineEndingStyle style);

/// Окончание, которое строка имела в тексте ("\r\n", если оканчивалась на CR).
[[nodiscard]]
std::string_view OwnTerminator(std::string_view line);

/// Заменяет завершающий LF каждой строки текста на terminator.
/// Содержимое строк не трогается: '\n' в нём может быть только окончанием
/// строки, потому что форматирование идёт построчно.
[[nodiscard]]
std::string Apply(std::string text, std::string_view terminator);

}  // namespace LineEndings
