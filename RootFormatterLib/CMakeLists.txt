
add_library(RootFormatterLib STATIC
    src/Logger/Logger.h
    src/Logger/Logger.cpp

    src/FileReader/FileReader.cpp
    src/FileReader/FileReader.h

    src/FileWriter/FileWriter.cpp
    src/FileWriter/FileWriter.h

    src/TS/Types.h
    src/TS/SpanSet.h
    src/TS/NodeUtils.h
    src/TS/NodeUtils.cpp

    src/Tools/Tools.h
    src/Tools/Tools.cpp

    src/Formatter/Formatter.h
    src/Formatter/Formatter.cpp
    src/Formatter/BraceLayout.h
    src/Formatter/BraceLayout.cpp
    src/Formatter/TextEdits.h
    src/Formatter/TextEdits.cpp
    src/Formatter/Spacing.h
    src/Formatter/Spacing.cpp
    src/Formatter/IndentDetection.h
    src/Formatter/IndentDetection.cpp
    src/Formatter/LineEndings.h
    src/Formatter/LineEndings.cpp
    src/Formatter/EndOfFile.h
    src/Formatter/EndOfFile.cpp

    src/Settings/Settings.h
    src/Settings/Settings.cpp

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
