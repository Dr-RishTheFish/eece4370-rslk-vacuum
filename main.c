/**
 * @file main.c
 * @brief EE/CE 4370 Autonomous Robotic Vacuum Cleaner - Entry Point
 *
 * Platform: TI-RSLK MAX (MSP432P401R LaunchPad @ 48 MHz)
 * Controls:
 *   Press LaunchPad S1 (P1.1) -> Start autonomous cleaning routine
 *
 * Diagnostic Mode:
 *   Set RUN_DIAG_ON_BOOT to 1 to test QTRX-8 sensors, bumpers, and encoders
 *   on the bench before running the full autonomous room routine.
 *
 * AI Disclosure: Developed with assistance from Antigravity (Gemini) for EE/CE 4370.
 */

#include "msp.h"
#include "Clock.h"
#include "LED.h"
#include "Motor.h"
#include "Reflectance.h"
#include "Tachometer.h"
#include "BumpInt.h"
#include "VacuumFSM.h"

#define RUN_DIAG_ON_BOOT  0

static void run_bench_diagnostic(void) {
    /*
     * Bench diagnostic loop:
     * - RGB LED mirrors QTRX-8 status: Green = centered, Yellow = off-center, Off = white
     * - Chassis blinkers light up if any bumper is pressed
     * - Press S1 + S2 together to exit diagnostic
     */
    while (!(UI_Button1_Pressed() && UI_Button2_Pressed())) {
        Reflectance_Data_t qtr = Reflectance_Sample();
        uint8_t bumps = BumpInt_ReadRaw();

        if (qtr.count == 0U) {
            UI_SetRGB(RGB_OFF);
        } else if (qtr.pos_01mm > -60 && qtr.pos_01mm < 60) {
            UI_SetRGB(RGB_GREEN);
        } else {
            UI_SetRGB(RGB_YELLOW);
        }

        if (bumps != 0U) {
            UI_SetBlinkers(BLINKER_FL | BLINKER_FR | BLINKER_BL | BLINKER_BR);
            BumpInt_Clear();
        } else {
            UI_SetBlinkers(0U);
        }

        Clock_Delay1ms(20U);
    }
    UI_SetRGB(RGB_OFF);
    UI_SetBlinkers(0U);
    Clock_Delay1ms(500U);
}

int main(void) {
    RunMode_t selected_mode = MODE_SAFE;

    Clock_Init48MHz();
    UI_Init();
    Motor_Init();
    Reflectance_Init();
    BumpInt_Init();
    Tachometer_Init();

    __enable_irq();

#if RUN_DIAG_ON_BOOT
    run_bench_diagnostic();
#endif

    /* Idle loop: wait for S1 (Safe) or S2 (Fast Race) */
    while (1) {
        UI_SetRGB(RGB_CYAN);
        Clock_Delay1ms(200U);
        UI_SetRGB(RGB_OFF);
        Clock_Delay1ms(200U);

        if (UI_Button1_Pressed()) {
            selected_mode = MODE_SAFE;
            UI_SetRGB(RGB_YELLOW);
            break;
        }
        if (UI_Button2_Pressed()) {
            selected_mode = MODE_FAST;
            UI_SetRGB(RGB_MAGENTA);
            break;
        }
    }

    /* Brief 1-second countdown (Yellow = Safe S1, Magenta = Fast S2) */
    Clock_Delay1ms(1000U);

    /* Run full 5-step autonomous robotic vacuum routine */
    VacuumFSM_Run(selected_mode);

    /* Stay stopped */
    Motor_Stop();
    while (1) {
        __WFI();
    }
}
