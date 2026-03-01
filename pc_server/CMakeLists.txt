project(pc_server LANGUAGES CXX)

find_package(OpenCV REQUIRED)

add_executable(pc_server
  main.cpp
  net.cpp
  decision.cpp
)

target_include_directories(pc_server PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(pc_server PRIVATE ${OpenCV_LIBS} pthread)