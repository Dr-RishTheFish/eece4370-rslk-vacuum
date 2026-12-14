/**
 * @file VacuumFSM.c
 * @brief Autonomous robotic vacuum state machine, clamped PD line follower,
 *        boustrophedon sweep, obstacle 180-turn, and opposite-edge stop.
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

typedef struct {
    uint16_t search_speed;
    uint16_t follow_speed;
    uint16_t sweep_speed;
    uint16_t turn_speed;
    int32_t  pd_kp_x100;
    int32_t  pd_kd_x100;
    int32_t  pass_line_ticks;
    uint16_t brake_ms;
} SpeedProfile_t;

static const SpeedProfile_t kProfiles[2] = {
    /* MODE_SAFE (S1): search, follow, sweep, turn, kp, kd, pass_ticks, brake_ms */
    { 160U, 150U, 160U, 155U, 26, 115, TICKS_PASS_LINE, 0U },
    /* MODE_FAST (S2): fast straightaways + active braking & momentum-compensated nudges */
    { 280U, 230U, 320U, 210U, 38, 175, 10, 22U }
};

/* Debounced corner threshold: 5+ sensors black, or 4 outer sensors on turn side */
#define CORNER_SENSOR_MIN   5U
#define CORNER_DEBOUNCE_CNT 2U

/* Line-hit threshold at end of a sweep pass */
#define LINE_HIT_MIN        2U
#define LINE_DEBOUNCE_CNT   2U

/* Minimum ticks to travel into a sweep pass before arming far-boundary detection */
#define SWEEP_ARM_TICKS     60

static int32_t iabs32(int32_t v) {
    return (v >= 0) ? v : -v;
}

/**
 * @brief Sign-safe closed-loop straight-line heading hold using encoder magnitudes.
 */
static void drive_straight_step(uint16_t speed, int32_t *err_sum) {
    int32_t l_t, r_t, l_abs, r_abs, sync_err, adj, max_adj;

    Tachometer_GetTicks(&l_t, &r_t);
    l_abs = iabs32(l_t);
    r_abs = iabs32(r_t);

    sync_err = l_abs - r_abs;
    *err_sum += sync_err;
    if (*err_sum > 100) { *err_sum = 100; }
    if (*err_sum < -100) { *err_sum = -100; }

    adj = (4 * sync_err) + (*err_sum / 6);
    max_adj = (int32_t)speed / 4;
    if (adj > max_adj) { adj = max_adj; }
    if (adj < -max_adj) { adj = -max_adj; }

    Motor_Set((int16_t)((int32_t)speed - adj), (int16_t)((int32_t)speed + adj));
}

/**
 * @brief Detect a 90-degree L-corner on a 30 mm line (5+ sensors black,
 *        or all 4 outer sensors on the turn side black).
 */
static uint8_t is_corner(const Reflectance_Data_t *data, int32_t turn_sign) {
    if (data->count >= CORNER_SENSOR_MIN) {
        return 1U;
    }
    if (turn_sign >= 0) {
        if ((data->mask & 0xF0U) == 0xF0U) {
            return 1U;
        }
    } else {
        if ((data->mask & 0x0FU) == 0x0FU) {
            return 1U;
        }
    }
    return 0U;
}

/**
 * @brief Low-wobble PD line-following step:
 *        - Small center deadband (|err| <= 48) stops micro-wiggling on the 30 mm tape
 *        - Strong D-term damping + +/-65% steering clamp prevents overshooting
 */
static void follow_line_step(const Reflectance_Data_t *data,
                             const SpeedProfile_t *cfg,
                             int32_t *prev_err) {
    int32_t err = data->pos_01mm;  /* -330 (right) to +330 (left) */
    int32_t deriv;
    int32_t turn_adj;
    int32_t max_adj;

    if (err >= -48 && err <= 48) {
        err = 0;
    }

    deriv = err - *prev_err;
    *prev_err = err;

    turn_adj = ((cfg->pd_kp_x100 * err) + (cfg->pd_kd_x100 * deriv)) / 100;
    max_adj = ((int32_t)cfg->follow_speed * 65) / 100;
    if (turn_adj > max_adj) {
        turn_adj = max_adj;
    } else if (turn_adj < -max_adj) {
        turn_adj = -max_adj;
    }

    Motor_Set((int16_t)((int32_t)cfg->follow_speed - turn_adj),
              (int16_t)((int32_t)cfg->follow_speed + turn_adj));
}

