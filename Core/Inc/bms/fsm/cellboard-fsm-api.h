/*!
 * \file cellboard-fsm-api.h
 * \date 2026-12-24
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Main cellboard FSM that handles all the operations of the BMS
 *
 * \details From IDLE it can start one of two procedures:
 *          - Balancing: DISCHARGE <-> COOLDOWN, back to IDLE when the balancing is stopped
 *          - Flash: FLASH, back to IDLE at the end of the procedure
 *
 *          A fault goes to FATAL, which goes back to IDLE when no fault has been set for
 *          CELLBOARD_FSM_EXIT_TIMEOUT_MS or to FLASH to start the flash procedure
 */

#ifndef CELLBOARD_FSM_API_H
#define CELLBOARD_FSM_API_H

#include "cellboard-fsm.h"
#include "eagletrt-fsm.h"

/*!
 * \brief Initialize the cellboard FSM in the INIT state
 *
 * \returns The return code of fsm_api_init, FSM_RC_OK on success
 */
enum FSMReturnCode cellboard_fsm_api_init(void);

/*!
 * \brief Run the current state of the cellboard FSM and apply the transition it requested, if any
 *
 * \param[in] context Passed unchanged to the state and to the transition functions, may be NULL
 *
 * \returns The return code of fsm_api_run_state, FSM_RC_OK on success
 */
enum FSMReturnCode cellboard_fsm_api_run(void *context);

/*!
 * \brief Get the current state of the cellboard FSM
 *
 * \returns The current state, CELLBOARD_FSM_STATE_INIT if the FSM is not initialized
 */
enum CellboardFsmState cellboard_fsm_api_get_state(void);

/*!
 * \brief Get the human-readable name of a state
 *
 * \param[in] state The state to get the name of
 *
 * \returns The name of the state, "unknown" if the state is not valid
 */
const char *cellboard_fsm_api_get_state_name(enum CellboardFsmState state);

#endif // CELLBOARD_FSM_API_H
