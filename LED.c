/**
 * @file LED.c
 * @brief LaunchPad UI buttons, RGB LED, and TI-RSLK MAX chassis blinkers.
 */

#include "msp.h"
#include "LED.h"

void UI_Init(void) {
    /* S1 (P1.1) and S2 (P1.4) as inputs with pull-ups */
    P1->SEL0 &= ~(BIT1 | BIT4);
    P1->SEL1 &= ~(BIT1 | BIT4);
    P1->DIR  &= ~(BIT1 | BIT4);
    P1->REN  |=  (BIT1 | BIT4);
    P1->OUT  |=  (BIT1 | BIT4);

    /* LaunchPad RGB LED: P2.0 (R), P2.1 (G), P2.2 (B) */
    P2->SEL0 &= ~(BIT0 | BIT1 | BIT2);
    P2->SEL1 &= ~(BIT0 | BIT1 | BIT2);
    P2->DIR  |=  (BIT0 | BIT1 | BIT2);
    P2->OUT  &= ~(BIT0 | BIT1 | BIT2);

    /* Chassis Blinkers: P8.0 (FL), P8.5 (FR), P8.6 (BL), P8.7 (BR) */
    P8->SEL0 &= ~(BIT0 | BIT5 | BIT6 | BIT7);
    P8->SEL1 &= ~(BIT0 | BIT5 | BIT6 | BIT7);
    P8->DIR  |=  (BIT0 | BIT5 | BIT6 | BIT7);
    P8->OUT  &= ~(BIT0 | BIT5 | BIT6 | BIT7);
}

void UI_SetRGB(uint8_t color) {
    P2->OUT = (P2->OUT & ~(BIT0 | BIT1 | BIT2)) | (color & 0x07U);
}

void UI_SetBlinkers(uint8_t mask) {
    const uint8_t valid = BIT0 | BIT5 | BIT6 | BIT7;
    P8->OUT = (P8->OUT & ~valid) | (mask & valid);
}

uint8_t UI_Button1_Pressed(void) {
    return ((P1->IN & BIT1) == 0U) ? 1U : 0U;
}

uint8_t UI_Button2_Pressed(void) {
    return ((P1->IN & BIT4) == 0U) ? 1U : 0U;
}
