/**
 * @file Reflectance.c
 * @brief QTRX-8 line sensor acquisition and -330..+330 (0.1 mm) position integration.
 */

#include "msp.h"
#include "Clock.h"
#include "Reflectance.h"

/*
 * Sensor pitch is ~9.5 mm across ~66 mm total span.
 * Bit 0 (P7.0, robot's right) -> -330 (0.1 mm)
 * Bit 7 (P7.7, robot's left)  -> +330 (0.1 mm)
 */
static const int32_t kSensorWeights[8] = {
    -330, -236, -141, -47, 47, 141, 236, 330
};

void Reflectance_Init(void) {
    /* CTRL EVEN (P5.3) as output LOW */
    P5->SEL0 &= ~BIT3;
    P5->SEL1 &= ~BIT3;
    P5->DIR  |=  BIT3;
    P5->OUT  &= ~BIT3;

    /* CTRL ODD (P9.2) as output LOW */
    P9->SEL0 &= ~BIT2;
    P9->SEL1 &= ~BIT2;
    P9->DIR  |=  BIT2;
    P9->OUT  &= ~BIT2;

    /* P7.0..P7.7 as GPIO inputs initially */
    P7->SEL0 = 0x00U;
    P7->SEL1 = 0x00U;
    P7->DIR  = 0x00U;
}

uint8_t Reflectance_Read(uint32_t wait_us) {
    uint8_t result;

    /* 1. Turn on both EVEN and ODD IR emitters */
    P5->OUT |= BIT3;
    P9->OUT |= BIT2;

    /* 2. Charge QTRX-8 capacitors: set P7.0..P7.7 output HIGH for 10 us */
    P7->DIR = 0xFFU;
    P7->OUT = 0xFFU;
    Clock_Delay1us(10U);

    /* 3. Switch P7.0..P7.7 to input and wait for white surfaces to discharge */
    P7->DIR = 0x00U;
    Clock_Delay1us(wait_us);

    /* 4. Read digital levels (1 = slow discharge = black, 0 = fast = white) */
    result = P7->IN;

    /* 5. Turn off IR emitters to conserve battery */
    P5->OUT &= ~BIT3;
    P9->OUT &= ~BIT2;

    return result;
}

Reflectance_Data_t Reflectance_Analyze(uint8_t mask) {
    Reflectance_Data_t data;
    int32_t sum = 0;
    uint8_t cnt = 0U;
    uint8_t i;

    data.mask = mask;
    for (i = 0U; i < 8U; i++) {
        if (mask & (1U << i)) {
            sum += kSensorWeights[i];
            cnt++;
        }
    }

    data.count = cnt;
    if (cnt > 0U) {
        data.pos_01mm = sum / (int32_t)cnt;
    } else {
        data.pos_01mm = 0;
    }
    return data;
}

Reflectance_Data_t Reflectance_Sample(void) {
    uint8_t mask = Reflectance_Read(QTR_READ_WAIT_US);
    return Reflectance_Analyze(mask);
}
