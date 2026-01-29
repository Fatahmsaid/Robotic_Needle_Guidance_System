cmake_minimum_required(VERSION 3.8)
project(moteur)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)




add_executable(commande_moteur_camera src/commande_moteur_camera.cpp)
add_executable(commande_moteur_boussole_1s src/commande_moteur_boussole_1s.cpp)
add_executable(commande_moteur_boussole_2s src/commande_moteur_boussole_2s.cpp)
add_executable(commande_moteur_boussole_pulsion src/commande_moteur_boussole_pulsion.cpp)




ament_target_dependencies(commande_moteur_camera rclcpp std_msgs)
ament_target_dependencies(commande_moteur_boussole_1s rclcpp std_msgs)
ament_target_dependencies(commande_moteur_boussole_2s rclcpp std_msgs)
ament_target_dependencies(commande_moteur_boussole_pulsion rclcpp std_msgs)




install(TARGETS
  commande_moteur_camera
  commande_moteur_boussole_1s
  commande_moteur_boussole_2s
  commande_moteur_boussole_pulsion
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
