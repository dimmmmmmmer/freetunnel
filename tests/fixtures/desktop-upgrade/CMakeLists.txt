# Compile a separate process with the previous release's implementation,
# headers and split lists. Never mix both AppSettings definitions in one binary.
get_filename_component(old "${FT_PREVIOUS_SOURCE}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../..")
file(STRINGS "${old}/CMakeLists.txt" version_line REGEX "^project\\(FreeTunnel VERSION ")
if(NOT FT_PREVIOUS_VERSION OR NOT version_line STREQUAL "project(FreeTunnel VERSION ${FT_PREVIOUS_VERSION} LANGUAGES CXX)")
    message(FATAL_ERROR "Previous desktop checkout does not match v${FT_PREVIOUS_VERSION}")
endif()
include("${old}/cmake/SharedData.cmake")
add_executable(previous_settings_writer main.cpp
    "${old}/src/core/AppSettings.cpp" "${old}/src/core/BypassRules.cpp")
target_include_directories(previous_settings_writer BEFORE PRIVATE
    "${old}/include" "${old}/include/core" "${CMAKE_CURRENT_BINARY_DIR}/ft_shared_data")
target_link_libraries(previous_settings_writer PRIVATE Qt6::Core Qt6::Network)
