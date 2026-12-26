add_executable(RootFormatterTests
    src/Formatter/Core/BasicIndentTests.cpp
    src/Formatter/Core/ControlFlowIndentTests.cpp
    src/Formatter/Core/ContinuationIndentTests.cpp
    src/Formatter/Core/PreprocessorIndentTests.cpp
    src/Formatter/Core/CommentAndLiteralTests.cpp
    src/Formatter/Core/WhitespaceAndLineEndingTests.cpp

    src/Formatter/Braces/BraceStyleAllmanTests.cpp
    src/Formatter/Braces/BraceStyleAttachTests.cpp
    src/Formatter/Braces/BraceStyleSingleLineTests.cpp
    src/Formatter/Braces/BraceStyleInteractionTests.cpp

    src/Formatter/Indent/IndentStyleTests.cpp
    src/Formatter/Indent/IndentKeepTests.cpp
    src/Formatter/Indent/IndentNormalizeTests.cpp
    src/Formatter/Indent/IndentNamespaceTests.cpp

    src/Formatter/FormatterLineEndingTests.cpp
    src/Formatter/FormatterEndOfFileTests.cpp
    src/Formatter/FormatterSettingsTests.cpp
    src/Formatter/FormatterIdempotencyTests.cpp
    src/Formatter/FormatterRobustnessTests.cpp
    src/Formatter/FormatterLargeInputTests.cpp
    src/Formatter/FormatterIdentityTests.cpp

    src/Formatter/BlankLines/BlankLinesMaxTests.cpp
    src/Formatter/BlankLines/BlankLinesBracesTests.cpp
    src/Formatter/BlankLines/BlankLinesCountsTests.cpp
    src/Formatter/BlankLines/BlankLinesPartialSettingsTests.cpp
    src/Formatter/BlankLines/BlankLinesRobustnessTests.cpp

    src/Formatter/Spacing/SpacingOperatorTests.cpp
    src/Formatter/Spacing/SpacingCommaTests.cpp
    src/Formatter/Spacing/SpacingKeywordParenTests.cpp
    src/Formatter/Spacing/SpacingParenthesesTests.cpp
    src/Formatter/Spacing/SpacingBracesTests.cpp
    src/Formatter/Spacing/SpacingAngleBracketsTests.cpp
    src/Formatter/Spacing/SpacingTypeModifiersTests.cpp
    src/Formatter/Spacing/SpacingPreservationTests.cpp
    src/Formatter/Spacing/SpacingRobustnessTests.cpp

    src/TestEnvironment.cpp
    src/FileReaderTests.cpp
    src/FileWriterTests.cpp

    src/Settings/SettingsParseTests.cpp
    src/Settings/SettingsFileTests.cpp
    src/Settings/SettingsAccessorTests.cpp

    src/SpanSetTests.cpp
    src/TextEditsTests.cpp
    src/IndentDetectionTests.cpp
    src/CliTests.cpp
)

target_include_directories(RootFormatterTests PUBLIC
    src
    ${PROJECT_SOURCE_DIR}/TestSupport
)

# The repository root path is needed by tests that read shipped files
# (e.g. config/format.example.yaml). The CMake path is converted to forward slashes
# so that Windows backslashes do not become escape sequences in the literal.
file(TO_CMAKE_PATH "${PROJECT_SOURCE_DIR}" ROOTFORMATTER_SOURCE_DIR_FOR_TEST)
target_compile_definitions(RootFormatterTests PRIVATE
    ROOTFORMATTER_SOURCE_DIR="${ROOTFORMATTER_SOURCE_DIR_FOR_TEST}"
)

target_link_libraries(RootFormatterTests
    GTest::gtest
    GTest::gtest_main
    RootFormatterLib
)

rootformatter_deploy_runtime_dependencies(RootFormatterTests tree-sitter-cpp)
