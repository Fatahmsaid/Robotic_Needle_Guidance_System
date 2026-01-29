cmake_minimum_required(VERSION 3.5)
project(char_device)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

add_executable(gpio_counter_reel_node_nv src/gpio_counter_reel_node_nv.cpp)
ament_target_dependencies(gpio_counter_reel_node_nv rclcpp std_msgs)


install(TARGETS
  gpio_counter_reel_node_nv
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()

