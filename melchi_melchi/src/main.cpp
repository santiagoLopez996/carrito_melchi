#include <Arduino.h>
#include <WiFi.h>
#include "carrito.h"



// Datos de la red WiFi creada por la ESP32
const char* ssid = "Esp32";
const char* password = "12345678";

// Servidor TCP en la ESP32
WiFiServer server(80);

// Cliente conectado desde el PC
WiFiClient client;


// Función para medir distancia con el sensor ultrasónico
long medirDistancia()
{
  long t;
  long d;

  digitalWrite(Trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(Trigger, LOW);

  t = pulseIn(Echo, HIGH, 30000); // timeout de 30 ms
  d = t / 59;

  return d;
}


// Función para procesar la tecla recibida
void procesarTecla(char tecla)
{
  switch (tecla)
  {
    case 'w':
    case 'W':
      Serial.println("Adelante");

      if (client && client.connected())
      {
        client.println("Adelante");
      }

      moveForward(pinMotorA);
      moveForward(pinMotorB);
      break;

    case 's':
    case 'S':
      Serial.println("Atras");

      if (client && client.connected())
      {
        client.println("Atras");
      }

      moveBackward(pinMotorA);
      moveBackward(pinMotorB);
      break;

    case 'a':
    case 'A':
      Serial.println("Izquierda");

      if (client && client.connected())
      {
        client.println("Izquierda");
      }

      moveLeft(pinMotorA, pinMotorB);
      break;

    case 'd':
    case 'D':
      Serial.println("Derecha");

      if (client && client.connected())
      {
        client.println("Derecha");
      }

      moveRight(pinMotorA, pinMotorB);
      break;

    case 'x':
    case 'X':
      Serial.println("Stop");

      if (client && client.connected())
      {
        client.println("Stop");
      }

      fullStop(pinMotorA);
      fullStop(pinMotorB);
      break;

    default:
      Serial.println("Tecla no valida. Usa W A S D o X.");

      if (client && client.connected())
      {
        client.println("Tecla no valida. Usa W A S D o X.");
      }

      break;
  }
}


void setup()
{
  Serial.begin(115200);

  // Configuración de pines de motores
  pinMode(pinIN1, OUTPUT);
  pinMode(pinIN2, OUTPUT);

  pinMode(pinIN3, OUTPUT);
  pinMode(pinIN4, OUTPUT);

  // Configuración del sensor ultrasónico
  pinMode(Trigger, OUTPUT);
  pinMode(Echo, INPUT);

  digitalWrite(Trigger, LOW);

  // Detener carrito al iniciar
  fullStop(pinMotorA);
  fullStop(pinMotorB);

  // Crear red WiFi desde la ESP32
  WiFi.softAP(ssid, password);

  Serial.println("Red WiFi creada correctamente");
  Serial.print("Nombre de la red: ");
  Serial.println(ssid);

  Serial.print("IP de la ESP32: ");
  Serial.println(WiFi.softAPIP());

  // Iniciar servidor TCP
  server.begin();

  Serial.println("Servidor iniciado.");
  Serial.println("Conecta el PC a la red WiFi de la ESP32.");
  Serial.println("Usa W A S D para mover y X para detener.");
}


void loop()
{
  // Revisar si hay un cliente nuevo conectado desde el PC
  if (!client || !client.connected())
  {
    WiFiClient nuevoCliente = server.available();

    if (nuevoCliente)
    {
      client = nuevoCliente;

      Serial.println("Nuevo cliente conectado.");

      client.println("Conexion establecida con la ESP32.");
      client.println("Usa W A S D para mover y X para detener.");
    }
  }

  // Lectura del sensor ultrasónico
  long d = medirDistancia();

  Serial.print("Distancia: ");
  Serial.print(d);
  Serial.println(" cm");

  if (d > 0 && d < 20)
  {
    Serial.println("Objeto detectado cerca. Deteniendo carrito.");

    fullStop(pinMotorA);
    fullStop(pinMotorB);

    if (client && client.connected())
    {
      client.println("Objeto detectado cerca. Carrito detenido.");
    }

    delay(300);
    return;
  }

  // Lectura de comandos por WiFi
  if (client && client.connected() && client.available() > 0)
  {
    char tecla = client.read();

    // Ignorar saltos de línea
    if (tecla == '\n' || tecla == '\r')
    {
      return;
    }

    Serial.print("Tecla recibida por WiFi: ");
    Serial.println(tecla);

    procesarTecla(tecla);
  }

  delay(100);
}