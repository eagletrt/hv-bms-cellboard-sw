/*!
 * \file cellboard-fsm-api.c
 * \date 2026-12-24
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Main cellboard FSM that handles all the operations of the BMS
 */

#include "cellboard-fsm-api.h"

#include <stddef.h>

#include "bal-api.h"
#include "cellboard-conf.h"
#include "cellboard-faults-api.h"
#include "cellboard-fsm.h"
#include "cellboard-watchdogs-api.h"
#include "eagletrt-api.h"
#include "eagletrt-fsm-api.h"
#include "flash-control-api.h"
#include "post-api.h"
#include "serializer-tasks-api.h"
#include "serializer-tasks.h"

/*! \brief Handler of the cellboard FSM */
EAGLETRT_STATIC struct FSMHandler cellboard_fsm_handler;

/*! \brief Watchdog that times out when no fault has been set for CELLBOARD_FSM_EXIT_TIMEOUT_MS in the FATAL state */
EAGLETRT_STATIC struct Watchdog fsm_exit_fatal_watchdog;

/*!
 * \brief Callback of the watchdog used to exit from the FATAL state
 *
 * \details Does nothing, the FATAL state checks by itself if the watchdog has timed out so that the
 * callback doesn't call a transition outside of the fsm intended structure
 *
 * \param[in] context Unused
 */
EAGLETRT_STATIC void prv_cellboard_fsm_exit_fatal_callback(void *context) {
    EAGLETRT_API_UNUSED(context);
}

/*! \brief Human-readable names of the states, indexed by \ref CellboardFsmState */
EAGLETRT_STATIC const char *const cellboard_fsm_state_names[CELLBOARD_FSM_STATE_COUNT] = {
    [CELLBOARD_FSM_STATE_INIT] = "init",
    [CELLBOARD_FSM_STATE_IDLE] = "idle",
    [CELLBOARD_FSM_STATE_FATAL] = "fatal",
    [CELLBOARD_FSM_STATE_FLASH] = "flash",
    [CELLBOARD_FSM_STATE_BALANCING] = "balancing",
};

/*!
 * \brief Initialize the modules and run the Power-On Self Test
 *
 * \param[in] data A pointer to the struct PostInitData used by the POST, the POST fails if it is NULL
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_init(void *data) {
    // Run the Power On Self Test
    const enum PostReturnCode status = (data == NULL) ? POST_RC_NULL_POINTER : post_api_run(*(struct PostInitData *)data);

    // An error sets CELLBOARD_FAULTS_WATCHDOGS
    EAGLETRT_API_UNUSED(cellboard_watchdogs_api_init_watchdog(&fsm_exit_fatal_watchdog, CELLBOARD_FSM_EXIT_TIMEOUT_MS, prv_cellboard_fsm_exit_fatal_callback, NULL));

    switch (status) {
        case POST_RC_OK:
            break;
        default:
            EAGLETRT_API_UNUSED(cellboard_faults_api_set(CELLBOARD_FAULTS_POST_FAILED));
            EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_FATAL));
            break;
    }
}

/*!
 * \brief Wait for a request
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_idle(void *data) {
    EAGLETRT_API_UNUSED(data);

    if (cellboard_faults_api_has_faults()) {
        EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_FATAL));
        return;
    }
    if (flash_api_is_flashing()) {
        EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_FLASH));
        return;
    }
    if (bal_api_is_ready()) {
        EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_BALANCING));
    }
}

/*!
 * \brief Wait for the faults to be cleared or for a flash request
 *
 * \details Goes back to IDLE when no fault has been set for CELLBOARD_FSM_EXIT_TIMEOUT_MS.
 * Faults that are never reset, like CELLBOARD_FAULTS_POST_FAILED, keep the FSM in this state
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_fatal(void *data) {
    EAGLETRT_API_UNUSED(data);

    if (cellboard_faults_api_has_faults()) {
        cellboard_watchdogs_api_restart(&fsm_exit_fatal_watchdog);
    }

    if (!cellboard_faults_api_has_faults() && cellboard_watchdogs_api_is_timed_out(&fsm_exit_fatal_watchdog)) {
        EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_IDLE));
        return;
    }
}

/*!
 * \brief Run the flash procedure
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_flash(void *data) {
    EAGLETRT_API_UNUSED(data);

    // display cute animation on the leds

    if (!flash_api_is_flashing()) {
        EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_IDLE));
    }
}

/*!
 * \brief Balance the cells
 *
 * \details The discharge and cooldown phases are handled by the balancing module
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_balancing(void *data) {
    EAGLETRT_API_UNUSED(data);

    if (cellboard_faults_api_has_faults()) {
        EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_FATAL));
        return;
    }

    // Returned both when the mainboard requests the stop and when it stops sending the request
    if (bal_routine() == BAL_TIMEOUT) {
        EAGLETRT_API_UNUSED(fsm_api_transition_to(&cellboard_fsm_handler, CELLBOARD_FSM_STATE_IDLE));
    }
}

/*!
 * \brief Transition function called from IDLE or FATAL to FLASH
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_start_flash_procedure(void *data) {
    EAGLETRT_API_UNUSED(data);

    serializer_tasks_api_suppress_comms(SERIALIZER_TASKS_PRIORITY_LOW, true);
}

/*!
 * \brief Transition function called from FLASH to IDLE
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_stop_flash_procedure(void *data) {
    EAGLETRT_API_UNUSED(data);

    serializer_tasks_api_suppress_comms(SERIALIZER_TASKS_PRIORITY_LOW, false);
}

/*!
 * \brief Transition function called from IDLE to BALANCING
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_start_balancing(void *data) {
    EAGLETRT_API_UNUSED(data);

    EAGLETRT_API_UNUSED(bal_api_start());
}

/*!
 * \brief Transition function called from BALANCING to IDLE
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_stop_balancing(void *data) {
    EAGLETRT_API_UNUSED(data);

    EAGLETRT_API_UNUSED(bal_api_stop());
}

/*!
 * \brief Transition function called from INIT, IDLE, FLASH or BALANCING to FATAL
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_handle_fatal_error(void *data) {
    EAGLETRT_API_UNUSED(data);

    cellboard_watchdogs_api_restart(&fsm_exit_fatal_watchdog);
    EAGLETRT_API_UNUSED(bal_api_stop());
    // TODO: Change led behaviour
}

/*! \brief Transitions of the INIT state */
EAGLETRT_STATIC const struct Transition cellboard_fsm_init_transitions[] = {
    { CELLBOARD_FSM_STATE_IDLE,  NULL                                 },
    { CELLBOARD_FSM_STATE_FATAL, prv_cellboard_fsm_handle_fatal_error },
};

