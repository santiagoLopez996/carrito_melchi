#include <chrono>
#include <cstring>
#include <mutex>
#include <string>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "std_msgs/msg/float32.hpp"

using namespace std::chrono_literals;

class Esp32BridgeNode : public rclcpp::Node
{
public:
    Esp32BridgeNode() : Node("esp32_bridge_node")
    {
        this->declare_parameter<std::string>("esp32_ip", "192.168.4.1");
        this->declare_parameter<int>("esp32_port", 80);

        esp32_ip_ = this->get_parameter("esp32_ip").as_string();
        esp32_port_ = this->get_parameter("esp32_port").as_int();

        command_subscriber_ = this->create_subscription<std_msgs::msg::String>(
            "/cmd_motor_safe",
            10,
            std::bind(&Esp32BridgeNode::commandCallback, this, std::placeholders::_1)
        );

        distance_publisher_ = this->create_publisher<std_msgs::msg::Float32>(
            "/distancia_ultrasonico",
            10
        );

        distance_timer_ = this->create_wall_timer(
            150ms,
            std::bind(&Esp32BridgeNode::requestDistance, this)
        );

        RCLCPP_INFO(this->get_logger(), "Nodo esp32_bridge_node iniciado");
        RCLCPP_INFO(this->get_logger(), "ESP32 AP: %s:%d", esp32_ip_.c_str(), esp32_port_);

        connectToEsp32();
    }

    ~Esp32BridgeNode()
    {
        closeConnection();
    }

private:
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr command_subscriber_;
    rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr distance_publisher_;
    rclcpp::TimerBase::SharedPtr distance_timer_;

    std::string esp32_ip_;
    int esp32_port_;
    int socket_fd_ = -1;

    std::mutex socket_mutex_;

    void closeConnection()
    {
        if (socket_fd_ >= 0)
        {
            close(socket_fd_);
            socket_fd_ = -1;
        }
    }

    bool connectToEsp32()
    {
        closeConnection();

        socket_fd_ = socket(AF_INET, SOCK_STREAM, 0);

        if (socket_fd_ < 0)
        {
            RCLCPP_ERROR(this->get_logger(), "No se pudo crear el socket");
            return false;
        }

        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 300000; // 300 ms

        setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(socket_fd_, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(esp32_port_);

        if (inet_pton(AF_INET, esp32_ip_.c_str(), &server_addr.sin_addr) <= 0)
        {
            RCLCPP_ERROR(this->get_logger(), "IP invalida: %s", esp32_ip_.c_str());
            closeConnection();
            return false;
        }

        if (connect(socket_fd_, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0)
        {
            RCLCPP_WARN(this->get_logger(), "No se pudo conectar con la ESP32");
            closeConnection();
            return false;
        }

        RCLCPP_INFO(this->get_logger(), "Conexion establecida con la ESP32");
        return true;
    }

    bool ensureConnection()
    {
        if (socket_fd_ >= 0)
        {
            return true;
        }

        return connectToEsp32();
    }

    bool isValidCommand(char command)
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

        char command = msg->data[0];

        if (!isValidCommand(command))
        {
            RCLCPP_WARN(this->get_logger(), "Comando invalido recibido: %s", msg->data.c_str());
            return;
        }

        std::lock_guard<std::mutex> lock(socket_mutex_);

        if (!ensureConnection())
        {
            RCLCPP_ERROR(this->get_logger(), "No hay conexion con ESP32");
            return;
        }

        int bytes_sent = send(socket_fd_, &command, 1, MSG_NOSIGNAL);

        if (bytes_sent < 0)
        {
            RCLCPP_WARN(this->get_logger(), "Fallo el envio del comando. Reconectando...");
            closeConnection();

            if (connectToEsp32())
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
            RCLCPP_ERROR(this->get_logger(), "No se pudo enviar comando: %c", command);
        }
    }

    bool readLine(std::string & line)
    {
        line.clear();

        char c;

        while (true)
        {
            int bytes_received = recv(socket_fd_, &c, 1, 0);

            if (bytes_received <= 0)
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
        std::lock_guard<std::mutex> lock(socket_mutex_);

        if (!ensureConnection())
        {
            RCLCPP_WARN_THROTTLE(
                this->get_logger(),
                *this->get_clock(),
                2000,
                "Sin conexion con ESP32 para leer distancia"
            );
            return;
        }

        char request = 'D';

        int bytes_sent = send(socket_fd_, &request, 1, MSG_NOSIGNAL);

        if (bytes_sent < 0)
        {
            closeConnection();
            return;
        }

        std::string response;

        if (!readLine(response))
        {
            RCLCPP_WARN_THROTTLE(
                this->get_logger(),
                *this->get_clock(),
                2000,
                "No se pudo leer distancia desde ESP32"
            );

            closeConnection();
            return;
        }

        try
        {
            float distance = std::stof(response);

            std_msgs::msg::Float32 distance_msg;
            distance_msg.data = distance;

            distance_publisher_->publish(distance_msg);

            RCLCPP_INFO(
                this->get_logger(),
                "Distancia publicada: %.2f cm",
                distance
            );
        }
        catch (...)
        {
            RCLCPP_WARN(this->get_logger(), "Respuesta invalida de ESP32: %s", response.c_str());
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