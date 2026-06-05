#include <chrono>
#include <cstring>
#include <string>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

class Esp32BridgeNode : public rclcpp::Node
{
public:
    Esp32BridgeNode() : Node("esp32_bridge_node")
    {
        this->declare_parameter<std::string>("esp32_ip", "192.168.4.1");
        this->declare_parameter<int>("esp32_port", 80);

        esp32_ip_ = this->get_parameter("esp32_ip").as_string();
        esp32_port_ = this->get_parameter("esp32_port").as_int();

        subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "cmd_manual",
            10,
            std::bind(&Esp32BridgeNode::command_callback, this, std::placeholders::_1)
        );

        RCLCPP_INFO(this->get_logger(), "Nodo esp32_bridge_node iniciado");
        RCLCPP_INFO(this->get_logger(), "Conectando a ESP32 en %s:%d",
                    esp32_ip_.c_str(), esp32_port_);

        connect_to_esp32();
    }

    ~Esp32BridgeNode()
    {
        close_connection();
    }

private:
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscriber_;

    std::string esp32_ip_;
    int esp32_port_;
    int socket_fd_ = -1;

    bool connect_to_esp32()
    {
        close_connection();

        socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);

        if (socket_fd_ < 0)
        {
            RCLCPP_ERROR(this->get_logger(), "No se pudo crear el socket");
            return false;
        }

        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(socket_fd_, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(esp32_port_);

        if (inet_pton(AF_INET, esp32_ip_.c_str(), &server_addr.sin_addr) <= 0)
        {
            RCLCPP_ERROR(this->get_logger(), "IP inválida: %s", esp32_ip_.c_str());
            close_connection();
            return false;
        }

        if (connect(socket_fd_, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0)
        {
            RCLCPP_WARN(this->get_logger(), "No se pudo conectar con la ESP32");
            close_connection();
            return false;
        }

        RCLCPP_INFO(this->get_logger(), "Conexión establecida con la ESP32");
        return true;
    }

    void close_connection()
    {
        if (socket_fd_ >= 0)
        {
            close(socket_fd_);
            socket_fd_ = -1;
        }
    }

    bool valid_command(char command)
    {
        return command == 'w' ||
               command == 'a' ||
               command == 's' ||
               command == 'd' ||
               command == 'x';
    }

    void command_callback(const std_msgs::msg::String::SharedPtr msg)
    {
        if (msg->data.empty())
        {
            return;
        }

        char command = msg->data[0];

        if (!valid_command(command))
        {
            RCLCPP_WARN(this->get_logger(), "Comando inválido recibido: %s", msg->data.c_str());
            return;
        }

        if (socket_fd_ < 0)
        {
            RCLCPP_WARN(this->get_logger(), "Sin conexión. Intentando reconectar...");
            if (!connect_to_esp32())
            {
                RCLCPP_ERROR(this->get_logger(), "No se pudo enviar el comando");
                return;
            }
        }

        int bytes_sent = send(socket_fd_, &command, 1, MSG_NOSIGNAL);

        if (bytes_sent < 0)
        {
            RCLCPP_WARN(this->get_logger(), "Falló el envío. Reconectando...");
            close_connection();

            if (connect_to_esp32())
            {
                bytes_sent = send(socket_fd_, &command, 1, MSG_NOSIGNAL);
            }
        }

        if (bytes_sent > 0)
        {
            RCLCPP_INFO(this->get_logger(), "Comando enviado a ESP32: %c", command);
        }
        else
        {
            RCLCPP_ERROR(this->get_logger(), "No se pudo enviar el comando: %c", command);
        }
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<Esp32BridgeNode>());
    rclcpp::shutdown();
    return 0;
}