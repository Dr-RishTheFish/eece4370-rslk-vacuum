/**
 * @file Tachometer.h
 * @brief Hall-effect wheel encoder odometry and closed-loop motion primitives.
 *
 * Pin Assignments (TI-RSLK MAX User Guide SEKP166, p. 16):
 *   Left  Encoder: A = P10.5, B = P5.2 (Port 5 rising-edge interrupt)
 *   Right Encoder: A = P10.4, B = P5.0 (Port 5 rising-edge interrupt)
 *
 * Geometry (TI-RSLK MAX / Pololu Romi):
 *   Wheel diameter ~70 mm (circumference ~219.9 mm), 360 rising edges/rev on B
 *   -> ~1.637 ticks/mm (~0.611 mm/tick)
 *   Track width ~140 mm -> 90 deg in-place turn arc ~110 mm -> ~180 ticks/wheel
 */

#ifndef TACHOMETER_H_
#define TACHOMETER_H_

#include <stdint.h>

/* ============================================================================
 * CALIBRATION CONSTANTS (tune on your physical floor & battery pack)
 * ========================================================================== */
#define TICKS_ONE_WIDTH    96    /* ~58-60 mm advance (1 QTRX-8 sensor width with slight overlap) */
#define TICKS_BACKUP       40    /* ~24 mm backup after hitting obstacle */
#define TICKS_90_DEG       180   /* Wheel ticks per wheel for 90-degree in-place turn */
#define TICKS_180_DEG      360   /* Wheel ticks per wheel for 180-degree in-place turn */
#define TICKS_PASS_LINE    25    /* ~15 mm forward nudge to clear line center */

/**
 * @brief Initialize Port 5 interrupts and Port 10 direction inputs for encoders.
 */
void Tachometer_Init(void);

/**
 * @brief Reset both wheel tick counters to zero.
 */
void Tachometer_Reset(void);

/**
 * @brief Read current signed wheel tick counts atomically.
 */
void Tachometer_GetTicks(int32_t *left_out, int32_t *right_out);

/**
 * @brief Drive straight for a target number of ticks using closed-loop wheel sync.
 *        Positive ticks = forward, negative ticks = reverse.
 * @param target_ticks Signed tick distance.
 * @param speed_duty   Base PWM magnitude (0..1000).
 * @param abort_on_bump If non-zero, aborts immediately if BumpInt_Triggered() is set.
 * @return 1 if completed, 0 if aborted by bump or timeout.
 */
uint8_t Tachometer_DriveStraight(int32_t target_ticks, uint16_t speed_duty, uint8_t abort_on_bump);

/**
 * @brief Execute an in-place differential turn by a calibrated tick count.
 * @param turn_ticks Positive = turn LEFT (CCW), negative = turn RIGHT (CW).
 * @param speed_duty Turn PWM magnitude (0..1000).
 */
void Tachometer_TurnTicks(int32_t turn_ticks, uint16_t speed_duty);

#endif /* TACHOMETER_H_ */
