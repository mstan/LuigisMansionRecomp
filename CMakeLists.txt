cmake_minimum_required(VERSION 3.25)
project(NativeTitle LANGUAGES C CXX)
include("${CMAKE_CURRENT_SOURCE_DIR}/gcnllr/cmake/Title.cmake")
gcnllr_add_title("${CMAKE_CURRENT_SOURCE_DIR}")
