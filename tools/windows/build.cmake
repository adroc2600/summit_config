cmake_minimum_required(VERSION 3.22)
include("${CMAKE_CURRENT_LIST_DIR}/visual-studio.cmake")
get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(installed "")
if(NOT action MATCHES "^(setup|build|test)$")
    message(FATAL_ERROR "Use Setup.cmd, Build.cmd or Test.cmd with an optional Visual Studio year.")
endif()

if(year STREQUAL "" AND NOT "$ENV{VisualStudioVersion}" MATCHES "^(17|18)([.]|$)")
    set(vswhere "$ENV{ProgramFiles\(x86\)}/Microsoft Visual Studio/Installer/vswhere.exe")
    if(EXISTS "${vswhere}")
        execute_process(COMMAND "${vswhere}" -products *
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64
            -property installationVersion OUTPUT_VARIABLE installed
            OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    endif()
endif()
summit_select_vs("${year}" "$ENV{VisualStudioVersion}" "${installed}" "${CMAKE_VERSION}")
message(STATUS "Summit Studio x64 with ${generator} in ${build_dir}")
include("${CMAKE_CURRENT_LIST_DIR}/setup.cmake")

function(run)
    execute_process(COMMAND ${ARGV} WORKING_DIRECTORY "${root}" COMMAND_ERROR_IS_FATAL ANY)
endfunction()

run("${CMAKE_COMMAND}" -S . -B "${build_dir}" -G "${generator}" -A x64
    -DSUMMIT_DESKTOP=ON -DBUILD_TESTING=ON)
if(action STREQUAL "setup")
    return()
endif()
run("${CMAKE_COMMAND}" --build "${build_dir}" --config Release --parallel 4)
if(action STREQUAL "test")
    run("${CMAKE_CTEST_COMMAND}" --test-dir "${build_dir}" -C Release --output-on-failure --no-tests=error)
endif()
run("${CMAKE_COMMAND}" --install "${build_dir}" --config Release --prefix dist/Windows-x64 --component Summit)
run("${CMAKE_COMMAND}" -E chdir dist "${CMAKE_COMMAND}" -E tar cf "Summit Studio Windows x64.zip" --format=zip Windows-x64)
message(STATUS "Built dist/Windows-x64/Summit Studio.exe")
