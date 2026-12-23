/*!
 * \file bms-monitor-fsm.c
 * \date 2024-08-28
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief FSM that handles all the operations of the BMS monitor
 */

#include "bms-monitor-fsm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "bms-manager-api.h"
#include "bms-manager.h"
#include "cellboard-def.h"
#include "cellboard-faults-api.h"
#include "cellboard-watchdogs-api.h"
#include "eagletrt-api.h"
#include "eagletrt-fsm-api.h"
#include "watchdogs-api.h"

EAGLETRT_STATIC struct BmsMonitorFsmHandler bms_monitor_handler;

EAGLETRT_STATIC const char *const bms_monitor_fsm_state_names[BMS_MONITOR_FSM_STATE_COUNT] = {
    [BMS_MONITOR_FSM_STATE_INIT] = "init",
    [BMS_MONITOR_FSM_STATE_START_VOLT_CONVERSION] = "start_volt_conversion",
    [BMS_MONITOR_FSM_STATE_VOLT_WRITE_CONFIGURATION] = "volt_write_configuration",
    [BMS_MONITOR_FSM_STATE_VOLT_READ_CONFIGURATION] = "volt_read_configuration",
    [BMS_MONITOR_FSM_STATE_READ_VOLT_A] = "read_volt_a",
    [BMS_MONITOR_FSM_STATE_READ_VOLT_B] = "read_volt_b",
    [BMS_MONITOR_FSM_STATE_READ_VOLT_C] = "read_volt_c",
    [BMS_MONITOR_FSM_STATE_READ_VOLT_D] = "read_volt_d",
    [BMS_MONITOR_FSM_STATE_START_TEMP_CONVERSION] = "start_temp_conversion",
    [BMS_MONITOR_FSM_STATE_TEMP_WRITE_CONFIGURATION] = "temp_write_configuration",
    [BMS_MONITOR_FSM_STATE_TEMP_READ_CONFIGURATION] = "temp_read_configuration",
    [BMS_MONITOR_FSM_STATE_READ_TEMP_A] = "read_temp_a",
    [BMS_MONITOR_FSM_STATE_READ_TEMP_B] = "read_temp_b",
    [BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_FIRST] = "start_open_wire_pup_conversion_first",
    [BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_WRITE_CONFIGURATION] = "open_wire_pup_write_configuration",
    [BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_SECOND] = "start_open_wire_pup_conversion_second",
    [BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_READ_CONFIGURATION] = "open_wire_pup_read_configuration",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_A] = "read_open_wire_pup_a",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_B] = "read_open_wire_pup_b",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_C] = "read_open_wire_pup_c",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_D] = "read_open_wire_pup_d",
    [BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_FIRST] = "start_open_wire_pud_conversion_first",
    [BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_WRITE_CONFIGURATION] = "open_wire_pud_write_configuration",
    [BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_SECOND] = "start_open_wire_pud_conversion_second",
    [BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_READ_CONFIGURATION] = "open_wire_pud_read_configuration",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_A] = "read_open_wire_pud_a",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_B] = "read_open_wire_pud_b",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_C] = "read_open_wire_pud_c",
    [BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_D] = "read_open_wire_pud_d"
};

/*!
 * \brief Increment a counter, stopping at the maximum value instead of wrapping back to 0
 *
 * \param counter A pointer to the counter
 */
EAGLETRT_STATIC void prv_bms_monitor_increment_counter(uint16_t *const counter) {
    if (*counter < UINT16_MAX) {
        ++(*counter);
    }
}

EAGLETRT_STATIC bool prv_bms_monitor_report_error(enum BmsManagerReturnCode r_code) {

    if (r_code == BMS_MANAGER_RC_OK) {
        return true;
    }
    if (r_code >= BMS_MANAGER_RC_COUNT) {
        return false;
    }

    prv_bms_monitor_increment_counter(&bms_monitor_handler.ltc_errors[r_code]);

    return false;
}

/*!
 * \brief Callback executed when the cells voltages of a register are not updated in time
 *
 * \param context A pointer to the time-outs counter of the register
 */
EAGLETRT_STATIC void prv_bms_monitor_voltage_timeout(void *context) {
    prv_bms_monitor_increment_counter(context);
    EAGLETRT_API_UNUSED(cellboard_faults_api_set(CELLBOARD_FAULTS_STALE_VOLTAGES));
}

