/*!
 * \file bms-monitor-fsm.h
 * \date 2024-08-28
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief FSM that handles all the operations of the BMS monitor
 */

#ifndef BMS_MONITOR_FSM_H
#define BMS_MONITOR_FSM_H

#include <stdint.h>
#include <stdbool.h>

#include "bms-manager.h"
#include "cellboard-def.h"
#include "eagletrt-fsm.h"

/*!
 * \brief List of states
 *
 * \details The states are executed in the order in which they are declared, after
 * the last one the FSM goes back to BMS_MONITOR_FSM_STATE_START_VOLT_CONVERSION
 */
enum BmsMonitorFsmState {
    BMS_MONITOR_FSM_STATE_INIT,
    BMS_MONITOR_FSM_STATE_START_VOLT_CONVERSION,
    BMS_MONITOR_FSM_STATE_VOLT_WRITE_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_VOLT_READ_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_READ_VOLT_A,
    BMS_MONITOR_FSM_STATE_READ_VOLT_B,
    BMS_MONITOR_FSM_STATE_READ_VOLT_C,
    BMS_MONITOR_FSM_STATE_READ_VOLT_D,
    BMS_MONITOR_FSM_STATE_START_TEMP_CONVERSION,
    BMS_MONITOR_FSM_STATE_TEMP_WRITE_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_TEMP_READ_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_READ_TEMP_A,
    BMS_MONITOR_FSM_STATE_READ_TEMP_B,
    BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_FIRST,
    BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_WRITE_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_SECOND,
    BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_READ_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_A,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_B,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_C,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_D,
    BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_FIRST,
    BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_WRITE_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_SECOND,
    BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_READ_CONFIGURATION,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_A,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_B,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_C,
    BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_D,
    BMS_MONITOR_FSM_STATE_COUNT
};

/*! \brief State human-readable names */
extern const char *const bms_monitor_fsm_state_names[BMS_MONITOR_FSM_STATE_COUNT];

/*!
 * \brief Type definition for the BMS monitor structure handler
 *
 * \attention This structure should not be used outside of this module
 */
struct BmsMonitorFsmHandler {
    struct FSMHandler fsm;                     /*!< The libfsm handler */
    enum BmsMonitorFsmState fsm_state;         /*!< The last executed state of the FSM */
    uint16_t ltc_errors[BMS_MANAGER_RC_COUNT]; /*!< The errors of the LTCs */
};

/*!
 * \brief Initialize the FSM
 *
 * \attention This function has to be called before bms_monitor_fsm_routine
 *
 * \retval FSM_RC_OK if the initialization is successful
 * \retval FSM_RC_INVALID_MACHINE if the list of states is not valid
 * \retval FSM_RC_INVALID_TRANSITION if a transition is not valid
 */
enum FSMReturnCode bms_monitor_fsm_init(void);

/*!
 * \brief Execute the current state and move to the next one
 *
 * \retval FSM_RC_OK if the state is executed successfully
 * \retval FSM_RC_NULL_POINTER if the FSM is not initialized
 */
enum FSMReturnCode bms_monitor_fsm_routine(void);

/*!
 * \brief Get the current status of the FSM
 *
 * \details This is the state executed by the last call to bms_monitor_fsm_routine,
 * not the one that will be executed by the next call
 *
 * \returns enum BmsMonitorFsmState The FSM status
 */
enum BmsMonitorFsmState bms_monitor_fsm_get_state(void);

/*!
 * \brief Get how many times an error was returned by the BMS manager since the initialization
 *
 * \details The count stops at UINT16_MAX and is reset only by bms_monitor_fsm_init
 *
 * \param code The error to get the count of
 *
 * \returns uint16_t The number of errors, 0 if the code is BMS_MANAGER_RC_OK or is not valid
 */
uint16_t bms_monitor_fsm_get_error_count(enum BmsManagerReturnCode code);

#endif // BMS_MONITOR_FSM_H
