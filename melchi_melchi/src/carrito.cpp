#include "carrito.h"

void moveBackward(const int pinMotor[2])
{
  digitalWrite(pinMotor[0], HIGH);
  digitalWrite(pinMotor[1], LOW);
}

void fullStop(const int pinMotor[2])
{
  digitalWrite(pinMotor[0], LOW);
  digitalWrite(pinMotor[1], LOW);
}

void moveForward(const int pinMotor[2])
{
  digitalWrite(pinMotor[0], LOW);
  digitalWrite(pinMotor[1], HIGH);
}

void moveLeft(const int pinMotorA[2], const int pinMotorB[2])
{
  moveForward(pinMotorA);
  fullStop(pinMotorB);
}

void moveRight(const int pinMotorA[2], const int pinMotorB[2])
{
  moveForward(pinMotorB);
  fullStop(pinMotorA);
}