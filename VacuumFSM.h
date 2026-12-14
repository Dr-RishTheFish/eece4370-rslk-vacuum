/**
 * @file VacuumFSM.h
 * @brief Autonomous robotic vacuum cleaner finite state machine (EE/CE 4370).
 */

#ifndef VACUUMFSM_H_
#define VACUUMFSM_H_

#include <stdint.h>

typedef enum {
    MODE_SAFE = 0,  /**< S1: Slow, steady verification mode */
    MODE_FAST = 1   /**< S2: High-speed competition mode */
} RunMode_t;

typedef enum {
    STATE_IDLE = 0,
    STATE_FIND_BOUNDARY,
    STATE_ALIGN_FIRST_LINE,
    STATE_FOLLOW_EDGE_TO_CORNER,
    STATE_SWEEP_FIRST_EDGE,
    STATE_SWEEP_PASS,
    STATE_BOUNDARY_ADVANCE,
    STATE_FINAL_EDGE_FOLLOW,
    STATE_DONE
} VacuumState_t;

/**
 * @brief Run the autonomous vacuum state machine in the selected speed mode.
 *        Blocks until STATE_DONE is reached.
 * @param mode MODE_SAFE (S1) or MODE_FAST (S2).
 */
void VacuumFSM_Run(RunMode_t mode);

#endif /* VACUUMFSM_H_ */
