include_guard()

# vcpkg's applocal deployment only copies DLLs from vcpkg_installed, so shared
# libraries built from source (FetchContent) must be deployed explicitly next
# to every executable that links them.
function(rootformatter_deploy_runtime_dependencies target)
    get_target_property(target_type ${target} TYPE)
    if(NOT target_type STREQUAL "EXECUTABLE")
        return()
    endif()

    foreach(dependency ${ARGN})
        get_target_property(dependency_type ${dependency} TYPE)
        if(dependency_type STREQUAL "SHARED_LIBRARY")
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:${dependency}>
                    $<TARGET_FILE_DIR:${target}>
                COMMENT "Deploying ${dependency} next to ${target}"
                VERBATIM
            )
        endif()
    endforeach()
endfunction()
