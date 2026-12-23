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
#include "watchdogs-api.h"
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

/*!
 * \brief Type definition for the BMS monitor structure handler
 *
 * \attention This structure should not be used outside of this module
 */
struct BmsMonitorFsmHandler {
    struct FSMHandler fsm;                     /*!< The libfsm handler */
    enum BmsMonitorFsmState fsm_state;         /*!< The last executed state of the FSM */
    uint16_t ltc_errors[BMS_MANAGER_RC_COUNT]; /*!< The errors of the LTCs */

    struct Watchdog voltage_watchdogs[BMS_MANAGER_VOLTAGE_REGISTER_COUNT];         /*!< Watchdogs of the cells voltages, one for each register */
    struct Watchdog temperature_watchdogs[BMS_MANAGER_TEMPERATURE_REGISTER_COUNT]; /*!< Watchdogs of the discharge temperatures, one for each register */
    struct Watchdog open_wire_watchdogs[BMS_MANAGER_VOLTAGE_REGISTER_COUNT];       /*!< Watchdogs of the open wire voltages, one for each register */
    struct Watchdog configuration_watchdog;                                        /*!< Watchdog of the configuration of the LTCs */
    uint16_t voltage_timeouts[BMS_MANAGER_VOLTAGE_REGISTER_COUNT];                 /*!< Number of time-outs of the voltage watchdogs */
    uint16_t temperature_timeouts[BMS_MANAGER_TEMPERATURE_REGISTER_COUNT];         /*!< Number of time-outs of the temperature watchdogs */
    uint16_t open_wire_timeouts[BMS_MANAGER_VOLTAGE_REGISTER_COUNT];               /*!< Number of time-outs of the open wire watchdogs */
    uint16_t configuration_timeouts;                                               /*!< Number of time-outs of the configuration watchdog */
    bool voltage_saved[BMS_MANAGER_VOLTAGE_REGISTER_COUNT];                        /*!< True if the voltages were saved at least once, one for each register */
    bool temperature_saved[BMS_MANAGER_TEMPERATURE_REGISTER_COUNT];                /*!< True if the temperatures were saved at least once, one for each register */
    bool open_wire_saved[BMS_MANAGER_VOLTAGE_REGISTER_COUNT];                      /*!< True if the open wire voltages were saved at least once, one for each register */
    bool configuration_saved;                                                      /*!< True if the configuration was correct at least once */
    bool open_wire_pull_up_saved[BMS_MANAGER_VOLTAGE_REGISTER_COUNT];              /*!< True if the last pull-up voltages were saved, one for each register */
};

/*!
 * \brief Initialize the FSM and the watchdogs
 *
 * \details The watchdogs are started by the init state, during the first call to bms_monitor_fsm_routine
 *
 * \attention This function has to be called before bms_monitor_fsm_routine. The shared cellboard
 * watchdogs have to be initialized before the first call to bms_monitor_fsm_routine
 *
 * \retval FSM_RC_OK if the initialization is successful
 * \retval FSM_RC_NULL_POINTER if the watchdogs could not be initialized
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
 * \brief Get the human-readable name of a state
 *
 * \param state The state to get the name of
 *
 * \returns const char* The name of the state, "unknown" if the state is not valid
 */
const char *bms_monitor_fsm_get_state_name(enum BmsMonitorFsmState state);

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

/*!
 * \brief Get how many times the cells voltages of a register were not updated in time
 *
 * \details A time-out is counted once, then the watchdog is restarted by the next valid update.
 * The count stops at UINT16_MAX and is reset only by bms_monitor_fsm_init
 *
 * \param reg The register to get the count of
 *
 * \returns uint16_t The number of time-outs, 0 if the register is not valid
 */
uint16_t bms_monitor_fsm_get_voltage_timeout_count(enum BmsManagerVoltageRegister reg);

/*!
 * \brief Get how many times the discharge temperatures of a register were not updated in time
 *
 * \details See bms_monitor_fsm_get_voltage_timeout_count
 *
 * \param reg The register to get the count of
 *
 * \returns uint16_t The number of time-outs, 0 if the register is not valid
 */
uint16_t bms_monitor_fsm_get_temperature_timeout_count(enum BmsManagerTemperatureRegister reg);

/*!
 * \brief Get how many times the open wire voltages of a register were not updated in time
 *
 * \details See bms_monitor_fsm_get_voltage_timeout_count, an update is valid only if both
 * the pull-up and the following pull-down voltages are read correctly
 *
 * \param reg The register to get the count of
 *
 * \returns uint16_t The number of time-outs, 0 if the register is not valid
 */
uint16_t bms_monitor_fsm_get_open_wire_timeout_count(enum BmsManagerVoltageRegister reg);

/*!
 * \brief Get how many times the configuration of the LTCs was not confirmed in time
 *
 * \details See bms_monitor_fsm_get_voltage_timeout_count, the configuration is confirmed when
 * the one read from the LTCs matches the last one sent
 *
 * \returns uint16_t The number of time-outs
 */
uint16_t bms_monitor_fsm_get_configuration_timeout_count(void);

/*!
 * \brief Check if the cells voltages can currently be trusted
 *
 * \details The voltages of every register and the configuration of the LTCs must have been
 * updated correctly at least once and none of their watchdogs must be timed out
 *
 * \attention The time-outs are detected only if the routine of the shared cellboard watchdogs is running
 *
 * \retval true if the cells voltages are valid
 * \retval false otherwise
 */
bool bms_monitor_fsm_are_voltages_valid(void);

/*!
 * \brief Check if the discharge temperatures can currently be trusted
 *
 * \details See bms_monitor_fsm_are_voltages_valid
 *
 * \retval true if the discharge temperatures are valid
 * \retval false otherwise
 */
bool bms_monitor_fsm_are_temperatures_valid(void);

/*!
 * \brief Check if the open wire voltages can currently be trusted
 *
 * \details See bms_monitor_fsm_are_voltages_valid, an update is valid only if both the
 * pull-up and the following pull-down voltages are read correctly
 *
 * \attention This does not tell if there are open wires, only if the voltages used to detect them are valid
 *
 * \retval true if the open wire voltages are valid
 * \retval false otherwise
 */
bool bms_monitor_fsm_are_open_wires_valid(void);

/*!
 * \brief Check if the data read from the LTCs can currently be trusted
 *
 * \details The cells voltages, the discharge temperatures, the open wire voltages and the
 * configuration must have been updated correctly at least once and none of their watchdogs
 * must be timed out. The data becomes valid again after a correct update of everything that
 * timed out
 *
 * \attention The time-outs are detected only if the routine of the shared cellboard watchdogs is running
 *
 * \retval true if all the data is valid
 * \retval false otherwise
 */
bool bms_monitor_fsm_is_data_valid(void);

#endif // BMS_MONITOR_FSM_H
