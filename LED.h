/**
 * @file LED.h
 * @brief LaunchPad RGB LED, LaunchPad S1/S2 pushbuttons, and TI-RSLK MAX
 *        chassis blinker LEDs.
 *
 * Pin Assignments (TI-RSLK MAX User Guide SEKP166, p. 16):
 *   LaunchPad S1 (P1.1), S2 (P1.4) - active low with internal pull-up
 *   LaunchPad RGB: Red (P2.0), Green (P2.1), Blue (P2.2)
 *   Chassis Blinkers:
 *     Front Left  Yellow: P8.0
 *     Front Right Yellow: P8.5
 *     Back Left   Red:    P8.6
 *     Back Right  Red:    P8.7
 */

#ifndef LED_H_
#define LED_H_

#include <stdint.h>

#define RGB_OFF     0x00
#define RGB_RED     0x01
#define RGB_GREEN   0x02
#define RGB_YELLOW  0x03
#define RGB_BLUE    0x04
#define RGB_MAGENTA 0x05
#define RGB_CYAN    0x06
#define RGB_WHITE   0x07

#define BLINKER_FL  (1U << 0)  /* P8.0 */
#define BLINKER_FR  (1U << 5)  /* P8.5 */
#define BLINKER_BL  (1U << 6)  /* P8.6 */
#define BLINKER_BR  (1U << 7)  /* P8.7 */

void UI_Init(void);
void UI_SetRGB(uint8_t color);
void UI_SetBlinkers(uint8_t mask);

/**
 * @brief Non-zero if S1 (P1.1) is pressed.
 */
uint8_t UI_Button1_Pressed(void);

/**
 * @brief Non-zero if S2 (P1.4) is pressed.
 */
uint8_t UI_Button2_Pressed(void);

#endif /* LED_H_ */
