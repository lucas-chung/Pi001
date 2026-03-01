cmake_minimum_required(VERSION 3.10)
project(car_v2 LANGUAGES CXX)

message(STATUS "Top CMakeLists loaded from: ${CMAKE_CURRENT_LIST_DIR}")
message(STATUS "About to add subdir pc_server at: ${CMAKE_CURRENT_LIST_DIR}/pc_server")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(pc_server)
add_subdirectory(pi_client)