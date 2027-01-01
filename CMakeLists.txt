cmake_minimum_required(VERSION 3.20)
project(engine_2d C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# CI / コマンドラインから -DHAJIMU_INCLUDE_DIR=... で上書き可能
if(NOT HAJIMU_INCLUDE_DIR)
    if(EXISTS "${CMAKE_SOURCE_DIR}/../../jp/include/hajimu_plugin.h")
        set(HAJIMU_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/../../jp/include")
    elseif(EXISTS "/usr/local/include/hajimu/hajimu_plugin.h")
        set(HAJIMU_INCLUDE_DIR "/usr/local/include/hajimu")
    else()
        set(HAJIMU_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/include")
    endif()
endif()
message(STATUS "HAJIMU_INCLUDE_DIR = ${HAJIMU_INCLUDE_DIR}")

add_library(engine_2d SHARED
    src/eng_phys.c
    src/eng_map.c
    src/eng_sketch.c
    src/plugin.c
)

target_include_directories(engine_2d PRIVATE
    ${HAJIMU_INCLUDE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

if(UNIX AND NOT APPLE)
    target_link_libraries(engine_2d PRIVATE m)
endif()

set_target_properties(engine_2d PROPERTIES
    OUTPUT_NAME "engine_2d"
    SUFFIX ".hjp"
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_tilemap tests/test_tilemap.c src/eng_map.c src/eng_phys.c)
    target_include_directories(test_tilemap PRIVATE include vendor)
    if(UNIX AND NOT APPLE)
        target_link_libraries(test_tilemap PRIVATE m dl pthread)
    endif()
    add_test(NAME test_tilemap COMMAND test_tilemap "${CMAKE_CURRENT_BINARY_DIR}/test-map.csv")
    add_executable(test_sketch tests/test_sketch.c src/eng_sketch.c)
    target_include_directories(test_sketch PRIVATE include)
    if(UNIX AND NOT APPLE)
        target_link_libraries(test_sketch PRIVATE m)
    endif()
    add_test(NAME test_sketch COMMAND test_sketch)
endif()
