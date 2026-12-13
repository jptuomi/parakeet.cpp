cmake_minimum_required(VERSION 3.5) # for add_link_options and implicit target directories.
project("parakeet.cpp" C CXX)
include(CheckIncludeFileCXX)

### parakeet.cpp version
set(PARAKEET_VERSION_MAJOR 1)
set(PARAKEET_VERSION_MINOR 9)
set(PARAKEET_VERSION_PATCH 6)
set(PARAKEET_VERSION_BASE "${PARAKEET_VERSION_MAJOR}.${PARAKEET_VERSION_MINOR}.${PARAKEET_VERSION_PATCH}")

# whether this is a development/nightly build
# set this to OFF when making a release from a release tag (vX.Y.Z)
# ref: https://github.com/ggml-org/ggml/discussions/1579
option(PARAKEET_BUILD_IS_DEV "parakeet: dev build" ON)

if (PARAKEET_BUILD_IS_DEV)
    set(PARAKEET_VERSION "${PARAKEET_VERSION_BASE}-dev")
else()
    # TODO: check that the current commit is tagged correctly according to the version specified above
    set(PARAKEET_VERSION "${PARAKEET_VERSION_BASE}")
endif()

message(STATUS "parakeet.cpp version: ${PARAKEET_VERSION}")

#set(CMAKE_WARN_DEPRECATED YES)
set(CMAKE_WARN_UNUSED_CLI YES)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT XCODE AND NOT MSVC AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# Add path to modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(PARAKEET_STANDALONE ON)

    include(git-vars)
else()
    set(PARAKEET_STANDALONE OFF)
endif()

if (EMSCRIPTEN)
    set(BUILD_SHARED_LIBS_DEFAULT OFF)

    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)

    # TODO: without these, we get the following error:
    #       wasm-ld: error: --shared-memory is disallowed by parakeet.cpp.o because it was not compiled with 'atomics' or 'bulk-memory' features.
    set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS}   -pthread")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s TOTAL_STACK=5242880")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -s TOTAL_STACK=5242880")

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-deprecated")
else()
    if (MINGW)
        set(BUILD_SHARED_LIBS_DEFAULT OFF)
    else()
        set(BUILD_SHARED_LIBS_DEFAULT ON)
    endif()
endif()

option(BUILD_SHARED_LIBS "build shared libraries" ${BUILD_SHARED_LIBS_DEFAULT})

#
# option list
#

# debug
option(PARAKEET_ALL_WARNINGS           "parakeet: enable all compiler warnings"                   ON)
option(PARAKEET_ALL_WARNINGS_3RD_PARTY "parakeet: enable all compiler warnings in 3rd party libs" OFF)

# build
option(PARAKEET_FATAL_WARNINGS   "parakeet: enable -Werror flag"                    OFF)
option(PARAKEET_USE_SYSTEM_GGML  "parakeet: use system-installed GGML library"      OFF)

# sanitizers
option(PARAKEET_SANITIZE_THREAD    "parakeet: enable thread sanitizer"    OFF)
option(PARAKEET_SANITIZE_ADDRESS   "parakeet: enable address sanitizer"   OFF)
option(PARAKEET_SANITIZE_UNDEFINED "parakeet: enable undefined sanitizer" OFF)

# extra artifacts
option(PARAKEET_BUILD_TESTS    "parakeet: build tests"          ${PARAKEET_STANDALONE})
option(PARAKEET_BUILD_EXAMPLES "parakeet: build examples"       ${PARAKEET_STANDALONE})

# 3rd party libs
if (CMAKE_SYSTEM_NAME MATCHES "Linux")
    option(PARAKEET_COMMON_FFMPEG "parakeet: examples link with ffmpeg libs in order to decode more audio formats" OFF)
endif()

# Required for relocatable CMake package
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/build-info.cmake)

# override ggml options
set(GGML_SANITIZE_THREAD    ${PARAKEET_SANITIZE_THREAD})
set(GGML_SANITIZE_ADDRESS   ${PARAKEET_SANITIZE_ADDRESS})
set(GGML_SANITIZE_UNDEFINED ${PARAKEET_SANITIZE_UNDEFINED})
set(GGML_ALL_WARNINGS       ${PARAKEET_ALL_WARNINGS})
set(GGML_FATAL_WARNINGS     ${PARAKEET_FATAL_WARNINGS})

if (GGML_CUDA AND NOT MSVC)
    #GGML_CUDA enabled, add the necessary compile options -Wno-deprecated-gpu-targets
    add_compile_options(-Wno-deprecated-gpu-targets)
