#include <string>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include "std_msgs/msg/string.hpp"

class GamepadTeleopNode : public rclcpp::Node
{
public:
    GamepadTeleopNode() : Node("gamepad_teleop_node")
    {
        publisher_ = this->create_publisher<std_msgs::msg::String>("cmd_manual", 10);

        subscriber_ = this->create_subscription<sensor_msgs::msg::Joy>(
            "joy",
            10,
            std::bind(&GamepadTeleopNode::joy_callback, this, std::placeholders::_1)
        );

        RCLCPP_INFO(this->get_logger(), "Nodo gamepad_teleop_node iniciado");
        RCLCPP_INFO(this->get_logger(), "Flechas Xbox:");
        RCLCPP_INFO(this->get_logger(), "Arriba    -> w");
        RCLCPP_INFO(this->get_logger(), "Abajo     -> s");
        RCLCPP_INFO(this->get_logger(), "Izquierda -> a");
        RCLCPP_INFO(this->get_logger(), "Derecha   -> d");
        RCLCPP_INFO(this->get_logger(), "Soltar    -> x");
    }

private:
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
    rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr subscriber_;

    std::string last_command_ = "";

    void publish_command(const std::string & command)
    {
        if (command == last_command_) {
            return;
        }

        std_msgs::msg::String msg;
        msg.data = command;

        publisher_->publish(msg);
        last_command_ = command;

        RCLCPP_INFO(this->get_logger(), "Comando publicado: %s", command.c_str());
    }

    void joy_callback(const sensor_msgs::msg::Joy::SharedPtr msg)
    {
        if (msg->axes.size() <= 7) {
            RCLCPP_WARN(this->get_logger(), "El mensaje /joy no tiene suficientes axes");
            return;
        }

        float dpad_x = msg->axes[6];
        float dpad_y = msg->axes[7];

        if (dpad_y > 0.5) {
            publish_command("w");   // Adelante
        }
        else if (dpad_y < -0.5) {
            publish_command("s");   // Atrás
        }
        else if (dpad_x > 0.5) {
            publish_command("a");   // Izquierda
        }
        else if (dpad_x < -0.5) {
            publish_command("d");   // Derecha
        }
        else {
            publish_command("x");   // Full stop al soltar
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