/**
 * @file BumpInt.h
 * @brief Port 4 falling-edge interrupt driver for the 6 TI-RSLK MAX bump switches.
 *
 * Pin Assignments (TI-RSLK MAX User Guide SEKP166, p. 17):
 *   Negative logic (3.3V unpressed -> 0V pressed):
 *   Bump0 (Right): P4.0
 *   Bump1:         P4.2
 *   Bump2:         P4.3
 *   Bump3:         P4.5
 *   Bump4:         P4.6
 *   Bump5 (Left):  P4.7
 *   (Note: P4.1 and P4.4 are NOT bump switches.)
 */

#ifndef BUMPINT_H_
#define BUMPINT_H_

#include <stdint.h>

#define BUMP_PIN_MASK  (BIT0 | BIT2 | BIT3 | BIT5 | BIT6 | BIT7)

/**
 * @brief Initialize Port 4 bump switch pins with pull-ups and falling-edge interrupts.
 */
void BumpInt_Init(void);

/**
 * @brief Return 1 if a bumper interrupt has been latched since last clear.
 */
uint8_t BumpInt_Triggered(void);

/**
 * @brief Return raw active-high mask of latched bump switches (bit 0..5).
 */
uint8_t BumpInt_GetMask(void);

/**
 * @brief Clear latched bumper event flag and re-arm interrupt.
 */
void BumpInt_Clear(void);

/**
 * @brief Read current instantaneous active-high bump switch state (bits 0..5).
 */
uint8_t BumpInt_ReadRaw(void);

#endif /* BUMPINT_H_ */
