#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_msgs/msg/bool.hpp>

class ObstacleDetectorNode : public rclcpp::Node
{
public:
    ObstacleDetectorNode() : Node("obstacle_detector_node")
    {
        this->declare_parameter<float>("obstacle_threshold_cm", 20.0);

        obstacle_threshold_cm_ = this->get_parameter("obstacle_threshold_cm").as_double();

        distance_subscriber_ = this->create_subscription<std_msgs::msg::Float32>(
            "/distancia_ultrasonico",
            10,
            std::bind(&ObstacleDetectorNode::distanceCallback, this, std::placeholders::_1)
        );

        obstacle_publisher_ = this->create_publisher<std_msgs::msg::Bool>(
            "/obstaculo",
            10
        );

        RCLCPP_INFO(this->get_logger(), "Nodo detector de obstaculos iniciado");
        RCLCPP_INFO(this->get_logger(), "Umbral: %.2f cm", obstacle_threshold_cm_);
    }

private:
    void distanceCallback(const std_msgs::msg::Float32::SharedPtr msg)
    {
        float distance = msg->data;

        std_msgs::msg::Bool obstacle_msg;
        obstacle_msg.data = distance > 0.0 && distance <= obstacle_threshold_cm_;

        obstacle_publisher_->publish(obstacle_msg);

        if (obstacle_msg.data)
        {
            RCLCPP_WARN(
                this->get_logger(),
                "Obstaculo detectado a %.2f cm",
                distance
            );
        }
        else
        {
            RCLCPP_INFO(
                this->get_logger(),
                "Sin obstaculo. Distancia: %.2f cm",
                distance
            );
        }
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