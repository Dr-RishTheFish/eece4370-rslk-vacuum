/**
 * @file BumpInt.c
 * @brief Port 4 ISR for immediate collision stop and obstacle event latching.
 */

#include "msp.h"
#include "Motor.h"
#include "BumpInt.h"

static volatile uint8_t g_bump_triggered = 0U;
static volatile uint8_t g_bump_mask      = 0U;

static uint8_t pack_bump_bits(uint8_t p4_val) {
    /*
     * Map P4.{0,2,3,5,6,7} (active low) into compact 6-bit active-high mask:
     * bit0 = Bump0 (P4.0) .. bit5 = Bump5 (P4.7)
     */
    uint8_t inv = (uint8_t)(~p4_val) & BUMP_PIN_MASK;
    uint8_t out = 0U;
    if (inv & BIT0) { out |= (1U << 0); }
    if (inv & BIT2) { out |= (1U << 1); }
    if (inv & BIT3) { out |= (1U << 2); }
    if (inv & BIT5) { out |= (1U << 3); }
    if (inv & BIT6) { out |= (1U << 4); }
    if (inv & BIT7) { out |= (1U << 5); }
    return out;
}

void PORT4_IRQHandler(void) {
    uint8_t status = P4->IFG & BUMP_PIN_MASK;

    if (status != 0U) {
        /* Immediately stop motors to protect gears and prevent stalling */
        Motor_Stop();

        g_bump_mask |= pack_bump_bits(P4->IN);
        g_bump_triggered = 1U;

        /* Clear interrupt flags */
        P4->IFG &= ~BUMP_PIN_MASK;
    }
}

void BumpInt_Init(void) {
    P4->SEL0 &= ~BUMP_PIN_MASK;
    P4->SEL1 &= ~BUMP_PIN_MASK;
    P4->DIR  &= ~BUMP_PIN_MASK;
    P4->REN  |=  BUMP_PIN_MASK;  /* Enable internal pull-up/down */
    P4->OUT  |=  BUMP_PIN_MASK;  /* Select pull-up (3.3V idle) */
    P4->IES  |=  BUMP_PIN_MASK;  /* Falling-edge interrupt (3.3V -> 0V) */
    P4->IFG  &= ~BUMP_PIN_MASK;
    P4->IE   |=  BUMP_PIN_MASK;

    g_bump_triggered = 0U;
    g_bump_mask      = 0U;

    /* Highest priority for collision safety */
    NVIC_SetPriority(PORT4_IRQn, 0);
    NVIC_EnableIRQ(PORT4_IRQn);
}

uint8_t BumpInt_Triggered(void) {
    return g_bump_triggered;
}

uint8_t BumpInt_GetMask(void) {
    return g_bump_mask;
}

void BumpInt_Clear(void) {
    __disable_irq();
    g_bump_triggered = 0U;
    g_bump_mask      = 0U;
    P4->IFG &= ~BUMP_PIN_MASK;
    __enable_irq();
}

uint8_t BumpInt_ReadRaw(void) {
    return pack_bump_bits(P4->IN);
}
