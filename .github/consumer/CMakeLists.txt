# A project that uses GenEx the way spp does: an installed
# Release package, found with find_package, whose modules are
# compiled again here with this project's flags. Built and run
# by _build.yaml.

cmake_minimum_required(VERSION 4.5.0)
project(GenExConsumer LANGUAGES CXX)
set(CMAKE_CXX_MODULE_STD ON)

find_package(GenEx CONFIG REQUIRED)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE GenEx::GenEx)

target_compile_features(
  consumer
  PRIVATE $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:cxx_std_26>)

target_compile_options(
  consumer
  PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/std:c++latest>)

# An imported target does not pick up the runtime library its
# modules have to be compiled for.
if (MSVC)
  set_property(
    TARGET GenEx::GenEx
    PROPERTY MSVC_RUNTIME_LIBRARY "${CMAKE_MSVC_RUNTIME_LIBRARY}")
endif ()
