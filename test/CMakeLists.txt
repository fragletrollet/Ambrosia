cmake_minimum_required(VERSION 3.16)
project(xxl_test CXX)
set(CMAKE_CXX_STANDARD 17)
get_filename_component(ROOT ${CMAKE_CURRENT_LIST_DIR} DIRECTORY)
include(${ROOT}/dsp.cmake)
add_executable(render ${ROOT}/test/render.cc)
target_link_libraries(render xxl_dsp)
add_executable(seq seq.cc)
target_link_libraries(seq xxl_dsp)
add_executable(fuzz fuzz.cc)       # fuzz SEED ROUNDS, best built with -fsanitize=address
target_link_libraries(fuzz xxl_dsp)
add_executable(presets presets.cc ${ROOT}/plugin/library.cc)      # set XXL_PRESETS to an empty folder first
target_link_libraries(presets xxl_dsp)
if(APPLE)
  target_link_libraries(presets "-framework CoreFoundation" "-framework CoreServices")
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")      # it holds the effects itself, see core/zeroed.h
  target_compile_options(presets PRIVATE -fno-lifetime-dse)
endif()
