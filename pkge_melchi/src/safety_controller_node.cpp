#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>
#include <std_msgs/msg/bool.hpp>

class SafetyControllerNode : public rclcpp::Node
{
public:
    SafetyControllerNode() : Node("safety_controller_node")
    {
        auto qos = rclcpp::QoS(rclcpp::KeepLast(1));
        manual_command_subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "/cmd_manual",
            10,
            std::bind(&SafetyControllerNode::manualCommandCallback, this, std::placeholders::_1)
        );

        obstacle_subscriber_ = this->create_subscription<std_msgs::msg::Bool>(
            "/obstaculo",
            10,
            std::bind(&SafetyControllerNode::obstacleCallback, this, std::placeholders::_1)
        );

        safe_command_publisher_ = this->create_publisher<std_msgs::msg::String>(
            "/cmd_motor_safe",
            10
        );

        RCLCPP_INFO(this->get_logger(), "Nodo controlador de seguridad iniciado");
    }

private:
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr manual_command_subscriber_;
    rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr obstacle_subscriber_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr safe_command_publisher_;

    bool obstacle_detected_ = false;
    std::string last_manual_command_ = "x";

    bool isForwardCommand(const std::string & command)
    {
        return command == "w" || command == "W";
    }

    bool isValidCommand(const std::string & command)
    {
        return command == "w" ||
               command == "a" ||
               command == "s" ||
               command == "d" ||
               command == "x" ||
               command == "W" ||
               command == "A" ||
               command == "S" ||
               command == "D" ||
               command == "X";
    }

    void publishSafeCommand(const std::string & command)
    {
        std_msgs::msg::String msg;
        msg.data = command;
        safe_command_publisher_->publish(msg);

        RCLCPP_INFO(
            this->get_logger(),
            "Comando seguro publicado: %s",
            command.c_str()
        );
    }

    void obstacleCallback(const std_msgs::msg::Bool::SharedPtr msg)
    {
        bool previous_obstacle_state = obstacle_detected_;
        obstacle_detected_ = msg->data;

        if (obstacle_detected_ && !previous_obstacle_state)
        {
            RCLCPP_WARN(this->get_logger(), "Obstaculo detectado");

            if (isForwardCommand(last_manual_command_))
            {
                RCLCPP_WARN(
                    this->get_logger(),
                    "El carro estaba avanzando. Enviando full stop"
                );

                publishSafeCommand("x");
            }
        }

        if (!obstacle_detected_ && previous_obstacle_state)
        {
            RCLCPP_INFO(this->get_logger(), "Obstaculo liberado");
        }
    }

    void manualCommandCallback(const std_msgs::msg::String::SharedPtr msg)
    {
        std::string command = msg->data;

        if (command.empty())
        {
            return;
        }

        command = command.substr(0, 1);

        if (!isValidCommand(command))
        {
            RCLCPP_WARN(
                this->get_logger(),
                "Comando manual invalido: %s",
                command.c_str()
            );
            return;
        }

        last_manual_command_ = command;

        if (obstacle_detected_ && isForwardCommand(command))
        {
            RCLCPP_WARN(
                this->get_logger(),
                "Avance bloqueado por obstaculo. Enviando x"
            );

            publishSafeCommand("x");
            return;
        }

        publishSafeCommand(command);
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<SafetyControllerNode>());
    rclcpp::shutdown();
    return 0;
}