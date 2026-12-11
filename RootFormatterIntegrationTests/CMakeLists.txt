add_executable(RootFormatterIntegrationTests
    src/CliIntegrationTests.cpp
)

target_include_directories(RootFormatterIntegrationTests PRIVATE
    src
    ${PROJECT_SOURCE_DIR}/TestSupport
)

target_compile_definitions(RootFormatterIntegrationTests PRIVATE
    ROOTFORMATTER_EXE_PATH="$<TARGET_FILE:RootFormatter>"
)

add_dependencies(RootFormatterIntegrationTests RootFormatter)

target_link_libraries(RootFormatterIntegrationTests
    GTest::gtest
    GTest::gtest_main
)
