project(pi_client LANGUAGES CXX)

find_package(OpenCV REQUIRED)

add_executable(pi_client
  main.cpp
  watchdog.cpp
  pid.cpp
  gpio_stub.cpp
  ../pc_server/net.cpp
)

target_include_directories(pi_client PRIVATE ${OpenCV_INCLUDE_DIRS} .. ../pc_server)
target_link_libraries(pi_client PRIVATE ${OpenCV_LIBS} pthread)