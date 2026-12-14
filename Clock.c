/**
 * @file Clock.c
 * @brief 48 MHz HFXT clock initialization and SysTick timing utilities.
 */

#include "msp.h"
#include "Clock.h"

static volatile uint32_t g_millis = 0;

void SysTick_Handler(void) {
    g_millis++;
}

void Clock_Init48MHz(void) {
    /* Hold watchdog timer */
    WDT_A->CTL = WDT_A_CTL_PW | WDT_A_CTL_HOLD;

    /* Transition to AM_LDO_VCORE1 (required for 48 MHz operation) */
    while (PCM->CTL1 & PCM_CTL1_PMR_BUSY) {
    }
    PCM->CTL0 = PCM_CTL0_KEY_VAL | PCM_CTL0_AMR__AM_LDO_VCORE1;
    while (PCM->CTL1 & PCM_CTL1_PMR_BUSY) {
    }

    /* Configure 1 Flash wait state for 48 MHz at VCORE1 */
    FLCTL->BANK0_RDCTL = (FLCTL->BANK0_RDCTL & ~FLCTL_BANK0_RDCTL_WAIT_MASK) | FLCTL_BANK0_RDCTL_WAIT_1;
    FLCTL->BANK1_RDCTL = (FLCTL->BANK1_RDCTL & ~FLCTL_BANK1_RDCTL_WAIT_MASK) | FLCTL_BANK1_RDCTL_WAIT_1;

    /* Enable PJ.2 / PJ.3 for 48 MHz HFXT crystal */
    PJ->SEL0 |= (BIT2 | BIT3);
    PJ->SEL1 &= ~(BIT2 | BIT3);

    /* Unlock CS registers */
    CS->KEY = CS_KEY_VAL;

    /* Start HFXT at 48 MHz */
    CS->CTL2 |= CS_CTL2_HFXT_EN | CS_CTL2_HFXTFREQ_6 | CS_CTL2_HFXTDRIVE;
    while (CS->IFG & CS_IFG_HFXTIFG) {
        CS->CLRIFG = CS_CLRIFG_CLR_HFXTIFG;
    }

    /* MCLK = HFXT/1 (48 MHz), HSMCLK = HFXT/2 (24 MHz), SMCLK = HFXT/4 (12 MHz), ACLK = REFO */
    CS->CTL1 = CS_CTL1_SELM__HFXTCLK |
               CS_CTL1_SELS__HFXTCLK |
               CS_CTL1_SELA__REFOCLK |
               CS_CTL1_DIVM__1 |
               CS_CTL1_DIVHS__2 |
               CS_CTL1_DIVS__4;

    /* Lock CS registers */
    CS->KEY = 0;

    /* Configure SysTick for 1 ms period at 48 MHz */
    SysTick->LOAD = 48000U - 1U;
    SysTick->VAL  = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_TICKINT_Msk   |
                    SysTick_CTRL_ENABLE_Msk;
}

uint32_t Clock_Millis(void) {
    return g_millis;
}

void Clock_Delay1us(uint32_t us) {
    /*
     * At 48 MHz, 1 us = 48 cycles.
     * Simple loop below takes ~6 cycles per iteration with -O0/-O2;
     * using SysTick->VAL gives cycle-accurate timing independent of optimization.
     */
    uint32_t cycles;
    uint32_t start;
    uint32_t now;
    uint32_t elapsed = 0;
    const uint32_t reload = SysTick->LOAD + 1U;

    if (us == 0U) {
        return;
    }

    cycles = us * 48U;
    start = SysTick->VAL;
    while (elapsed < cycles) {
        now = SysTick->VAL;
        if (now <= start) {
            elapsed += (start - now);
        } else {
            elapsed += (start + (reload - now));
        }
        start = now;
    }
}

void Clock_Delay1ms(uint32_t ms) {
    uint32_t start = g_millis;
    while ((uint32_t)(g_millis - start) < ms) {
        __WFI();
    }
}
