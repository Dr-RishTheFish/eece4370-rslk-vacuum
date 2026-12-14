/**
 * @file Motor.c
 * @brief Timer_A0 10 kHz PWM motor control for TI-RSLK MAX DRV8838 drivers.
 */

#include "msp.h"
#include "Clock.h"
#include "Motor.h"

#define PWM_PERIOD_TICKS  1200U  /* 12 MHz SMCLK / 1200 = 10 kHz */

/* DRV8838 PH (DIR) logic on TI-RSLK MAX: 0 = Forward, 1 = Reverse */
#define DIR_FWD  0U
#define DIR_REV  1U

static int16_t clamp_duty(int16_t duty) {
    if (duty > MOTOR_MAX_DUTY) {
        return MOTOR_MAX_DUTY;
    }
    if (duty < -MOTOR_MAX_DUTY) {
        return -MOTOR_MAX_DUTY;
    }
    return duty;
}

void Motor_Init(void) {
    /* Configure DIR_L (P5.4) and DIR_R (P5.5) as GPIO outputs */
    P5->SEL0 &= ~(BIT4 | BIT5);
    P5->SEL1 &= ~(BIT4 | BIT5);
    P5->DIR  |=  (BIT4 | BIT5);
    P5->OUT  &= ~(BIT4 | BIT5);

    /* Configure nSLPR (P3.6) and nSLPL (P3.7) as GPIO outputs, initially asleep (0) */
    P3->SEL0 &= ~(BIT6 | BIT7);
    P3->SEL1 &= ~(BIT6 | BIT7);
    P3->DIR  |=  (BIT6 | BIT7);
    P3->OUT  &= ~(BIT6 | BIT7);

    /* Configure PWMR (P2.6 -> TA0.3) and PWML (P2.7 -> TA0.4) */
    P2->SEL0 |=  (BIT6 | BIT7);
    P2->SEL1 &= ~(BIT6 | BIT7);
    P2->DIR  |=  (BIT6 | BIT7);

    /* Timer_A0: SMCLK (12 MHz), Up mode, 10 kHz period */
    TIMER_A0->CTL     = TIMER_A_CTL_SSEL__SMCLK | TIMER_A_CTL_MC__UP | TIMER_A_CTL_CLR;
    TIMER_A0->CCR[0]  = PWM_PERIOD_TICKS - 1U;
    TIMER_A0->CCTL[3] = TIMER_A_CCTLN_OUTMOD_7;
    TIMER_A0->CCTL[4] = TIMER_A_CCTLN_OUTMOD_7;
    TIMER_A0->CCR[3]  = 0U;
    TIMER_A0->CCR[4]  = 0U;
}

void Motor_Set(int16_t left_duty, int16_t right_duty) {
    uint16_t left_pwm;
    uint16_t right_pwm;

    left_duty  = clamp_duty(left_duty);
    right_duty = clamp_duty(right_duty);

    /* Left motor direction & magnitude */
    if (left_duty >= 0) {
        P5->OUT = (P5->OUT & ~BIT4) | (DIR_FWD ? BIT4 : 0U);
        left_pwm = (uint16_t)(((int32_t)left_duty * (int32_t)PWM_PERIOD_TICKS) / MOTOR_MAX_DUTY);
    } else {
        P5->OUT = (P5->OUT & ~BIT4) | (DIR_REV ? BIT4 : 0U);
        left_pwm = (uint16_t)(((int32_t)(-left_duty) * (int32_t)PWM_PERIOD_TICKS) / MOTOR_MAX_DUTY);
    }

    /* Right motor direction & magnitude */
    if (right_duty >= 0) {
        P5->OUT = (P5->OUT & ~BIT5) | (DIR_FWD ? BIT5 : 0U);
        right_pwm = (uint16_t)(((int32_t)right_duty * (int32_t)PWM_PERIOD_TICKS) / MOTOR_MAX_DUTY);
    } else {
        P5->OUT = (P5->OUT & ~BIT5) | (DIR_REV ? BIT5 : 0U);
        right_pwm = (uint16_t)(((int32_t)(-right_duty) * (int32_t)PWM_PERIOD_TICKS) / MOTOR_MAX_DUTY);
    }

    TIMER_A0->CCR[4] = left_pwm;
    TIMER_A0->CCR[3] = right_pwm;

    /* Wake motor drivers if non-zero duty, otherwise sleep */
    if (left_pwm > 0U) {
        P3->OUT |= BIT7;
    } else {
        P3->OUT &= ~BIT7;
    }

    if (right_pwm > 0U) {
        P3->OUT |= BIT6;
    } else {
        P3->OUT &= ~BIT6;
    }
}

void Motor_Stop(void) {
    TIMER_A0->CCR[3] = 0U;
    TIMER_A0->CCR[4] = 0U;
    P3->OUT &= ~(BIT6 | BIT7);
}

void Motor_Brake(int16_t left_duty, int16_t right_duty, uint16_t ms) {
    if (ms > 0U) {
        Motor_Set(left_duty, right_duty);
        Clock_Delay1ms(ms);
    }
    Motor_Stop();
}
