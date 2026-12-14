/**
 * @file Motor.h
 * @brief Dual DC motor driver (TI DRV8838) via Timer_A0 PWM on TI-RSLK MAX.
 *
 * Pin Assignments (TI-RSLK MAX User Guide SEKP166, p. 16):
 *   Left  Motor: DIR=P5.4, PWM=P2.7 (TA0.4), nSLPL=P3.7
 *   Right Motor: DIR=P5.5, PWM=P2.6 (TA0.3), nSLPR=P3.6
 */

#ifndef MOTOR_H_
#define MOTOR_H_

#include <stdint.h>

#define MOTOR_MAX_DUTY  1000

/**
 * @brief Initialize motor direction, sleep, and Timer_A0 10 kHz PWM pins.
 */
void Motor_Init(void);

/**
 * @brief Set signed duty cycles for left and right motors.
 * @param left_duty  Signed duty in [-1000, +1000] (positive = forward, negative = reverse).
 * @param right_duty Signed duty in [-1000, +1000] (positive = forward, negative = reverse).
 */
void Motor_Set(int16_t left_duty, int16_t right_duty);

/**
 * @brief Immediately stop both motors and put DRV8838 drivers into sleep mode.
 */
void Motor_Stop(void);

/**
 * @brief Apply a brief reverse-torque pulse to cancel coasting momentum, then stop.
 * @param left_duty  Signed brake duty for left motor.
 * @param right_duty Signed brake duty for right motor.
 * @param ms         Brake pulse duration in milliseconds (0 = immediate stop).
 */
void Motor_Brake(int16_t left_duty, int16_t right_duty, uint16_t ms);

#endif /* MOTOR_H_ */
