#include <iostream>
#include <string>
#include <termios.h>
#include <unistd.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

class TeleopKeyboardNode : public rclcpp::Node
{
public:
    TeleopKeyboardNode() : Node("teleop_keyboard_node")
    {
        publisher_ = this->create_publisher<std_msgs::msg::String>("cmd_manual", 10);

        RCLCPP_INFO(this->get_logger(), "Nodo teleop_keyboard_node iniciado");
        RCLCPP_INFO(this->get_logger(), "Usa las teclas:");
        RCLCPP_INFO(this->get_logger(), "w: adelante");
        RCLCPP_INFO(this->get_logger(), "s: atras");
        RCLCPP_INFO(this->get_logger(), "a: izquierda");
        RCLCPP_INFO(this->get_logger(), "d: derecha");
        RCLCPP_INFO(this->get_logger(), "x: full stop");
        RCLCPP_INFO(this->get_logger(), "q: salir");
    }

    void run()
    {
        configurarTerminal();

        while (rclcpp::ok())
        {
            char tecla = leerTecla();

            if (tecla == 'q')
            {
                RCLCPP_INFO(this->get_logger(), "Saliendo del nodo de teclado");
                break;
            }

            if (teclaValida(tecla))
            {
                publicarComando(tecla);
            }
        }

        restaurarTerminal();
    }

private:
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;

    struct termios terminal_original_;

    void configurarTerminal()
    {
        tcgetattr(STDIN_FILENO, &terminal_original_);

        struct termios nueva_terminal = terminal_original_;

        nueva_terminal.c_lflag &= ~(ICANON | ECHO);

        tcsetattr(STDIN_FILENO, TCSANOW, &nueva_terminal);
    }

    void restaurarTerminal()
    {
        tcsetattr(STDIN_FILENO, TCSANOW, &terminal_original_);
    }

    char leerTecla()
    {
        char tecla = 0;
        read(STDIN_FILENO, &tecla, 1);
        return tecla;
    }

    bool teclaValida(char tecla)
    {
        return tecla == 'w' ||
               tecla == 's' ||
               tecla == 'a' ||
               tecla == 'd' ||
               tecla == 'x';
    }

    void publicarComando(char tecla)
    {
        std_msgs::msg::String mensaje;
        mensaje.data = std::string(1, tecla);

        publisher_->publish(mensaje);

        RCLCPP_INFO(this->get_logger(), "Comando publicado: %s", mensaje.data.c_str());
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);

    auto node = std::make_shared<TeleopKeyboardNode>();
    node->run();

    rclcpp::shutdown();
    return 0;
}