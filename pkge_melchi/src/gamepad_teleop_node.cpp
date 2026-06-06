#include <string>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include "std_msgs/msg/string.hpp"

using namespace std::chrono_literals;

class GamepadTeleopNode : public rclcpp::Node
{
public:
    GamepadTeleopNode() : Node("gamepad_teleop_node")
    {
        publisher_ = this->create_publisher<std_msgs::msg::String>(
    "/cmd_manual",
    rclcpp::QoS(rclcpp::KeepLast(1))
);

        subscriber_ = this->create_subscription<sensor_msgs::msg::Joy>(
            "/joy",
            10,
            std::bind(&GamepadTeleopNode::joyCallback, this, std::placeholders::_1)
        );

        timer_ = this->create_wall_timer(
            30ms,
            std::bind(&GamepadTeleopNode::publishCurrentCommand, this)
        );

        RCLCPP_INFO(this->get_logger(), "Nodo gamepad_teleop_node iniciado");
        RCLCPP_INFO(this->get_logger(), "Publicando comando cada 30 ms");
    }

private:
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
    rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr subscriber_;
    rclcpp::TimerBase::SharedPtr timer_;

    std::string current_command_ = "x";
    std::string last_logged_command_ = "";

    void joyCallback(const sensor_msgs::msg::Joy::SharedPtr msg)
    {
        if (msg->axes.size() <= 7)
        {
            current_command_ = "x";
            return;
        }

        float dpad_x = msg->axes[6];
        float dpad_y = msg->axes[7];

        if (dpad_y > 0.5)
        {
            current_command_ = "w";
        }
        else if (dpad_y < -0.5)
        {
            current_command_ = "s";
        }
        else if (dpad_x > 0.5)
        {
            current_command_ = "a";
        }
        else if (dpad_x < -0.5)
        {
            current_command_ = "d";
        }
        else
        {
            current_command_ = "x";
        }
    }

    void publishCurrentCommand()
    {
        std_msgs::msg::String msg;
        msg.data = current_command_;
        publisher_->publish(msg);

        if (current_command_ != last_logged_command_)
        {
            RCLCPP_INFO(
                this->get_logger(),
                "Comando actual: %s",
                current_command_.c_str()
            );

            last_logged_command_ = current_command_;
        }
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<GamepadTeleopNode>());
    rclcpp::shutdown();
    return 0;
}