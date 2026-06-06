#include <chrono>
#include <cstring>
#include <string>

#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"

using namespace std::chrono_literals;

class Esp32SensorBridgeNode : public rclcpp::Node
{
public:
    Esp32SensorBridgeNode() : Node("esp32_sensor_bridge_node")
    {
        this->declare_parameter<std::string>("esp32_ip", "192.168.4.1");
        this->declare_parameter<int>("sensor_port", 81);

        esp32_ip_ = this->get_parameter("esp32_ip").as_string();
        sensor_port_ = this->get_parameter("sensor_port").as_int();

        distance_publisher_ = this->create_publisher<std_msgs::msg::Float32>(
            "/distancia_ultrasonico",
            rclcpp::QoS(rclcpp::KeepLast(1))
        );

        timer_ = this->create_wall_timer(
            150ms,
            std::bind(&Esp32SensorBridgeNode::requestDistance, this)
        );

        RCLCPP_INFO(this->get_logger(), "Sensor bridge iniciado: %s:%d",
                    esp32_ip_.c_str(), sensor_port_);

        connectSocket();
    }

    ~Esp32SensorBridgeNode()
    {
        closeSocket();
    }

private:
    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr distance_publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    std::string esp32_ip_;
    int sensor_port_;
    int socket_fd_ = -1;

    void closeSocket()
    {
        if (socket_fd_ >= 0)
        {
            close(socket_fd_);
            socket_fd_ = -1;
        }
    }

    bool connectSocket()
    {
        closeSocket();

        socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);

        if (socket_fd_ < 0)
        {
            return false;
        }

        int flag = 1;
        setsockopt(socket_fd_, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag));

        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 30000;

        setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(socket_fd_, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(sensor_port_);

        if (inet_pton(AF_INET, esp32_ip_.c_str(), &server_addr.sin_addr) <= 0)
        {
            closeSocket();
            return false;
        }

        if (connect(socket_fd_, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0)
        {
            closeSocket();
            return false;
        }

        RCLCPP_INFO(this->get_logger(), "Conectado al servidor del sensor");
        return true;
    }

    bool readLine(std::string & line)
    {
        line.clear();
        char c;

        while (true)
        {
            int received = recv(socket_fd_, &c, 1, 0);

            if (received <= 0)
            {
                return false;
            }

            if (c == '\n')
            {
                return true;
            }

            if (c != '\r')
            {
                line += c;
            }

            if (line.size() > 32)
            {
                return false;
            }
        }
    }

    void requestDistance()
    {
        if (socket_fd_ < 0)
        {
            if (!connectSocket())
            {
                return;
            }
        }

        char request = 'D';

        int sent = send(socket_fd_, &request, 1, MSG_NOSIGNAL);

        if (sent < 0)
        {
            closeSocket();
            return;
        }

        std::string response;

        if (!readLine(response))
        {
            closeSocket();
            return;
        }

        try
        {
            float distance = std::stof(response);

            std_msgs::msg::Float32 msg;
            msg.data = distance;
            distance_publisher_->publish(msg);
        }
        catch (...)
        {
        }
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<Esp32SensorBridgeNode>());
    rclcpp::shutdown();
    return 0;
}