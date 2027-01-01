# A checkout can contain a dist executable from a previous pull. Check the
# inputs that affect the app before deciding to reuse that executable.
function(summit_needs_build root executable result)
    set(stale TRUE)
    if(EXISTS "${executable}")
        set(stale FALSE)
        file(GLOB_RECURSE sources LIST_DIRECTORIES FALSE
            "${root}/src/*.h" "${root}/src/*.cpp" "${root}/research/*.csv"
            "${root}/research/*.json" "${root}/tools/*.py"
            "${root}/tools/windows/*.cmake" "${root}/tools/windows/*.manifest"
            "${root}/tools/windows/*.rc" "${root}/tests/*.h")
        list(APPEND sources "${root}/CMakeLists.txt")
        foreach(source IN LISTS sources)
            if("${source}" IS_NEWER_THAN "${executable}")
                set(stale TRUE)
                break()
            endif()
        endforeach()
    endif()
    set("${result}" "${stale}" PARENT_SCOPE)
endfunction()

# Prefer an explicit year, then the active Developer Command Prompt, then
# the newest installed x64 C++ toolchain supported by this CMake.
function(summit_select_vs requested prompt installed cmake_version)
    set(year "${requested}")
    if(year STREQUAL "")
        if(prompt MATCHES "^18([.]|$)")
            set(year 2026)
        elseif(prompt MATCHES "^17([.]|$)")
            set(year 2022)
        elseif(installed MATCHES "(^|[\r\n])18[.]" AND NOT cmake_version VERSION_LESS 4.2)
            set(year 2026)
        elseif(installed MATCHES "(^|[\r\n])17[.]")
            set(year 2022)
        elseif(installed MATCHES "(^|[\r\n])18[.]")
            set(year 2026) # Report the required upgrade below.
        else()
            message(FATAL_ERROR "No VS 2026 or 2022 x64 C++ tools detected. Install Desktop development with C++ or run from the matching Developer Command Prompt.")
        endif()
    endif()

    if(year STREQUAL "2026")
        if(cmake_version VERSION_LESS 4.2)
            message(FATAL_ERROR "Visual Studio 2026 requires CMake 4.2 or newer. Found ${cmake_version}. Run 'where cmake' to check your PATH.")
        endif()
        set(generator "Visual Studio 18 2026" PARENT_SCOPE)
        set(build_dir "build-win11-vs2026" PARENT_SCOPE)
    elseif(year STREQUAL "2022")
        set(generator "Visual Studio 17 2022" PARENT_SCOPE)
        set(build_dir "build-win11" PARENT_SCOPE)
    else()
        message(FATAL_ERROR "Expected a Visual Studio year of 2026 or 2022, got '${year}'.")
    endif()
endfunction()
