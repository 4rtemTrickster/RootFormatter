add_executable(RootFormatterTests
    src/TestEnvironment.cpp
    src/Formatter/FormatterTests.cpp
    src/Formatter/FormatterBraceStyleTests.cpp
    src/Formatter/FormatterSpacingTests.cpp
    src/Formatter/FormatterIndentTests.cpp
    src/Formatter/FormatterLineEndingTests.cpp
    src/Formatter/FormatterSettingsTests.cpp
    src/Formatter/FormatterIdempotencyTests.cpp
    src/Formatter/FormatterRobustnessTests.cpp
    src/Formatter/FormatterLargeInputTests.cpp
    src/FileReaderTests.cpp
    src/SettingsTests.cpp
    src/SpanSetTests.cpp
    src/TextEditsTests.cpp
    src/CliTests.cpp
)

target_include_directories(RootFormatterTests PUBLIC
    src
    ${PROJECT_SOURCE_DIR}/TestSupport
)

target_link_libraries(RootFormatterTests
    GTest::gtest
    GTest::gtest_main
    RootFormatterLib
)
