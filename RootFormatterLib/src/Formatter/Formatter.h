#pragma once


#include <string>

#include "Settings/Settings.h"
#include "TS/Types.h"
#include "tree_sitter/api.h"

class Formatter final
{
public:
    explicit Formatter(Settings settings = {});

    std::string format(const std::string& source_code);

    [[nodiscard]] const Settings& settings() const noexcept;

private:

    const Settings m_settings;
    TS::ParserPtr m_parser;

};