/*!
 * \brief Callback executed when the discharge temperatures of a register are not updated in time
 *
 * \param context A pointer to the time-outs counter of the register
 */
EAGLETRT_STATIC void prv_bms_monitor_temperature_timeout(void *context) {
    prv_bms_monitor_increment_counter(context);
    EAGLETRT_API_UNUSED(cellboard_faults_api_set(CELLBOARD_FAULTS_STALE_DISCHARGE_TEMPERATURES));
}

/*!
 * \brief Callback executed when the open wire voltages of a register are not updated in time
 *
 * \param context A pointer to the time-outs counter of the register
 */
EAGLETRT_STATIC void prv_bms_monitor_open_wire_timeout(void *context) {
    prv_bms_monitor_increment_counter(context);
}

/*!
 * \brief Callback executed when the configuration of the LTCs is not confirmed in time
 *
 * \param context A pointer to the time-outs counter of the configuration
 */
EAGLETRT_STATIC void prv_bms_monitor_configuration_timeout(void *context) {
    prv_bms_monitor_increment_counter(context);
    EAGLETRT_API_UNUSED(cellboard_faults_api_set(CELLBOARD_FAULTS_LTC_CONFIGURATION));
}

/*!
 * \brief Initialize a group of watchdogs without starting them
 *
 * \param watchdogs The array of watchdogs, one for each register
 * \param timeouts The array of time-outs counters, one for each register
 * \param count The number of registers
 * \param timeout_ms The time after which the watchdogs time-out in ms
 * \param callback The function executed when a watchdog times-out
 *
 * \retval true if all the watchdogs are initialized
 * \retval false otherwise
 */
EAGLETRT_STATIC bool prv_bms_monitor_init_watchdogs(
    struct Watchdog *const watchdogs,
    uint16_t *const timeouts,
    const size_t count,
    const uint32_t timeout_ms,
    const watchdog_timeout_callback callback) {
    for (size_t i = 0U; i < count; ++i) {
        if (watchdogs_api_init_watchdog(&watchdogs[i], timeout_ms, callback, &timeouts[i]) != WATCHDOG_RC_OK) {
            return false;
        }
    }
    return true;
}

/*!
 * \brief Start a group of watchdogs
 *
 * \details If a watchdog cannot be started its values are considered not valid until it is
 * restarted by a correct read
 *
 * \param watchdogs The array of watchdogs, one for each register
 * \param count The number of registers
 */
EAGLETRT_STATIC void prv_bms_monitor_start_watchdogs(struct Watchdog *const watchdogs, const size_t count) {
    for (size_t i = 0U; i < count; ++i) {
        (void)cellboard_watchdogs_api_start(&watchdogs[i]);
    }
}

/*!
 * \brief Check if a group of values is updated
 *
 * \param watchdogs The array of watchdogs, one for each register
 * \param saved The array of flags of the values saved at least once, one for each register
 * \param count The number of registers
 *
 * \retval true if all the values were saved and no watchdog is timed out
 * \retval false otherwise
 */
EAGLETRT_STATIC bool prv_bms_monitor_are_values_updated(
    struct Watchdog *const watchdogs,
    const bool *const saved,
    const size_t count) {
    for (size_t i = 0U; i < count; ++i) {
        if (!saved[i] || !watchdogs_api_watchdog_is_running(&watchdogs[i])) {
            return false;
        }
    }
    return true;
}

/*!
 * \brief Check if the configuration of the LTCs is confirmed
 *
 * \retval true if the configuration was confirmed and its watchdog is not timed out
 * \retval false otherwise
 */
EAGLETRT_STATIC bool prv_bms_monitor_is_configuration_valid(void) {
    return prv_bms_monitor_are_values_updated(
        &bms_monitor_handler.configuration_watchdog,
        &bms_monitor_handler.configuration_saved,
        1U);
}

/*!
 * \brief Read the configuration of the LTCs and restart its watchdog if it matches the last one sent
 */
