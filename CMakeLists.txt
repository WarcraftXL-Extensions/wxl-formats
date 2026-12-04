# SPDX-License-Identifier: GPL-3.0-or-later
# wxl-formats: readers of the files newer clients ship, shared by the format extensions (static library).

cmake_minimum_required(VERSION 3.20)
project(wxl-formats VERSION 0.1.0 LANGUAGES CXX)

find_package(WarcraftXL 1.2 CONFIG REQUIRED)

add_library(wxl-formats STATIC src/FileDataIds.cpp)
add_library(wxl::formats ALIAS wxl-formats)
set_target_properties(wxl-formats PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_compile_features(wxl-formats PUBLIC cxx_std_20)
set_target_properties(wxl-formats PROPERTIES EXPORT_NAME formats)
target_include_directories(wxl-formats PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>" "$<INSTALL_INTERFACE:include>")

# The corpus harness: tests that walk a folder of real files (never part of an extension).
add_library(wxl-formats-corpus STATIC corpus/Corpus.cpp)
add_library(wxl::formats-corpus ALIAS wxl-formats-corpus)
set_target_properties(wxl-formats-corpus PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_include_directories(wxl-formats-corpus PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>" "$<INSTALL_INTERFACE:.>")
target_link_libraries(wxl-formats-corpus PUBLIC wxl-formats)
set_target_properties(wxl-formats-corpus PROPERTIES EXPORT_NAME formats-corpus)

include(GNUInstallDirs)
install(TARGETS wxl-formats wxl-formats-corpus EXPORT wxl-formats ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
install(FILES corpus/Corpus.hpp DESTINATION corpus)
install(EXPORT wxl-formats NAMESPACE wxl:: FILE wxl-formatsTargets.cmake DESTINATION lib/cmake/wxl-formats)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/wxl-formatsConfig.cmake"
     "include(\"\${CMAKE_CURRENT_LIST_DIR}/wxl-formatsTargets.cmake\")\n")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/wxl-formatsConfig.cmake" DESTINATION lib/cmake/wxl-formats)

enable_testing()
add_subdirectory(tests)