/**
 * @brief Handle a latched obstacle bumper interrupt: back up and turn 180 deg.
 */
static void handle_obstacle_180(const SpeedProfile_t *cfg) {
    Motor_Stop();
    UI_SetRGB(RGB_RED);
    UI_SetBlinkers(BLINKER_BL | BLINKER_BR);
    Clock_Delay1ms(80U);

    /* Back up slightly so front bumper clears the obstacle */
    Tachometer_DriveStraight(-TICKS_BACKUP, cfg->turn_speed, 0U);
    Clock_Delay1ms(40U);

    /* Perform 180-degree turnaround */
    Tachometer_TurnTicks(TICKS_180_DEG, cfg->turn_speed);
    Clock_Delay1ms(40U);

    BumpInt_Clear();
    UI_SetBlinkers(0U);
}

/**
 * @brief Follow a boundary line using PD control until a debounced corner (6+ sensors) is seen.
 * @return 1 when corner reached.
 */
static uint8_t follow_until_corner(const SpeedProfile_t *cfg,
                                   uint32_t min_travel_ticks,
                                   int32_t expected_turn_sign) {
    int32_t prev_err = 0;
    uint8_t corner_hits = 0U;
    int32_t l_ticks, r_ticks;

    Tachometer_Reset();

    while (1) {
        Reflectance_Data_t data = Reflectance_Sample();

        if (BumpInt_Triggered()) {
            handle_obstacle_180(cfg);
            Tachometer_Reset();
            prev_err = 0;
            corner_hits = 0U;
            continue;
        }

        Tachometer_GetTicks(&l_ticks, &r_ticks);
        if (((iabs32(l_ticks) + iabs32(r_ticks)) / 2) >= (int32_t)min_travel_ticks) {
            if (is_corner(&data, expected_turn_sign)) {
                corner_hits++;
                if (corner_hits >= CORNER_DEBOUNCE_CNT) {
                    Motor_Stop();
                    return 1U;
                }
            } else {
                corner_hits = 0U;
            }
        }

        if (data.count > 0U) {
            follow_line_step(&data, cfg, &prev_err);
        } else {
            if (prev_err >= 0) {
                Motor_Set((int16_t)(cfg->follow_speed / 3U), (int16_t)cfg->follow_speed);
            } else {
                Motor_Set((int16_t)cfg->follow_speed, (int16_t)(cfg->follow_speed / 3U));
            }
        }
        Clock_Delay1ms(6U);
    }
}

