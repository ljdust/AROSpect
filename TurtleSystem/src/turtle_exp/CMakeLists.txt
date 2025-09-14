cmake_minimum_required(VERSION 3.8)
project(turtle_exp)

# Default to C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

# Warnings
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(turtlesim REQUIRED)

# Declare executables
add_executable(spawner_node src/spawner_node.cpp)
ament_target_dependencies(spawner_node rclcpp std_msgs turtlesim)

add_executable(target_generator_node src/target_generator_node.cpp)
ament_target_dependencies(target_generator_node rclcpp std_msgs geometry_msgs turtlesim)

add_executable(path_planner_node src/path_planner_node.cpp)
ament_target_dependencies(path_planner_node rclcpp std_msgs geometry_msgs turtlesim)

add_executable(collision_monitor_node src/collision_monitor_node.cpp)
ament_target_dependencies(collision_monitor_node rclcpp std_msgs geometry_msgs turtlesim)

add_executable(controller_node src/controller_node.cpp)
ament_target_dependencies(controller_node rclcpp std_msgs geometry_msgs)

add_executable(logger_node src/logger_node.cpp)
ament_target_dependencies(logger_node rclcpp std_msgs geometry_msgs turtlesim)

# Install executables
install(TARGETS
  spawner_node
  target_generator_node
  path_planner_node
  collision_monitor_node
  controller_node
  logger_node
  DESTINATION lib/${PROJECT_NAME})

# Install launch files if you have them
install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch
)

ament_package()
