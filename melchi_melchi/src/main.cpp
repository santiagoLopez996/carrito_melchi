#include <Arduino.h>
#include <WiFi.h>
#include "carrito.h"

const char* ssid = "Esp32";
const char* password = "12345678";

WiFiServer motorServer(80);
WiFiServer sensorServer(81);

WiFiClient motorClient;
WiFiClient sensorClient;

unsigned long ultimoComandoMotor = 0;
const unsigned long TIEMPO_MAX_SIN_COMANDO = 300;
bool carroEnMovimiento = false;

long medirDistancia()
{
  long t;

  digitalWrite(Trigger, LOW);
  delayMicroseconds(2);

  digitalWrite(Trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(Trigger, LOW);

  t = pulseIn(Echo, HIGH, 6000);

  if (t == 0)
  {
    return 999;
  }

  return t / 59;
}

void detenerCarro()
{
  fullStop(pinMotorA);
  fullStop(pinMotorB);
  carroEnMovimiento = false;
}

void procesarComandoMotor(char comando)
{
  switch (comando)
  {
    case 'w':
      moveForward(pinMotorA);
      moveForward(pinMotorB);
      ultimoComandoMotor = millis();
      carroEnMovimiento = true;
      break;

    case 's':
      moveBackward(pinMotorA);
      moveBackward(pinMotorB);
      ultimoComandoMotor = millis();
      carroEnMovimiento = true;
      break;

    case 'a':
      moveLeft(pinMotorA, pinMotorB);
      ultimoComandoMotor = millis();
      carroEnMovimiento = true;
      break;

    case 'd':
      moveRight(pinMotorA, pinMotorB);
      ultimoComandoMotor = millis();
      carroEnMovimiento = true;
      break;

    case 'x':
      detenerCarro();
      break;

    default:
      break;
  }
}

bool comandoMotorValido(char c)
{
  return c == 'w' || c == 'a' || c == 's' || c == 'd' || c == 'x';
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

  detenerCarro();

  WiFi.softAP(ssid, password);

  Serial.println("Red WiFi creada");
  Serial.print("IP ESP32: ");
  Serial.println(WiFi.softAPIP());

  motorServer.begin();
  sensorServer.begin();

  Serial.println("Servidor motores puerto 80");
  Serial.println("Servidor sensor puerto 81");
}

void loop()
{
  if (!motorClient || !motorClient.connected())
  {
    WiFiClient nuevoMotorClient = motorServer.available();

    if (nuevoMotorClient)
    {
      motorClient = nuevoMotorClient;
      motorClient.setNoDelay(true);
      Serial.println("Cliente de motores conectado");
    }
  }

  if (!sensorClient || !sensorClient.connected())
  {
    WiFiClient nuevoSensorClient = sensorServer.available();

    if (nuevoSensorClient)
    {
      sensorClient = nuevoSensorClient;
      sensorClient.setNoDelay(true);
      Serial.println("Cliente de sensor conectado");
    }
  }

  if (motorClient && motorClient.connected() && motorClient.available() > 0)
  {
    char ultimoComando = '\0';

    while (motorClient.available() > 0)
    {
      char c = motorClient.read();

      if (c >= 'A' && c <= 'Z')
      {
        c = c + 32;
      }

      if (comandoMotorValido(c))
      {
        ultimoComando = c;
      }
    }

    if (ultimoComando != '\0')
    {
      procesarComandoMotor(ultimoComando);
    }
  }

  if (sensorClient && sensorClient.connected() && sensorClient.available() > 0)
  {
    char solicitud = sensorClient.read();

    if (solicitud == 'D')
    {
      long distancia = medirDistancia();
      sensorClient.println(distancia);
    }
  }

  if (carroEnMovimiento && millis() - ultimoComandoMotor > TIEMPO_MAX_SIN_COMANDO)
  {
    detenerCarro();
  }

  delay(1);
}