EAGLETRT_STATIC void prv_bms_monitor_read_configuration(void) {
    if (prv_bms_monitor_report_error(bms_manager_api_read_configuration())) {
        bms_monitor_handler.configuration_saved = true;
        (void)cellboard_watchdogs_api_restart(&bms_monitor_handler.configuration_watchdog);

        if (prv_bms_monitor_is_configuration_valid()) {
            EAGLETRT_API_UNUSED(cellboard_faults_api_reset(CELLBOARD_FAULTS_LTC_CONFIGURATION));
        }
    }
}

/*!
 * \brief Read the cells voltages of a register and restart its watchdog if they are saved
 *
 * \param reg The register to read from
 */
EAGLETRT_STATIC void prv_bms_monitor_read_voltages(const enum BmsManagerVoltageRegister reg) {
    if (prv_bms_monitor_report_error(bms_manager_api_read_voltages(reg))) {
        bms_monitor_handler.voltage_saved[reg] = true;
        (void)cellboard_watchdogs_api_restart(&bms_monitor_handler.voltage_watchdogs[reg]);

        // The fault is reset only when every register is updated again
        if (prv_bms_monitor_are_values_updated(
                bms_monitor_handler.voltage_watchdogs,
                bms_monitor_handler.voltage_saved,
                BMS_MANAGER_VOLTAGE_REGISTER_COUNT)) {
            EAGLETRT_API_UNUSED(cellboard_faults_api_reset(CELLBOARD_FAULTS_STALE_VOLTAGES));
        }
    }
}

/*!
 * \brief Read the discharge temperatures of a register and restart its watchdog if they are saved
 *
 * \param reg The register to read from
 */
EAGLETRT_STATIC void prv_bms_monitor_read_temperatures(const enum BmsManagerTemperatureRegister reg) {
    if (prv_bms_monitor_report_error(bms_manager_api_read_temperatures(reg))) {
        bms_monitor_handler.temperature_saved[reg] = true;
        (void)cellboard_watchdogs_api_restart(&bms_monitor_handler.temperature_watchdogs[reg]);

        // The fault is reset only when every register is updated again
        if (prv_bms_monitor_are_values_updated(
                bms_monitor_handler.temperature_watchdogs,
                bms_monitor_handler.temperature_saved,
                BMS_MANAGER_TEMPERATURE_REGISTER_COUNT)) {
            EAGLETRT_API_UNUSED(cellboard_faults_api_reset(CELLBOARD_FAULTS_STALE_DISCHARGE_TEMPERATURES));
        }
    }
}

/*!
 * \brief Read the open wire voltages of a register and restart its watchdog if they are saved
 *
 * \details The open wire check needs both the pull-up and the pull-down voltages, so the watchdog
 * is restarted after the pull-down read only if the previous pull-up read was also correct
 *
 * \param reg The register to read from
 * \param operation The type of operation completed before the readings (Pull-up/Pull-down)
 */
