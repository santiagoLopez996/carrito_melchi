#pragma once

#include "std_msgs/msg/string.hpp"
#include <rclcpp/node.hpp>
#include <rclcpp/publisher.hpp>

namespace my_space {

class PubStringNodes : public rclcpp::Node {
private:
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr sub_;

public:
  PubStringNodes();
};

} // namespace my_space