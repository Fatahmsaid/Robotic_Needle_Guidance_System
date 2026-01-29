cmake_minimum_required(VERSION 3.8)
project(boussole)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()


find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)


include_directories(
  include        
)



add_executable(compass_node
    src/compass/compass_node.cpp
    src/compass/AK09918.cpp
    src/compass/ICM20600.cpp
    src/compass/i2c_linux.cpp
)

add_executable(compass_unsmoth_node
    src/compass/compass_unsmoth_node.cpp
    src/compass/AK09918.cpp
    src/compass/ICM20600.cpp
    src/compass/i2c_linux.cpp
)




ament_target_dependencies(compass_node rclcpp std_msgs)
ament_target_dependencies(compass_unsmoth_node rclcpp std_msgs)



target_link_libraries(compass_node
  m
)

target_link_libraries(compass_unsmoth_node
  m
)

install(TARGETS
  compass_node
  compass_unsmoth_node
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

