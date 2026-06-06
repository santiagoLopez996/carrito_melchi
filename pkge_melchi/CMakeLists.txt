cmake_minimum_required(VERSION 3.8)
project(pkge_melchi)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)

add_executable(teleop_keyboard_node src/teleop_keyboard_node.cpp)
ament_target_dependencies(
  teleop_keyboard_node
  rclcpp
  std_msgs
)

add_executable(gamepad_teleop_node src/gamepad_teleop_node.cpp)
ament_target_dependencies(
  gamepad_teleop_node
  rclcpp
  std_msgs
  sensor_msgs
)

add_executable(obstacle_detector_node src/obstacle_detector_node.cpp)
ament_target_dependencies(
  obstacle_detector_node
  rclcpp
  std_msgs
)

add_executable(safety_controller_node src/safety_controller_node.cpp)
ament_target_dependencies(
  safety_controller_node
  rclcpp
  std_msgs
)
add_executable(esp32_motor_bridge_node src/esp32_motor_bridge_node.cpp)
ament_target_dependencies(
  esp32_motor_bridge_node
  rclcpp
  std_msgs
)

add_executable(esp32_sensor_bridge_node src/esp32_sensor_bridge_node.cpp)
ament_target_dependencies(
  esp32_sensor_bridge_node
  rclcpp
  std_msgs
)

install(TARGETS
  teleop_keyboard_node
  gamepad_teleop_node
  safety_controller_node
  obstacle_detector_node
  esp32_motor_bridge_node
  esp32_sensor_bridge_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()