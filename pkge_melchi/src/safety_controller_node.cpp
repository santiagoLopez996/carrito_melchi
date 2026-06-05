#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>
#include <std_msgs/msg/float32.hpp>

class SafetyControllerNode : public rclcpp::Node
{
public:
    SafetyControllerNode() : Node("safety_controller_node")
    {
        // Recibe comandos del teclado
        manual_command_subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "/cmd_manual",
            10,
            std::bind(&SafetyControllerNode::manualCommandCallback, this, std::placeholders::_1)
        );

        // Recibe la distancia real del sensor ultrasónico
        distance_subscriber_ = this->create_subscription<std_msgs::msg::Float32>(
            "/distancia_ultrasonico",
            10,
            std::bind(&SafetyControllerNode::distanceCallback, this, std::placeholders::_1)
        );

        // Publica el comando seguro hacia el nodo puente de la ESP32
        safe_command_publisher_ = this->create_publisher<std_msgs::msg::String>(
            "/cmd_motor_safe",
            10
        );

        safety_distance_cm_ = 20.0;
        current_distance_cm_ = 1000.0;
        obstacle_detected_ = false;

        RCLCPP_INFO(this->get_logger(), "Nodo controlador de seguridad iniciado");
        RCLCPP_INFO(this->get_logger(), "Distancia de seguridad: %.2f cm", safety_distance_cm_);
    }

private:
    void distanceCallback(const std_msgs::msg::Float32::SharedPtr msg)
    {
        current_distance_cm_ = msg->data;

        if (current_distance_cm_ > 0.0 && current_distance_cm_ <= safety_distance_cm_)
        {
            obstacle_detected_ = true;

            std_msgs::msg::String stop_msg;
            stop_msg.data = "x";
            safe_command_publisher_->publish(stop_msg);

            RCLCPP_WARN(
                this->get_logger(),
                "Objeto a %.2f cm. Enviando STOP",
                current_distance_cm_
            );
        }
        else
        {
            obstacle_detected_ = false;

            RCLCPP_INFO(
                this->get_logger(),
                "Distancia segura: %.2f cm",
                current_distance_cm_
            );
        }
    }

    void manualCommandCallback(const std_msgs::msg::String::SharedPtr msg)
    {
        std::string command = msg->data;

        std_msgs::msg::String safe_msg;

        if ((command == "w" || command == "W") && obstacle_detected_)
        {
            safe_msg.data = "x";

            RCLCPP_WARN(
                this->get_logger(),
                "Avance bloqueado. Distancia actual: %.2f cm",
                current_distance_cm_
            );
        }
        else
        {
            safe_msg.data = command;

            RCLCPP_INFO(
                this->get_logger(),
                "Comando permitido: %s | Distancia: %.2f cm",
                command.c_str(),
                current_distance_cm_
            );
        }

        safe_command_publisher_->publish(safe_msg);
    }

    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr manual_command_subscriber_;
    rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr distance_subscriber_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr safe_command_publisher_;

    float safety_distance_cm_;
    float current_distance_cm_;
    bool obstacle_detected_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<SafetyControllerNode>());
    rclcpp::shutdown();
    return 0;
}