void VacuumFSM_Run(RunMode_t mode) {
    const SpeedProfile_t *cfg = &kProfiles[(mode == MODE_FAST) ? 1U : 0U];
    VacuumState_t state = STATE_FIND_BOUNDARY;
    uint32_t sweep_pass_idx = 0U;
    int32_t turn_sign = 1;  /* +1 = LEFT (CCW), -1 = RIGHT (CW) */

    BumpInt_Clear();

    while (state != STATE_DONE) {
        switch (state) {

        case STATE_FIND_BOUNDARY: {
            /* Step 1: Drive straight with encoder heading hold until black line is found */
            int32_t err_sum = 0;
            UI_SetRGB(RGB_BLUE);
            Tachometer_Reset();

            while (1) {
                Reflectance_Data_t data = Reflectance_Sample();

                if (BumpInt_Triggered()) {
                    handle_obstacle_180(cfg);
                    UI_SetRGB(RGB_BLUE);
                    Tachometer_Reset();
                    err_sum = 0;
                    continue;
                }

                if (data.count >= 1U) {
                    Motor_Brake(-140, -140, cfg->brake_ms);
                    Clock_Delay1ms(25U);
                    state = STATE_ALIGN_FIRST_LINE;
                    break;
                }

                drive_straight_step(cfg->search_speed, &err_sum);
                Clock_Delay1ms(5U);
            }
            break;
        }

        case STATE_ALIGN_FIRST_LINE: {
            /*
             * Step 2a: Nudge over line and turn LEFT to follow boundary CCW.
             * Rotate at least 45 deg, then continue rotating left until center
             * sensors (BIT3 or BIT4) lock onto the line (up to 135 deg max).
             */
            int32_t l_t, r_t;
            UI_SetRGB(RGB_YELLOW);
            UI_SetBlinkers(BLINKER_FL);

            Tachometer_DriveStraight(cfg->pass_line_ticks / 2, cfg->turn_speed, 0U);
            Tachometer_TurnTicks(TICKS_90_DEG / 2, cfg->turn_speed);

            Tachometer_Reset();
            /* Rotate at controlled 160 duty so BIT3|BIT4 lock-on never overshoots */
            Motor_Set(-160, 160);
            while (1) {
                Reflectance_Data_t data = Reflectance_Sample();
                Tachometer_GetTicks(&l_t, &r_t);
                if ((data.mask & (BIT3 | BIT4)) != 0U) {
                    break;
                }
                if (((iabs32(l_t) + iabs32(r_t)) / 2) >= TICKS_90_DEG) {
                    break;
                }
                Clock_Delay1ms(5U);
            }
            Motor_Stop();
            UI_SetBlinkers(0U);
            state = STATE_FOLLOW_EDGE_TO_CORNER;
            break;
        }

        case STATE_FOLLOW_EDGE_TO_CORNER: {
            /* Step 2b: Follow initial boundary CCW until corner is detected */
            UI_SetRGB(RGB_CYAN);
            follow_until_corner(cfg, 40U, 1);

            /* Step 3a: Turn LEFT 90 deg at corner onto perpendicular boundary */
            UI_SetBlinkers(BLINKER_FL);
            Tachometer_DriveStraight(cfg->pass_line_ticks, cfg->turn_speed, 0U);
            Tachometer_TurnTicks(+TICKS_90_DEG, cfg->turn_speed);
            UI_SetBlinkers(0U);

            sweep_pass_idx = 0U;
            state = STATE_SWEEP_FIRST_EDGE;
            break;
        }

        case STATE_SWEEP_FIRST_EDGE: {
            /* Step 3b: Follow perpendicular boundary line to its corner */
            UI_SetRGB(RGB_MAGENTA);
            follow_until_corner(cfg, 60U, 1);
            state = STATE_BOUNDARY_ADVANCE;
            break;
        }

        case STATE_SWEEP_PASS: {
            /*
             * Step 3c & Step 4: Sweep straight across room interior with heading hold.
             * - On bumper interrupt: back up, turn 180 deg, toggle pass parity, resume.
             * - On boundary line hit: stop and advance 1 sensor width along boundary.
             */
            uint8_t line_hits = 0U;
            int32_t l_t, r_t;
            int32_t err_sum = 0;

            UI_SetRGB(RGB_WHITE);
            Tachometer_Reset();

            while (1) {
                Reflectance_Data_t data;
                int32_t avg_ticks;

                if (BumpInt_Triggered()) {
                    handle_obstacle_180(cfg);
                    /* Flip pass parity so the upcoming boundary turn still heads into uncleaned space */
                    sweep_pass_idx ^= 1U;
                    UI_SetRGB(RGB_WHITE);
                    Tachometer_Reset();
                    line_hits = 0U;
                    err_sum = 0;
                    continue;
                }

                Tachometer_GetTicks(&l_t, &r_t);
                avg_ticks = (iabs32(l_t) + iabs32(r_t)) / 2;

                if (avg_ticks >= SWEEP_ARM_TICKS) {
                    data = Reflectance_Sample();
                    if (data.count >= LINE_HIT_MIN) {
                        line_hits++;
                        if (line_hits >= LINE_DEBOUNCE_CNT) {
                            Motor_Brake(-140, -140, cfg->brake_ms);
                            state = STATE_BOUNDARY_ADVANCE;
                            break;
                        }
                    } else {
                        line_hits = 0U;
                    }
                }

                drive_straight_step(cfg->sweep_speed, &err_sum);
                Clock_Delay1ms(6U);
            }
            break;
        }

        case STATE_BOUNDARY_ADVANCE: {
            /*
             * Turn 90 deg toward uncleaned room interior, advance 1 sensor width (~60 mm).
             * If opposite corner (5+ sensors or outer 4 black) is seen during advance -> Step 5!
             */
            int32_t prev_err = 0;
            uint8_t corner_hits = 0U;
            uint8_t found_opposite = 0U;
            int32_t l_t, r_t;

            UI_SetRGB(RGB_YELLOW);
            turn_sign = ((sweep_pass_idx & 1U) == 0U) ? 1 : -1;
            UI_SetBlinkers((turn_sign > 0) ? BLINKER_FL : BLINKER_FR);

            Tachometer_DriveStraight(cfg->pass_line_ticks, cfg->turn_speed, 0U);
            Tachometer_TurnTicks(turn_sign * TICKS_90_DEG, cfg->turn_speed);

            /* Advance 1 line-sensor-array width along the boundary */
            Tachometer_Reset();
            while (1) {
                Reflectance_Data_t data = Reflectance_Sample();
                int32_t avg_ticks;

                if (BumpInt_Triggered()) {
                    /* If an obstacle is right at the edge, back up and treat as boundary */
                    handle_obstacle_180(cfg);
                    break;
                }

                Tachometer_GetTicks(&l_t, &r_t);
                avg_ticks = (iabs32(l_t) + iabs32(r_t)) / 2;

                /* Check for opposite room corner after clearing initial turn */
                if (avg_ticks >= 25) {
                    if (is_corner(&data, turn_sign)) {
                        corner_hits++;
                        if (corner_hits >= CORNER_DEBOUNCE_CNT) {
                            found_opposite = 1U;
                            break;
                        }
                    } else {
                        corner_hits = 0U;
                    }
                }

                if (avg_ticks >= TICKS_ONE_WIDTH) {
                    break;
                }

                if (data.count > 0U) {
                    follow_line_step(&data, cfg, &prev_err);
                } else {
                    Motor_Set((int16_t)cfg->follow_speed, (int16_t)cfg->follow_speed);
                }
                Clock_Delay1ms(6U);
            }
            Motor_Stop();

            if (found_opposite) {
                /* Step 5: Turn 90 deg onto final opposite boundary */
                Tachometer_DriveStraight(cfg->pass_line_ticks, cfg->turn_speed, 0U);
                Tachometer_TurnTicks(turn_sign * TICKS_90_DEG, cfg->turn_speed);
                UI_SetBlinkers(0U);
                state = STATE_FINAL_EDGE_FOLLOW;
            } else {
                /* Turn 90 deg into next interior sweep pass */
                Tachometer_TurnTicks(turn_sign * TICKS_90_DEG, cfg->turn_speed);
                UI_SetBlinkers(0U);
                sweep_pass_idx++;
                state = STATE_SWEEP_PASS;
            }
            break;
        }

        case STATE_FINAL_EDGE_FOLLOW: {
            /* Step 5: Follow the final opposite boundary to its corner and stop */
            UI_SetRGB(RGB_GREEN);
            follow_until_corner(cfg, 60U, turn_sign);
            Motor_Stop();
            state = STATE_DONE;
            break;
        }

        default:
            Motor_Stop();
            state = STATE_DONE;
            break;
        }
    }

    /* Completion indicator */
    Motor_Stop();
    UI_SetRGB(RGB_GREEN);
    UI_SetBlinkers(BLINKER_FL | BLINKER_FR | BLINKER_BL | BLINKER_BR);
}
