#include <iostream>
#include <string>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main()
{
    const char* ipESP32 = "192.168.4.1";
    const int puertoESP32 = 80;

    int cliente = socket(AF_INET, SOCK_STREAM, 0);

    if (cliente < 0)
    {
        cout << "Error al crear el socket." << endl;
        return 1;
    }

    sockaddr_in direccionESP32;
    direccionESP32.sin_family = AF_INET;
    direccionESP32.sin_port = htons(puertoESP32);

    if (inet_pton(AF_INET, ipESP32, &direccionESP32.sin_addr) <= 0)
    {
        cout << "Direccion IP no valida." << endl;
        close(cliente);
        return 1;
    }

    cout << "Intentando conectar con la ESP32..." << endl;

    int conexion = connect(
        cliente,
        (sockaddr*)&direccionESP32,
        sizeof(direccionESP32)
    );

    if (conexion < 0)
    {
        cout << "No se pudo conectar con la ESP32." << endl;
        cout << "Revisa que el PC este conectado a la red WiFi Esp32." << endl;
        close(cliente);
        return 1;
    }

    cout << "Conexion establecida con la ESP32." << endl;
    cout << "Usa W A S D para mover." << endl;
    cout << "Usa X para detener." << endl;
    cout << "Usa Q para salir." << endl;

    while (true)
    {
        string dato;

        cout << "Comando a enviar: ";
        cin >> dato;

        if (dato == "q" || dato == "Q")
        {
            cout << "Cerrando conexion..." << endl;
            break;
        }

        if (
            dato != "w" && dato != "W" &&
            dato != "a" && dato != "A" &&
            dato != "s" && dato != "S" &&
            dato != "d" && dato != "D" &&
            dato != "x" && dato != "X"
        )
        {
            cout << "Comando no valido. Usa W A S D X o Q." << endl;
            continue;
        }

        string mensaje = dato + "\n";

        int enviado = send(
            cliente,
            mensaje.c_str(),
            mensaje.length(),
            0
        );

        if (enviado < 0)
        {
            cout << "Error al enviar el comando." << endl;
            break;
        }

        cout << "Comando enviado: " << dato << endl;
    }

    close(cliente);

    cout << "Conexion cerrada." << endl;

    return 0;
}