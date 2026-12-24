
add_library(RootFormatterLib STATIC
    src/Logger/Logger.h
    src/Logger/Logger.cpp

    src/FileReader/FileReader.cpp
    src/FileReader/FileReader.h

    src/FileWriter/FileWriter.cpp
    src/FileWriter/FileWriter.h

    src/TS/Types.h
    src/TS/NodeTypes.h
    src/TS/TokenText.h
    src/TS/SpanSet.h
    src/TS/NodeUtils.h
    src/TS/NodeUtils.cpp

    src/Tools/Tools.h
    src/Tools/Tools.cpp

    src/Formatter/Formatter.h
    src/Formatter/Formatter.cpp
    src/Formatter/Indent/IndentSpans.h
    src/Formatter/Indent/IndentSpans.cpp
    src/Formatter/Indent/LineIndent.h
    src/Formatter/Indent/LineIndent.cpp
    src/Formatter/Indent/InsertedLines.h
    src/Formatter/Indent/InsertedLines.cpp
    src/Formatter/Braces/BraceLayout.h
    src/Formatter/Braces/BraceLayout.cpp
    src/Formatter/Braces/BraceText.h
    src/Formatter/Braces/BraceText.cpp
    src/Formatter/Braces/OpenBraceEdits.h
    src/Formatter/Braces/OpenBraceEdits.cpp
    src/Formatter/Braces/BracePairs.h
    src/Formatter/Braces/BracePairs.cpp
    src/Formatter/TextEdits.h
    src/Formatter/TextEdits.cpp
    src/Formatter/Spacing/Spacing.h
    src/Formatter/Spacing/Spacing.cpp
    src/Formatter/Spacing/SpacingCommon.h
    src/Formatter/Spacing/SpacingCommon.cpp
    src/Formatter/Spacing/SkipSpans.h
    src/Formatter/Spacing/SkipSpans.cpp
    src/Formatter/Spacing/CommaSpacing.h
    src/Formatter/Spacing/CommaSpacing.cpp
    src/Formatter/Spacing/OperatorSpacing.h
    src/Formatter/Spacing/OperatorSpacing.cpp
    src/Formatter/Spacing/KeywordParenSpacing.h
    src/Formatter/Spacing/KeywordParenSpacing.cpp
    src/Formatter/Spacing/BracketSpacing.h
    src/Formatter/Spacing/BracketSpacing.cpp
    src/Formatter/Spacing/TypeModifierSpacing.h
    src/Formatter/Spacing/TypeModifierSpacing.cpp
    src/Formatter/IndentDetection.h
    src/Formatter/IndentDetection.cpp
    src/Formatter/LineEndings.h
    src/Formatter/LineEndings.cpp
    src/Formatter/EndOfFile.h
    src/Formatter/EndOfFile.cpp
    src/Formatter/BlankLines/BlankLines.h
    src/Formatter/BlankLines/BlankLines.cpp
    src/Formatter/BlankLines/BlankLineStructure.h
    src/Formatter/BlankLines/BlankLineStructure.cpp

    src/Settings/Settings.h
    src/Settings/Settings.cpp
    src/Settings/SettingsParsing.cpp
    src/Settings/SettingsValueParsing.h
    src/Settings/SettingsValueParsing.cpp

    src/Cli/CommandLine.h
    src/Cli/CommandLine.cpp
)

target_include_directories(RootFormatterLib PUBLIC
    src
)

target_link_libraries(RootFormatterLib PUBLIC
    spdlog::spdlog
    Boost::boost
    Boost::program_options
    unofficial::tree-sitter::tree-sitter
    tree-sitter-cpp
    yaml-cpp::yaml-cpp
)
