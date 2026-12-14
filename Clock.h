/**
 * @file Clock.h
 * @brief 48 MHz System Clock, SysTick 1 ms timer, and microsecond/millisecond delays
 *        for MSP432P401R (TI-RSLK MAX).
 *
 * AI Disclosure: Developed with assistance from Antigravity (Gemini) for EE/CE 4370.
 * All hardware register configurations verified against MSP432P401R Technical
 * Reference Manual and TI-RSLK MAX User Guide (SEKP166).
 */

#ifndef CLOCK_H_
#define CLOCK_H_

#include <stdint.h>

/**
 * @brief Configure MCLK = 48 MHz (HFXT), HSMCLK = 24 MHz, SMCLK = 12 MHz,
 *        ACLK = 32.768 kHz (REFOCLK), and start a 1 ms SysTick interrupt.
 */
void Clock_Init48MHz(void);

/**
 * @brief Return elapsed milliseconds since Clock_Init48MHz().
 */
uint32_t Clock_Millis(void);

/**
 * @brief Blocking delay in microseconds (approximate, calibrated for 48 MHz MCLK).
 * @param us Number of microseconds to delay.
 */
void Clock_Delay1us(uint32_t us);

/**
 * @brief Blocking delay in milliseconds using SysTick tick counter.
 * @param ms Number of milliseconds to delay.
 */
void Clock_Delay1ms(uint32_t ms);

#endif /* CLOCK_H_ */
