add_executable(RootFormatterTests
    src/FormatterTests.cpp
    src/FileReaderTests.cpp
    src/SettingsTests.cpp
    src/CliTests.cpp
    src/CliIntegrationTests.cpp
)

target_include_directories(RootFormatterTests PUBLIC
    src
)

target_compile_definitions(RootFormatterTests PRIVATE
    ROOTFORMATTER_EXE_PATH="$<TARGET_FILE:RootFormatter>"
)

add_dependencies(RootFormatterTests RootFormatter)

target_link_libraries(RootFormatterTests
    GTest::gtest
    GTest::gtest_main
    RootFormatterLib
)