endif()

#
# build the library
#

if (NOT TARGET ggml)
    if (PARAKEET_USE_SYSTEM_GGML)
        find_package(ggml REQUIRED)
        if (NOT ggml_FOUND)
            message(FATAL_ERROR "System-installed GGML library not found.")
        endif()
        add_library(ggml ALIAS ggml::ggml)
    else()
        add_subdirectory(ggml)
        if(WIN32)
            # The following adds a _DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR macro and is a workaround for
            # the Windows C++ standard library which does not support constexpr mutexes.
            # From the release notes://github.com/microsoft/STL/wiki/Changelog
            #  Disable constexpr mutex constructor on Windows
            #  Fixed mutex's constructor to be constexpr. #3824 #4000 #4339
            #  Note: Programs that aren't following the documented restrictions on binary compatibility may encounter
            #  null dereferences in mutex machinery. You must follow this rule:
            #  When you mix binaries built by different supported versions of the toolset, the Redistributable version
            #  must be at least as new as the latest toolset used by any app component.
            #  You can define _DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR as an escape hatch.
            #
            # Specifically to parakeet.cpp this would cause a crash when using the Java bindings.
            # resulting in a Invalid memory access error.
            target_compile_definitions(ggml-base PRIVATE _DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR)
        endif()
    endif()
    # ... otherwise assume ggml is added by a parent CMakeLists.txt
endif()
add_subdirectory(src)

#
# install
#

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if (NOT DEFINED PARAKEET_BUILD_NUMBER)
    set(PARAKEET_BUILD_NUMBER        ${BUILD_NUMBER})
endif()
if (NOT DEFINED PARAKEET_BUILD_COMMIT)
    set(PARAKEET_BUILD_COMMIT        ${BUILD_COMMIT})
endif()

set_target_properties(parakeet PROPERTIES PUBLIC_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/include/parakeet.h;${CMAKE_CURRENT_SOURCE_DIR}/include/parakeet-vad.h")
install(TARGETS parakeet LIBRARY PUBLIC_HEADER)

target_compile_definitions(parakeet PRIVATE
    PARAKEET_VERSION="${PARAKEET_VERSION}"
)

set(PARAKEET_INCLUDE_INSTALL_DIR ${CMAKE_INSTALL_INCLUDEDIR} CACHE PATH "Location of header  files")
set(PARAKEET_LIB_INSTALL_DIR     ${CMAKE_INSTALL_LIBDIR}     CACHE PATH "Location of library files")
set(PARAKEET_BIN_INSTALL_DIR     ${CMAKE_INSTALL_BINDIR}     CACHE PATH "Location of binary  files")

configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/parakeet-config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/parakeet-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/parakeet
    PATH_VARS
    PARAKEET_INCLUDE_INSTALL_DIR
    PARAKEET_LIB_INSTALL_DIR
    PARAKEET_BIN_INSTALL_DIR)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/parakeet-config-version.cmake
    VERSION ${PARAKEET_VERSION}
    COMPATIBILITY SameMajorVersion)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/parakeet-config.cmake
              ${CMAKE_CURRENT_BINARY_DIR}/parakeet-config-version.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/parakeet)

configure_file(cmake/parakeet.pc.in
        "${CMAKE_CURRENT_BINARY_DIR}/parakeet.pc"
        @ONLY)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/parakeet.pc"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)

#
# programs, examples and tests
#

if (PARAKEET_BUILD_TESTS AND NOT CMAKE_JS_VERSION)
    include(CTest)
    add_subdirectory(tests)
endif ()

if (PARAKEET_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if (MSVC)
    set(MSVC_WARNING_FLAGS
        /wd4101  # Unreferenced local variable
        /wd4005  # Macro redefinition
        /wd4065  # switch statement contains 'default' but no 'case' labels
        /wd4267  # Conversion from 'size_t' to a smaller type, possible loss of data
        /wd4244  # Conversion from one type to another type, possible loss of ata
        /wd4805  # Unsafe mix of type
        /wd4305  # Truncation from 'type1' to 'type2' (often double to float)
        /wd4996  # Function or variable may be unsafe/deprecated
    )
    function(disable_msvc_warnings target_name)
        if(TARGET ${target_name})
            target_compile_options(${target_name} PRIVATE ${MSVC_WARNING_FLAGS})
        endif()
    endfunction()

    if (PARAKEET_BUILD_EXAMPLES)
        disable_msvc_warnings(parakeet)
        disable_msvc_warnings(common)
        disable_msvc_warnings(parakeet-vad-speech-segments)
    endif()
endif()
