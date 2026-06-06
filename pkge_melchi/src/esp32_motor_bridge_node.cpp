#include <cctype>
#include <cstring>
#include <string>

#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

class Esp32MotorBridgeNode : public rclcpp::Node
{
public:
    Esp32MotorBridgeNode() : Node("esp32_motor_bridge_node")
    {
        this->declare_parameter<std::string>("esp32_ip", "192.168.4.1");
        this->declare_parameter<int>("motor_port", 80);

        esp32_ip_ = this->get_parameter("esp32_ip").as_string();
        motor_port_ = this->get_parameter("motor_port").as_int();

        auto qos = rclcpp::QoS(rclcpp::KeepLast(1));

        command_subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "/cmd_motor_safe",
            qos,
            std::bind(&Esp32MotorBridgeNode::commandCallback, this, std::placeholders::_1)
        );

        RCLCPP_INFO(this->get_logger(), "Motor bridge iniciado: %s:%d",
                    esp32_ip_.c_str(), motor_port_);

        connectSocket();
    }

    ~Esp32MotorBridgeNode()
    {
        closeSocket();
    }

private:
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr command_subscriber_;

    std::string esp32_ip_;
    int motor_port_;
    int socket_fd_ = -1;

    std::string last_logged_command_ = "";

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
        timeout.tv_usec = 20000;

        setsockopt(socket_fd_, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(motor_port_);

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

        RCLCPP_INFO(this->get_logger(), "Conectado al servidor de motores");
        return true;
    }

    bool validCommand(char command)
    {
        return command == 'w' ||
               command == 'a' ||
               command == 's' ||
               command == 'd' ||
               command == 'x';
    }

    void commandCallback(const std_msgs::msg::String::SharedPtr msg)
    {
        if (msg->data.empty())
        {
            return;
        }

        char command = static_cast<char>(std::tolower(msg->data[0]));

        if (!validCommand(command))
        {
            return;
        }

        if (socket_fd_ < 0)
        {
            if (!connectSocket())
            {
                return;
            }
        }

        int sent = send(socket_fd_, &command, 1, MSG_NOSIGNAL);

        if (sent < 0)
        {
            closeSocket();

            if (connectSocket())
            {
                send(socket_fd_, &command, 1, MSG_NOSIGNAL);
            }
        }

        std::string command_string(1, command);

        if (command_string != last_logged_command_)
        {
            RCLCPP_INFO(this->get_logger(), "Comando enviado: %c", command);
            last_logged_command_ = command_string;
        }
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<Esp32MotorBridgeNode>());
    rclcpp::shutdown();
    return 0;
}