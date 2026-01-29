cmake_minimum_required(VERSION 3.8)
project(camera)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(OpenCV REQUIRED)

add_executable(camera_node src/camera_node.cpp)
add_executable(camera_node_lisse src/camera_node_lisse.cpp)

ament_target_dependencies(camera_node
  rclcpp
  std_msgs
)

ament_target_dependencies(camera_node_lisse
  rclcpp
  std_msgs
)

target_link_libraries(camera_node
  ${OpenCV_LIBS}
)

target_link_libraries(camera_node_lisse
  ${OpenCV_LIBS}
)

install(TARGETS
  camera_node
  camera_node_lisse
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()

