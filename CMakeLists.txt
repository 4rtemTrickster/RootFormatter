cmake_minimum_required(VERSION 3.14)

project(RootFormatter
    VERSION 0.1
    LANGUAGES CXX C
)

include(FetchContent)

FetchContent_Declare(
    tree-sitter-cpp
    GIT_REPOSITORY https://github.com/tree-sitter/tree-sitter-cpp
    GIT_TAG v0.23.4
)
FetchContent_MakeAvailable(tree-sitter-cpp)

# When included as a subproject the parent project provides the dependency
# targets; global settings and the test targets stay with the top-level project.
if(CMAKE_PROJECT_NAME STREQUAL RootFormatter)

    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_COMPILE_WARNING_AS_ERROR ON)

    set_property(GLOBAL PROPERTY USE_FOLDERS ON)

    include(CTest)

    find_package(Boost CONFIG REQUIRED COMPONENTS program_options)
    message(STATUS "Boost found: ${Boost_VERSION}")

    find_package(spdlog CONFIG REQUIRED)
    message(STATUS "spdlog found: ${spdlog_VERSION}")

    find_package(unofficial-tree-sitter CONFIG REQUIRED)

    find_package(yaml-cpp CONFIG REQUIRED)
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/RuntimeDependencies.cmake")

add_subdirectory(RootFormatterLib)
add_subdirectory(RootFormatter)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    message(STATUS "GTest found: ${GTest_VERSION}")

    add_subdirectory(RootFormatterTests)
    add_subdirectory(RootFormatterIntegrationTests)
endif()