EAGLETRT_STATIC void prv_bms_monitor_read_open_wire_voltages(const enum BmsManagerVoltageRegister reg, const enum BmsManagerOpenWireOperation operation) {
    const bool is_saved = prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(reg, operation));
    if (operation == BMS_MANAGER_OPEN_WIRE_OPERATION_PUP) {
        bms_monitor_handler.open_wire_pull_up_saved[reg] = is_saved;
        return;
    }
    if (is_saved && bms_monitor_handler.open_wire_pull_up_saved[reg]) {
        bms_monitor_handler.open_wire_saved[reg] = true;
        (void)cellboard_watchdogs_api_restart(&bms_monitor_handler.open_wire_watchdogs[reg]);
    }
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_init(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_start_watchdogs(bms_monitor_handler.voltage_watchdogs, BMS_MANAGER_VOLTAGE_REGISTER_COUNT);
    prv_bms_monitor_start_watchdogs(bms_monitor_handler.temperature_watchdogs, BMS_MANAGER_TEMPERATURE_REGISTER_COUNT);
    prv_bms_monitor_start_watchdogs(bms_monitor_handler.open_wire_watchdogs, BMS_MANAGER_VOLTAGE_REGISTER_COUNT);
    prv_bms_monitor_start_watchdogs(&bms_monitor_handler.configuration_watchdog, 1U);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_start_volt_conversion(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_start_volt_conversion());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_volt_write_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_write_configuration());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_volt_read_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_configuration();
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_a(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_A);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_B);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_c(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_C);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_d(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_D);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_start_temp_conversion(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_start_temp_conversion());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_temp_write_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    // BUG: Writing configuration during gpio ADC conversion causes problems
    // (void)bms_manager_write_configuration();
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_temp_read_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    // BUG: Reading configuration during gpio ADC conversion causes problems
    // (void)bms_manager_read_configuration();

    // Poll is needed otherwise the SPI peripheral turns off
    (void)prv_bms_monitor_report_error(bms_manager_api_poll_conversion_status());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_temp_a(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_temperatures(BMS_MANAGER_TEMPERATURE_REGISTER_A);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_temp_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_temperatures(BMS_MANAGER_TEMPERATURE_REGISTER_B);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_start_open_wire_pup_conversion_first(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_start_open_wire_conversion(BMS_MANAGER_OPEN_WIRE_OPERATION_PUP));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_open_wire_pup_write_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_write_configuration());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_start_open_wire_pup_conversion_second(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_start_open_wire_conversion(BMS_MANAGER_OPEN_WIRE_OPERATION_PUP));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_open_wire_pup_read_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_configuration();
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_a(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_A, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_B, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_c(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_C, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_d(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_D, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_start_open_wire_pud_conversion_first(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_start_open_wire_conversion(BMS_MANAGER_OPEN_WIRE_OPERATION_PUD));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_open_wire_pud_write_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_write_configuration());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_start_open_wire_pud_conversion_second(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_start_open_wire_conversion(BMS_MANAGER_OPEN_WIRE_OPERATION_PUD));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_open_wire_pud_read_configuration(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_configuration();
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_a(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_A, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_B, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_c(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_C, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD);
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_d(void *data) {
    EAGLETRT_API_UNUSED(data);

    prv_bms_monitor_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_D, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD);
}

/*! \brief Transition function called at the end of every complete cycle of reads */
EAGLETRT_STATIC void prv_bms_monitor_fsm_check_open_wire(void *data) {
    EAGLETRT_API_UNUSED(data);

    EAGLETRT_API_UNUSED(bms_manager_api_check_open_wire());
}

/*!
 * \brief Define a state which has a single transition, executed after every run
 *
 * \param ID The state identifier
 * \param FUNCTION The function executed in the state
 * \param NEXT The identifier of the next state
 * \param TRANSITION The function executed during the transition (can be NULL)
 */
#define BMS_MONITOR_FSM_STATE(ID, FUNCTION, NEXT, TRANSITION)                                     \
    [ID] = {                                                                                      \
        .id = (ID),                                                                               \
        .function = (FUNCTION),                                                                   \
        .next_default = (NEXT),                                                                   \
        .transitions = (const struct Transition[]){ { .to = (NEXT), .function = (TRANSITION) } }, \
        .num_transitions = 1U                                                                     \
    }

EAGLETRT_STATIC const struct State bms_monitor_fsm_states[BMS_MONITOR_FSM_STATE_COUNT] = {
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_INIT, prv_bms_monitor_fsm_do_init, BMS_MONITOR_FSM_STATE_START_VOLT_CONVERSION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_START_VOLT_CONVERSION, prv_bms_monitor_fsm_do_start_volt_conversion, BMS_MONITOR_FSM_STATE_VOLT_WRITE_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_VOLT_WRITE_CONFIGURATION, prv_bms_monitor_fsm_do_volt_write_configuration, BMS_MONITOR_FSM_STATE_VOLT_READ_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_VOLT_READ_CONFIGURATION, prv_bms_monitor_fsm_do_volt_read_configuration, BMS_MONITOR_FSM_STATE_READ_VOLT_A, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_VOLT_A, prv_bms_monitor_fsm_do_read_volt_a, BMS_MONITOR_FSM_STATE_READ_VOLT_B, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_VOLT_B, prv_bms_monitor_fsm_do_read_volt_b, BMS_MONITOR_FSM_STATE_READ_VOLT_C, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_VOLT_C, prv_bms_monitor_fsm_do_read_volt_c, BMS_MONITOR_FSM_STATE_READ_VOLT_D, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_VOLT_D, prv_bms_monitor_fsm_do_read_volt_d, BMS_MONITOR_FSM_STATE_START_TEMP_CONVERSION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_START_TEMP_CONVERSION, prv_bms_monitor_fsm_do_start_temp_conversion, BMS_MONITOR_FSM_STATE_TEMP_WRITE_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_TEMP_WRITE_CONFIGURATION, prv_bms_monitor_fsm_do_temp_write_configuration, BMS_MONITOR_FSM_STATE_TEMP_READ_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_TEMP_READ_CONFIGURATION, prv_bms_monitor_fsm_do_temp_read_configuration, BMS_MONITOR_FSM_STATE_READ_TEMP_A, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_TEMP_A, prv_bms_monitor_fsm_do_read_temp_a, BMS_MONITOR_FSM_STATE_READ_TEMP_B, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_TEMP_B, prv_bms_monitor_fsm_do_read_temp_b, BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_FIRST, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_FIRST, prv_bms_monitor_fsm_do_start_open_wire_pup_conversion_first, BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_WRITE_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_WRITE_CONFIGURATION, prv_bms_monitor_fsm_do_open_wire_pup_write_configuration, BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_SECOND, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUP_CONVERSION_SECOND, prv_bms_monitor_fsm_do_start_open_wire_pup_conversion_second, BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_READ_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUP_READ_CONFIGURATION, prv_bms_monitor_fsm_do_open_wire_pup_read_configuration, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_A, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_A, prv_bms_monitor_fsm_do_read_open_wire_pup_a, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_B, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_B, prv_bms_monitor_fsm_do_read_open_wire_pup_b, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_C, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_C, prv_bms_monitor_fsm_do_read_open_wire_pup_c, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_D, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUP_D, prv_bms_monitor_fsm_do_read_open_wire_pup_d, BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_FIRST, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_FIRST, prv_bms_monitor_fsm_do_start_open_wire_pud_conversion_first, BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_WRITE_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_WRITE_CONFIGURATION, prv_bms_monitor_fsm_do_open_wire_pud_write_configuration, BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_SECOND, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_START_OPEN_WIRE_PUD_CONVERSION_SECOND, prv_bms_monitor_fsm_do_start_open_wire_pud_conversion_second, BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_READ_CONFIGURATION, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_OPEN_WIRE_PUD_READ_CONFIGURATION, prv_bms_monitor_fsm_do_open_wire_pud_read_configuration, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_A, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_A, prv_bms_monitor_fsm_do_read_open_wire_pud_a, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_B, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_B, prv_bms_monitor_fsm_do_read_open_wire_pud_b, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_C, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_C, prv_bms_monitor_fsm_do_read_open_wire_pud_c, BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_D, NULL),
    BMS_MONITOR_FSM_STATE(BMS_MONITOR_FSM_STATE_READ_OPEN_WIRE_PUD_D, prv_bms_monitor_fsm_do_read_open_wire_pud_d, BMS_MONITOR_FSM_STATE_START_VOLT_CONVERSION, prv_bms_monitor_fsm_check_open_wire)
};

#undef BMS_MONITOR_FSM_STATE

enum FSMReturnCode bms_monitor_fsm_init(void) {
    memset(&bms_monitor_handler, 0U, sizeof(bms_monitor_handler));
    const enum FSMReturnCode code = fsm_api_init(
        &bms_monitor_handler.fsm,
        bms_monitor_fsm_states,
        BMS_MONITOR_FSM_STATE_COUNT,
        BMS_MONITOR_FSM_STATE_INIT);

    bms_monitor_handler.fsm_state = BMS_MONITOR_FSM_STATE_COUNT;

    if (code != FSM_RC_OK) {
        return code;
    }

    const bool are_watchdogs_initialized =
        prv_bms_monitor_init_watchdogs(
            bms_monitor_handler.voltage_watchdogs,
            bms_monitor_handler.voltage_timeouts,
            BMS_MANAGER_VOLTAGE_REGISTER_COUNT,
            CELLBOARD_VOLTAGE_UPDATE_TIMEOUT,
            prv_bms_monitor_voltage_timeout) &&
        prv_bms_monitor_init_watchdogs(
            bms_monitor_handler.temperature_watchdogs,
            bms_monitor_handler.temperature_timeouts,
            BMS_MANAGER_TEMPERATURE_REGISTER_COUNT,
            CELLBOARD_DISCHARGE_TEMP_UPDATE_TIMEOUT,
            prv_bms_monitor_temperature_timeout) &&
        prv_bms_monitor_init_watchdogs(
            bms_monitor_handler.open_wire_watchdogs,
            bms_monitor_handler.open_wire_timeouts,
            BMS_MANAGER_VOLTAGE_REGISTER_COUNT,
            CELLBOARD_OPEN_WIRE_UPDATE_TIMEOUT,
            prv_bms_monitor_open_wire_timeout) &&
        prv_bms_monitor_init_watchdogs(
            &bms_monitor_handler.configuration_watchdog,
            &bms_monitor_handler.configuration_timeouts,
            1U,
            CELLBOARD_CONFIGURATION_UPDATE_TIMEOUT,
            prv_bms_monitor_configuration_timeout);
    return are_watchdogs_initialized ? FSM_RC_OK : FSM_RC_NULL_POINTER;
}

enum FSMReturnCode bms_monitor_fsm_routine(void) {
    bms_monitor_handler.fsm_state = (enum BmsMonitorFsmState)fsm_api_get_state(&bms_monitor_handler.fsm);
    return fsm_api_run_state(&bms_monitor_handler.fsm, NULL);
}

enum BmsMonitorFsmState bms_monitor_fsm_get_state(void) {
    return bms_monitor_handler.fsm_state;
}

const char *bms_monitor_fsm_get_state_name(const enum BmsMonitorFsmState state) {
    if (state >= BMS_MONITOR_FSM_STATE_COUNT) {
        return "unknown";
    }
    return bms_monitor_fsm_state_names[state];
}

uint16_t bms_monitor_fsm_get_error_count(const enum BmsManagerReturnCode code) {
    if (code >= BMS_MANAGER_RC_COUNT) {
        return 0U;
    }
    return bms_monitor_handler.ltc_errors[code];
}

uint16_t bms_monitor_fsm_get_voltage_timeout_count(const enum BmsManagerVoltageRegister reg) {
    if (reg >= BMS_MANAGER_VOLTAGE_REGISTER_COUNT) {
        return 0U;
    }
    return bms_monitor_handler.voltage_timeouts[reg];
}

uint16_t bms_monitor_fsm_get_temperature_timeout_count(const enum BmsManagerTemperatureRegister reg) {
    if (reg >= BMS_MANAGER_TEMPERATURE_REGISTER_COUNT) {
        return 0U;
    }
    return bms_monitor_handler.temperature_timeouts[reg];
}

uint16_t bms_monitor_fsm_get_open_wire_timeout_count(const enum BmsManagerVoltageRegister reg) {
    if (reg >= BMS_MANAGER_VOLTAGE_REGISTER_COUNT) {
        return 0U;
    }
    return bms_monitor_handler.open_wire_timeouts[reg];
}

uint16_t bms_monitor_fsm_get_configuration_timeout_count(void) {
    return bms_monitor_handler.configuration_timeouts;
}

bool bms_monitor_fsm_are_voltages_valid(void) {
    return prv_bms_monitor_is_configuration_valid() &&
           prv_bms_monitor_are_values_updated(
               bms_monitor_handler.voltage_watchdogs,
               bms_monitor_handler.voltage_saved,
               BMS_MANAGER_VOLTAGE_REGISTER_COUNT);
}

bool bms_monitor_fsm_are_temperatures_valid(void) {
    return prv_bms_monitor_is_configuration_valid() &&
           prv_bms_monitor_are_values_updated(
               bms_monitor_handler.temperature_watchdogs,
               bms_monitor_handler.temperature_saved,
               BMS_MANAGER_TEMPERATURE_REGISTER_COUNT);
}

bool bms_monitor_fsm_are_open_wires_valid(void) {
    return prv_bms_monitor_is_configuration_valid() &&
           prv_bms_monitor_are_values_updated(
               bms_monitor_handler.open_wire_watchdogs,
               bms_monitor_handler.open_wire_saved,
               BMS_MANAGER_VOLTAGE_REGISTER_COUNT);
}

bool bms_monitor_fsm_is_data_valid(void) {
    return bms_monitor_fsm_are_voltages_valid() &&
           bms_monitor_fsm_are_temperatures_valid() &&
           bms_monitor_fsm_are_open_wires_valid();
}
