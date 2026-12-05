#pragma once


#include <string>

#include "TS/Types.h"
#include "tree_sitter/api.h"

class Formatter final
{
public:
    std::string format(const std::string& source_code);
    
    Formatter();

private:

    TS::ParserPtr m_parser;

};
