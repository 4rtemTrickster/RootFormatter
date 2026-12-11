add_executable(RootFormatterTests
    src/TestEnvironment.cpp
    src/FormatterTests.cpp
    src/FileReaderTests.cpp
    src/SettingsTests.cpp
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
