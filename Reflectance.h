/**
 * @file Reflectance.h
 * @brief 8-channel QTRX reflectance line sensor driver for TI-RSLK MAX.
 *
 * Pin Assignments (TI-RSLK MAX User Guide SEKP166, pp. 15-16):
 *   CTRL EVEN -> P5.3
 *   CTRL ODD  -> P9.2  (Note: Spec Fig. 8 caption says "ports 5 and 7",
 *                        but schematic & User Guide confirm P9.2 for ODD)
 *   S0..S7    -> P7.0 (robot's right) .. P7.7 (robot's left)
 */

#ifndef REFLECTANCE_H_
#define REFLECTANCE_H_

#include <stdint.h>

/**
 * @brief Capacitor discharge wait time in microseconds before sampling P7->IN.
 *        Increase if black tape reads 0; decrease if white floor reads 1.
 *        Typical TI-RSLK MAX range: 800 - 1200 us.
 */
#define QTR_READ_WAIT_US    1000U

typedef struct {
    uint8_t  mask;      /**< 8-bit binary reading: bit i=1 means black, 0 means white */
    uint8_t  count;     /**< Number of sensors currently seeing black (0..8) */
    int32_t  pos_01mm;  /**< Line position in 0.1 mm units: -330 (right) to +330 (left) */
} Reflectance_Data_t;

/**
 * @brief Initialize GPIO pins for QTRX-8 emitter controls and sensor array.
 */
void Reflectance_Init(void);

/**
 * @brief Perform one synchronous QTRX-8 read cycle (~1.01 ms).
 * @return 8-bit sensor mask (1 = black, 0 = white).
 */
uint8_t Reflectance_Read(uint32_t wait_us);

/**
 * @brief Compute weighted line position (-330 to +330 in 0.1 mm units)
 *        and active sensor count from an 8-bit mask.
 * @param mask 8-bit reading from Reflectance_Read().
 * @return Populated Reflectance_Data_t struct.
 */
Reflectance_Data_t Reflectance_Analyze(uint8_t mask);

/**
 * @brief Convenience helper: read sensors and return analyzed data.
 */
Reflectance_Data_t Reflectance_Sample(void);

#endif /* REFLECTANCE_H_ */
