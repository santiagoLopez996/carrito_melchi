cmake_minimum_required(VERSION 3.8)

# Package Configuration
project(
    topics_activity
    VERSION 1.0.0
    DESCRIPTION "learn ros topics"
    LANGUAGES C CXX
)

# flags
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Error debuger
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# Add executables
add_executable(pub_string_node src/pub_string_topic.cpp)

target_include_directories(pub_string_node PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
ament_target_dependencies(pub_string_node rclcpp std_msgs)

# Install targets
install(TARGETS
    pub_string_node
    DESTINATION lib/${PROJECT_NAME}
)

ament_package()