/*!
 * \file cellboard-fsm-api.c
 * \date 2026-12-24
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Main cellboard FSM that handles all the operations of the BMS
 */

#include "cellboard-fsm-api.h"

#include <stddef.h>

#include "cellboard-conf.h"
#include "cellboard-faults-api.h"
#include "cellboard-fsm.h"
#include "cellboard-watchdogs-api.h"
#include "eagletrt-api.h"
#include "eagletrt-fsm-api.h"
#include "post-api.h"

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
    [CELLBOARD_FSM_STATE_DISCHARGE] = "discharge",
    [CELLBOARD_FSM_STATE_COOLDOWN] = "cooldown",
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

    // TODO: Go to FLASH if a flash is requested
    // TODO: Go to DISCHARGE if the start of the balancing is requested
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

    // TODO: Go to FLASH if a flash is requested
}

/*!
 * \brief Run the flash procedure
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_flash(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Run the flash procedure and go to IDLE when it ends or times out
}

/*!
 * \brief Discharge the selected cells
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_discharge(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Go to FATAL if a cellboard fault is set
    // TODO: Go to IDLE if the stop of the balancing is requested
    // TODO: Go to COOLDOWN when the discharge watchdog times out
}

/*!
 * \brief Wait for the discharge resistors to cool down
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_do_cooldown(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Go to FATAL if a cellboard fault is set
    // TODO: Go to IDLE if the stop of the balancing is requested
    // TODO: Go to DISCHARGE when the cooldown watchdog times out
}

/*!
 * \brief Transition function called from IDLE or FATAL to FLASH
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_start_flash_procedure(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Start the flash procedure
}

/*!
 * \brief Transition function called from FLASH to IDLE
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_stop_flash_procedure(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Stop the flash procedure
}

/*!
 * \brief Transition function called from IDLE to DISCHARGE
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_start_discharge(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Start the balancing and restart the discharge watchdog
}

/*!
 * \brief Transition function called from DISCHARGE to COOLDOWN
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_start_cooldown(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Pause the balancing, stop the discharge watchdog and restart the cooldown one
}

/*!
 * \brief Transition function called from COOLDOWN to DISCHARGE
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_restart_discharge(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Resume the balancing, stop the cooldown watchdog and restart the discharge one
}

/*!
 * \brief Transition function called from DISCHARGE or COOLDOWN to IDLE
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_stop_discharge(void *data) {
    EAGLETRT_API_UNUSED(data);

    // TODO: Stop the balancing and both watchdogs
}

/*!
 * \brief Transition function called from IDLE, FLASH, DISCHARGE or COOLDOWN to FATAL
 *
 * \param[in] data The context given to cellboard_fsm_api_run
 */
EAGLETRT_STATIC void prv_cellboard_fsm_handle_fatal_error(void *data) {
    EAGLETRT_API_UNUSED(data);

    cellboard_watchdogs_api_restart(&fsm_exit_fatal_watchdog);
    // TODO: Change led behaviour
    // TODO: Stop the balancing and both watchdogs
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
    { CELLBOARD_FSM_STATE_DISCHARGE, prv_cellboard_fsm_start_discharge       },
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

/*! \brief Transitions of the DISCHARGE state */
EAGLETRT_STATIC const struct Transition cellboard_fsm_discharge_transitions[] = {
    { CELLBOARD_FSM_STATE_IDLE,     prv_cellboard_fsm_stop_discharge     },
    { CELLBOARD_FSM_STATE_FATAL,    prv_cellboard_fsm_handle_fatal_error },
    { CELLBOARD_FSM_STATE_COOLDOWN, prv_cellboard_fsm_start_cooldown     },
};

/*! \brief Transitions of the COOLDOWN state */
EAGLETRT_STATIC const struct Transition cellboard_fsm_cooldown_transitions[] = {
    { CELLBOARD_FSM_STATE_IDLE,      prv_cellboard_fsm_stop_discharge     },
    { CELLBOARD_FSM_STATE_FATAL,     prv_cellboard_fsm_handle_fatal_error },
    { CELLBOARD_FSM_STATE_DISCHARGE, prv_cellboard_fsm_restart_discharge  },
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
    [CELLBOARD_FSM_STATE_DISCHARGE] = {
                                  .id = CELLBOARD_FSM_STATE_DISCHARGE,
                                  .function = prv_cellboard_fsm_do_discharge,
                                  .next_default = CELLBOARD_FSM_STATE_DISCHARGE,
                                  .transitions = cellboard_fsm_discharge_transitions,
                                  .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(cellboard_fsm_discharge_transitions),
                                  },
    [CELLBOARD_FSM_STATE_COOLDOWN] = {
                                  .id = CELLBOARD_FSM_STATE_COOLDOWN,
                                  .function = prv_cellboard_fsm_do_cooldown,
                                  .next_default = CELLBOARD_FSM_STATE_COOLDOWN,
                                  .transitions = cellboard_fsm_cooldown_transitions,
                                  .num_transitions = EAGLETRT_FSM_TRANSITION_LEN(cellboard_fsm_cooldown_transitions),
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
