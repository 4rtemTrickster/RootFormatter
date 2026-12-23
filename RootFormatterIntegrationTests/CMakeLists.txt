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

# The runtime deployment check only applies when the dependency is a shared library.
get_target_property(TREE_SITTER_CPP_TYPE tree-sitter-cpp TYPE)
if(TREE_SITTER_CPP_TYPE STREQUAL "SHARED_LIBRARY")
    target_compile_definitions(RootFormatterIntegrationTests PRIVATE
        ROOTFORMATTER_RUNTIME_DEPENDENCY="$<TARGET_FILE_NAME:tree-sitter-cpp>"
    )
endif()

add_dependencies(RootFormatterIntegrationTests RootFormatter)

target_link_libraries(RootFormatterIntegrationTests
    GTest::gtest
    GTest::gtest_main
)
