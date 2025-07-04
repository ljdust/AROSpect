cmake_minimum_required(VERSION 3.8)
project(your_package_name)

# Default to C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(builtin_interfaces REQUIRED)
find_package(rosidl_default_generators REQUIRED)


# Message files
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/StampedId.msg"
  "msg/CounterMsg.msg"
  DEPENDENCIES builtin_interfaces
)

# Include headers
include_directories(include)

# Node executable
add_executable(sensor nodes/sensor.cpp)
ament_target_dependencies(sensor rclcpp std_msgs)

add_executable(filter_node nodes/filter.cpp)
ament_target_dependencies(filter_node rclcpp std_msgs)

add_executable(actuator_node nodes/actuator.cpp)
ament_target_dependencies(actuator_node rclcpp builtin_interfaces)

add_executable(fusion_node nodes/fusion.cpp)
ament_target_dependencies(fusion_node rclcpp builtin_interfaces)

install(TARGETS
  sensor
  filter_node
  actuator_node
  fusion_node
  DESTINATION lib/${PROJECT_NAME}
)

# Link generated message dependencies
rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")
target_link_libraries(sensor ${cpp_typesupport_target})
target_link_libraries(filter_node ${cpp_typesupport_target})
target_link_libraries(actuator_node ${cpp_typesupport_target})
target_link_libraries(fusion_node ${cpp_typesupport_target})


install(DIRECTORY launch config
  DESTINATION share/${PROJECT_NAME}
)

# Export package
ament_export_dependencies(rosidl_default_runtime)
ament_package()

