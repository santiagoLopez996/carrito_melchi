#ifndef CARRITO_H
#define CARRITO_H

#include <Arduino.h>

// Pines del puente H
const int pinIN2 = 13;
const int pinIN1 = 12;
const int pinIN4 = 14;
const int pinIN3 = 27;

// Pines del sensor ultrasónico
const int Echo = 18;
const int Trigger = 5;

// Arreglos de motores
const int pinMotorA[2] = {pinIN1, pinIN2};
const int pinMotorB[2] = {pinIN3, pinIN4};

void moveForward(const int pinMotor[2]);
void moveBackward(const int pinMotor[2]);
void moveLeft(const int pinMotorA[2], const int pinMotorB[2]);
void moveRight(const int pinMotorA[2], const int pinMotorB[2]);
void fullStop(const int pinMotor[2]);

#endif  