/*! \brief Transitions of the IDLE state */
EAGLETRT_STATIC const struct Transition cellboard_fsm_idle_transitions[] = {
    { CELLBOARD_FSM_STATE_FATAL,     prv_cellboard_fsm_handle_fatal_error    },
    { CELLBOARD_FSM_STATE_FLASH,     prv_cellboard_fsm_start_flash_procedure },
    { CELLBOARD_FSM_STATE_BALANCING, prv_cellboard_fsm_start_balancing       },
};

/*! \brief Transitions of the FATAL state */
EAGLETRT_STATIC const struct Transition cellboard_fsm_fatal_transitions[] = {
    { CELLBOARD_FSM_STATE_IDLE,  NULL                                    },
    { CELLBOARD_FSM_STATE_FLASH, prv_cellboard_fsm_start_flash_procedure },
};

/*! \brief Transitions of the FLASH state */
EAGLETRT_STATIC const struct Transition cellboard_fsm_flash_transitions[] = {
    { CELLBOARD_FSM_STATE_IDLE,  prv_cellboard_fsm_stop_flash_procedure },
    { CELLBOARD_FSM_STATE_FATAL, prv_cellboard_fsm_handle_fatal_error   },
};

/*! \brief Transitions of the BALANCING state */
EAGLETRT_STATIC const struct Transition cellboard_fsm_balancing_transitions[] = {
    { CELLBOARD_FSM_STATE_IDLE,  prv_cellboard_fsm_stop_balancing     },
    { CELLBOARD_FSM_STATE_FATAL, prv_cellboard_fsm_handle_fatal_error },
};

/*!
 * \brief States of the cellboard FSM, indexed by \ref CellboardFsmState
 *
 * \details Every state stays in itself until it requests a transition, except INIT which goes to IDLE
 */
EAGLETRT_STATIC const struct State cellboard_fsm_states[CELLBOARD_FSM_STATE_COUNT] = {
    [CELLBOARD_FSM_STATE_INIT] = {
                                  .id = CELLBOARD_FSM_STATE_INIT,
                                  .function = prv_cellboard_fsm_do_init,
                                  .next_default = CELLBOARD_FSM_STATE_IDLE,
                                  .transitions = cellboard_fsm_init_transitions,
                                  .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(cellboard_fsm_init_transitions),
                                  },
    [CELLBOARD_FSM_STATE_IDLE] = {
                                  .id = CELLBOARD_FSM_STATE_IDLE,
                                  .function = prv_cellboard_fsm_do_idle,
                                  .next_default = CELLBOARD_FSM_STATE_IDLE,
                                  .transitions = cellboard_fsm_idle_transitions,
                                  .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(cellboard_fsm_idle_transitions),
                                  },
    [CELLBOARD_FSM_STATE_FATAL] = {
                                  .id = CELLBOARD_FSM_STATE_FATAL,
                                  .function = prv_cellboard_fsm_do_fatal,
                                  .next_default = CELLBOARD_FSM_STATE_FATAL,
                                  .transitions = cellboard_fsm_fatal_transitions,
                                  .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(cellboard_fsm_fatal_transitions),
                                  },
    [CELLBOARD_FSM_STATE_FLASH] = {
                                  .id = CELLBOARD_FSM_STATE_FLASH,
                                  .function = prv_cellboard_fsm_do_flash,
                                  .next_default = CELLBOARD_FSM_STATE_FLASH,
                                  .transitions = cellboard_fsm_flash_transitions,
                                  .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(cellboard_fsm_flash_transitions),
                                  },
    [CELLBOARD_FSM_STATE_BALANCING] = {
                                  .id = CELLBOARD_FSM_STATE_BALANCING,
                                  .function = prv_cellboard_fsm_do_balancing,
                                  .next_default = CELLBOARD_FSM_STATE_BALANCING,
                                  .transitions = cellboard_fsm_balancing_transitions,
                                  .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(cellboard_fsm_balancing_transitions),
                                  },
};

enum FSMReturnCode cellboard_fsm_api_init(void) {
    return fsm_api_init(&cellboard_fsm_handler, cellboard_fsm_states, CELLBOARD_FSM_STATE_COUNT, CELLBOARD_FSM_STATE_INIT);
}

enum FSMReturnCode cellboard_fsm_api_run(void *context) {
    return fsm_api_run_state(&cellboard_fsm_handler, context);
}

enum CellboardFsmState cellboard_fsm_api_get_state(void) {
    return (enum CellboardFsmState)fsm_api_get_state(&cellboard_fsm_handler);
}

const char *cellboard_fsm_api_get_state_name(const enum CellboardFsmState state) {
    if (state >= CELLBOARD_FSM_STATE_COUNT) {
        return "unknown";
    }
    return cellboard_fsm_state_names[state];
}
