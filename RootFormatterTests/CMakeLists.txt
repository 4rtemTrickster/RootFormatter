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

# Путь к корню репозитория нужен тестам, которые читают поставляемые файлы
# (например, config/format.example.yaml). CMake-путь приводится к прямым слешам,
# чтобы обратные слеши Windows не стали escape-последовательностями в литерале.
file(TO_CMAKE_PATH "${PROJECT_SOURCE_DIR}" ROOTFORMATTER_SOURCE_DIR_FOR_TEST)
target_compile_definitions(RootFormatterTests PRIVATE
    ROOTFORMATTER_SOURCE_DIR="${ROOTFORMATTER_SOURCE_DIR_FOR_TEST}"
)

target_link_libraries(RootFormatterTests
    GTest::gtest
    GTest::gtest_main
    RootFormatterLib
)
