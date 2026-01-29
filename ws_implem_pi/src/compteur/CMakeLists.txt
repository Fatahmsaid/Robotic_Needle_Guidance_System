cmake_minimum_required(VERSION 3.8)
project(compteur)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()


find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)




add_executable(affichage_compteur_reel_node
    src/affichage_compteur_reel_node.cpp
)


add_executable(encodeur_reel_node
    src/encodeur_reel_node.cpp
)

add_executable(affichage_compteur_reel_node_v3
    src/affichage_compteur_reel_node_v3.cpp
)



ament_target_dependencies(affichage_compteur_reel_node
    rclcpp
    std_msgs
)



ament_target_dependencies(affichage_compteur_reel_node_v3
    rclcpp
    std_msgs
)


ament_target_dependencies(encodeur_reel_node
    rclcpp
    std_msgs
)






target_link_libraries(affichage_compteur_reel_node gpiod gpiodcxx)
target_link_libraries(affichage_compteur_reel_node_v3 gpiod gpiodcxx)
target_link_libraries(encodeur_reel_node gpiod gpiodcxx)

# Installation des nodes
install(TARGETS
    affichage_compteur_reel_node
    affichage_compteur_reel_node_v3
    encodeur_reel_node
    DESTINATION lib/${PROJECT_NAME}
)

# Package ROS 2
ament_package()

