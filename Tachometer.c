/**
 * @file Tachometer.c
 * @brief Port 5 encoder interrupt counters and closed-loop straight/turn primitives.
 */

#include "msp.h"
#include "Clock.h"
#include "Motor.h"
#include "BumpInt.h"
#include "Tachometer.h"

static volatile int32_t g_left_ticks  = 0;
static volatile int32_t g_right_ticks = 0;

void PORT5_IRQHandler(void) {
    uint8_t status = P5->IFG;

    /* Right Encoder B (P5.0) rising edge -> check Right Encoder A (P10.4) */
    if (status & BIT0) {
        if (P10->IN & BIT4) {
            g_right_ticks--;
        } else {
            g_right_ticks++;
        }
        P5->IFG &= ~BIT0;
    }

    /* Left Encoder B (P5.2) rising edge -> check Left Encoder A (P10.5) */
    if (status & BIT2) {
        if (P10->IN & BIT5) {
            g_left_ticks++;
        } else {
            g_left_ticks--;
        }
        P5->IFG &= ~BIT2;
    }
}

void Tachometer_Init(void) {
    /* P10.4 (ERA) and P10.5 (ELA) as GPIO inputs */
    P10->SEL0 &= ~(BIT4 | BIT5);
    P10->SEL1 &= ~(BIT4 | BIT5);
    P10->DIR  &= ~(BIT4 | BIT5);

    /* P5.0 (ERB) and P5.2 (ELB) as GPIO inputs with rising-edge interrupts */
    P5->SEL0 &= ~(BIT0 | BIT2);
    P5->SEL1 &= ~(BIT0 | BIT2);
    P5->DIR  &= ~(BIT0 | BIT2);
    P5->IES  &= ~(BIT0 | BIT2);  /* 0 = rising edge */
    P5->IFG  &= ~(BIT0 | BIT2);
    P5->IE   |=  (BIT0 | BIT2);

    NVIC_SetPriority(PORT5_IRQn, 2);
    NVIC_EnableIRQ(PORT5_IRQn);
}

void Tachometer_Reset(void) {
    __disable_irq();
    g_left_ticks  = 0;
    g_right_ticks = 0;
    __enable_irq();
}

void Tachometer_GetTicks(int32_t *left_out, int32_t *right_out) {
    __disable_irq();
    if (left_out) {
        *left_out = g_left_ticks;
    }
    if (right_out) {
        *right_out = g_right_ticks;
    }
    __enable_irq();
}

static int32_t iabs32(int32_t v) {
    return (v >= 0) ? v : -v;
}

uint8_t Tachometer_DriveStraight(int32_t target_ticks, uint16_t speed_duty, uint8_t abort_on_bump) {
    int32_t abs_target = iabs32(target_ticks);
    int8_t dir = (target_ticks >= 0) ? 1 : -1;
    uint32_t start_ms = Clock_Millis();
    int32_t err_sum = 0;

    Tachometer_Reset();

    while (1) {
        int32_t l_ticks, r_ticks;
        int32_t l_abs, r_abs, avg_abs, sync_err, adj, max_adj;

        if (abort_on_bump && BumpInt_Triggered()) {
            Motor_Stop();
            return 0U;
        }

        /* Safety stall timeout (4 seconds max for any bounded segment) */
        if ((uint32_t)(Clock_Millis() - start_ms) > 4000U) {
            Motor_Stop();
            return 0U;
        }

        Tachometer_GetTicks(&l_ticks, &r_ticks);
        l_abs = iabs32(l_ticks);
        r_abs = iabs32(r_ticks);
        avg_abs = (l_abs + r_abs) / 2;

        if (avg_abs >= abs_target) {
            break;
        }

        /* Sign-safe bounded PI wheel sync (+/-25% max) */
        sync_err = l_abs - r_abs;
        err_sum += sync_err;
        if (err_sum > 100) { err_sum = 100; }
        if (err_sum < -100) { err_sum = -100; }
        adj = (4 * sync_err) + (err_sum / 6);
        max_adj = (int32_t)speed_duty / 4;
        if (adj > max_adj) { adj = max_adj; }
        if (adj < -max_adj) { adj = -max_adj; }

        Motor_Set((int16_t)(dir * ((int32_t)speed_duty - adj)),
                  (int16_t)(dir * ((int32_t)speed_duty + adj)));

        Clock_Delay1ms(5U);
    }

    Motor_Stop();
    return 1U;
}

void Tachometer_TurnTicks(int32_t turn_ticks, uint16_t speed_duty) {
    int32_t abs_target = iabs32(turn_ticks);
    int32_t slow_thresh = (abs_target * 3) / 4;  /* Decelerate for final 25% */
    /* turn_ticks > 0 => LEFT (CCW): Left wheel backward, Right wheel forward */
    int8_t l_dir = (turn_ticks >= 0) ? -1 : 1;
    int8_t r_dir = -l_dir;
    uint16_t slow_duty = (speed_duty > 130U) ? 130U : speed_duty;
    uint8_t slowed = 0U;
    uint32_t start_ms = Clock_Millis();

    Tachometer_Reset();
    Motor_Set((int16_t)(l_dir * (int32_t)speed_duty),
              (int16_t)(r_dir * (int32_t)speed_duty));

    while (1) {
        int32_t l_ticks, r_ticks;
        int32_t avg_abs;

        if ((uint32_t)(Clock_Millis() - start_ms) > 3500U) {
            break;
        }

        Tachometer_GetTicks(&l_ticks, &r_ticks);
        avg_abs = (iabs32(l_ticks) + iabs32(r_ticks)) / 2;

        if (avg_abs >= abs_target) {
            break;
        }

        if (!slowed && avg_abs >= slow_thresh && slow_duty < speed_duty) {
            slowed = 1U;
            Motor_Set((int16_t)(l_dir * (int32_t)slow_duty),
                      (int16_t)(r_dir * (int32_t)slow_duty));
        }

        Clock_Delay1ms(5U);
    }

    if (speed_duty > 170U) {
        Motor_Brake((int16_t)(-l_dir * 110), (int16_t)(-r_dir * 110), 15U);
    } else {
        Motor_Stop();
    }
}
