cmake_minimum_required(VERSION 3.14)
project(fmt_log VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTS    "Build tests"         OFF)
option(BUILD_EXAMPLES "Build examples"      ON)
option(FMT_LOG_BUILD_SHARED "Build fmt_log as a shared library" ${BUILD_SHARED_LIBS})

# When fmt_log is built as SHARED, the vendored fmt (static) must be PIC so it
# can be linked into libfmt_log.so.
if(FMT_LOG_BUILD_SHARED)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

set(FMT_DOC OFF CACHE BOOL "Disable fmt docs" FORCE)
set(FMT_FUZZ OFF CACHE BOOL "Disable fmt fuzz targets" FORCE)
set(FMT_CUDA_TEST OFF CACHE BOOL "Disable fmt CUDA tests" FORCE)
set(FMT_TEST OFF CACHE BOOL "Disable fmt tests" FORCE)

# Ensure fmt's own install rules are emitted; otherwise install(EXPORT
# fmt_logTargets) fails because fmt::fmt is referenced but not in any export.
set(FMT_INSTALL ON CACHE BOOL "Generate fmt install target" FORCE)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/fmt/CMakeLists.txt")
        message(FATAL_ERROR "Vendored fmt sources not found at fmt_log/third_party/fmt")
endif()

add_subdirectory(third_party/fmt)


if(FMT_LOG_BUILD_SHARED)
    set(_fmt_log_lib_type SHARED)
else()
    set(_fmt_log_lib_type STATIC)
endif()

add_library(${PROJECT_NAME} ${_fmt_log_lib_type}
    src/fmt_log.cpp
)
add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

set_target_properties(${PROJECT_NAME} PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
if(FMT_LOG_BUILD_SHARED)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        VERSION   ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
    )
endif()

target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Werror)
# target_link_libraries(${PROJECT_NAME} PRIVATE 
#     -Wl,--no-as-needed
#     pthread
#     -Wl,--as-needed
# )
target_link_libraries(${PROJECT_NAME} PUBLIC fmt::fmt)

target_include_directories(${PROJECT_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# --- Install & Export ---
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS ${PROJECT_NAME}
    EXPORT fmt_logTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT fmt_logTargets
    FILE fmt_logTargets.cmake
    NAMESPACE ${PROJECT_NAME}::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/fmt_logConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/fmt_logConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/fmt_logConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/fmt_logConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/fmt_logConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)
