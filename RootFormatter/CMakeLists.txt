add_executable(RootFormatter
    src/main.cpp
)

target_include_directories(RootFormatter PUBLIC
    src
)

target_link_libraries(RootFormatter PUBLIC
    RootFormatterLib
)

target_compile_definitions(RootFormatter PRIVATE
    ROOTFORMATTER_VERSION="${PROJECT_VERSION}"
)

rootformatter_deploy_runtime_dependencies(RootFormatter tree-sitter-cpp)
