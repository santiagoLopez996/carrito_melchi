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

  digitalWrite(Trigger, LOW);
  delayMicroseconds(2);

  digitalWrite(Trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(Trigger, LOW);

  t = pulseIn(Echo, HIGH, 12000); // timeout de 30 ms

  if (t == 0)
  {
    return 999; // Si no detecta nada, se asume distancia lejana
  }

  d = t / 59;
  return d;
}

void procesarComando(char comando)
{
  switch (comando)
  {
    case 'w':
    case 'W':
      Serial.println("Adelante");
      moveForward(pinMotorA);
      moveForward(pinMotorB);
      break;

    case 's':
    case 'S':
      Serial.println("Atras");
      moveBackward(pinMotorA);
      moveBackward(pinMotorB);
      break;

    case 'a':
    case 'A':
      Serial.println("Izquierda");
      moveLeft(pinMotorA, pinMotorB);
      break;

    case 'd':
      Serial.println("Derecha");
      moveRight(pinMotorA, pinMotorB);
      break;

    case 'x':
    case 'X':
      Serial.println("Stop");
      fullStop(pinMotorA);
      fullStop(pinMotorB);
      break;

    case 'D':
    {
      long distancia = medirDistancia();

      Serial.print("Distancia enviada a ROS2: ");
      Serial.print(distancia);
      Serial.println(" cm");

      if (client && client.connected())
      {
        client.println(distancia);
      }

      break;
    }

    default:
      Serial.print("Comando no valido: ");
      Serial.println(comando);
      break;
  }
}

void setup()
{
  Serial.begin(115200);

  pinMode(pinIN1, OUTPUT);
  pinMode(pinIN2, OUTPUT);
  pinMode(pinIN3, OUTPUT);
  pinMode(pinIN4, OUTPUT);

  pinMode(Trigger, OUTPUT);
  pinMode(Echo, INPUT);
  digitalWrite(Trigger, LOW);

  fullStop(pinMotorA);
  fullStop(pinMotorB);

  WiFi.softAP(ssid, password);

  Serial.println("Red WiFi creada correctamente");
  Serial.print("Nombre de la red: ");
  Serial.println(ssid);

  Serial.print("IP de la ESP32: ");
  Serial.println(WiFi.softAPIP());

  server.begin();

  Serial.println("Servidor TCP iniciado");
}

void loop()
{
  if (!client || !client.connected())
  {
    WiFiClient nuevoCliente = server.available();

    if (nuevoCliente)
    {
      client = nuevoCliente;
      Serial.println("Nuevo cliente conectado");
    }
  }

  if (client && client.connected() && client.available() > 0)
  {
    char comando = client.read();

    if (comando == '\n' || comando == '\r')
    {
      return;
    }

    Serial.print("Comando recibido: ");
    Serial.println(comando);

    procesarComando(comando);
  }

  delay(10);
}