#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_msgs/msg/bool.hpp>

class ObstacleDetectorNode : public rclcpp::Node
{
public:
    ObstacleDetectorNode() : Node("obstacle_detector_node")
    {
        distance_subscriber_ = this->create_subscription<std_msgs::msg::Float32>(
            "/distancia_ultrasonico",
            10,
            std::bind(&ObstacleDetectorNode::distanceCallback, this, std::placeholders::_1)
        );

        obstacle_publisher_ = this->create_publisher<std_msgs::msg::Bool>(
            "/obstaculo",
            10
        );

        obstacle_threshold_cm_ = 20.0;

        RCLCPP_INFO(this->get_logger(), "Nodo detector de obstáculos iniciado");
    }

private:
    void distanceCallback(const std_msgs::msg::Float32::SharedPtr msg)
    {
        float distance = msg->data;

        std_msgs::msg::Bool obstacle_msg;

        if (distance > 0.0 && distance < obstacle_threshold_cm_)
        {
            obstacle_msg.data = true;
            RCLCPP_WARN(this->get_logger(), "Obstáculo detectado a %.2f cm", distance);
        }
        else
        {
            obstacle_msg.data = false;
            RCLCPP_INFO(this->get_logger(), "Sin obstáculo. Distancia: %.2f cm", distance);
        }

        obstacle_publisher_->publish(obstacle_msg);
    }

    rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr distance_subscriber_;
    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr obstacle_publisher_;

    float obstacle_threshold_cm_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ObstacleDetectorNode>());
    rclcpp::shutdown();
    return 0;
}