/*!
 * \file bms-monitor-fsm.c
 * \date 2024-08-28
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief FSM that handles all the operations of the BMS monitor
 */

#include "bms-monitor-fsm.h"

#include <stdint.h>
#include <string.h>

#include "bms-manager-api.h"
#include "bms-manager.h"
#include "eagletrt-api.h"
#include "eagletrt-fsm-api.h"

EAGLETRT_STATIC struct BmsMonitorFsmHandler bms_monitor_handler;

const char *const bms_monitor_fsm_state_names[BMS_MONITOR_FSM_STATE_COUNT] = {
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

EAGLETRT_STATIC bool prv_bms_monitor_report_error(enum BmsManagerReturnCode r_code) {

    if (r_code == BMS_MANAGER_RC_OK) {
        return true;
    }
    if (r_code >= BMS_MANAGER_RC_COUNT) {
        return false;
    }

    // The counter stops at the maximum value instead of wrapping back to 0
    if (bms_monitor_handler.ltc_errors[r_code] < UINT16_MAX) {
        bms_monitor_handler.ltc_errors[r_code]++;
    }

    return false;
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_init(void *data) {
    EAGLETRT_API_UNUSED(data);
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

    (void)prv_bms_monitor_report_error(bms_manager_api_read_configuration());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_a(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_A));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_B));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_c(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_C));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_volt_d(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_voltages(BMS_MANAGER_VOLTAGE_REGISTER_D));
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

    (void)prv_bms_monitor_report_error(bms_manager_api_read_temperatures(BMS_MANAGER_TEMPERATURE_REGISTER_A));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_temp_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_temperatures(BMS_MANAGER_TEMPERATURE_REGISTER_B));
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

    (void)prv_bms_monitor_report_error(bms_manager_api_read_configuration());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_a(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_A, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_B, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_c(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_C, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pup_d(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_D, BMS_MANAGER_OPEN_WIRE_OPERATION_PUP));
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

    (void)prv_bms_monitor_report_error(bms_manager_api_read_configuration());
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_a(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_A, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_b(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_B, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_c(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_C, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD));
}

EAGLETRT_STATIC void prv_bms_monitor_fsm_do_read_open_wire_pud_d(void *data) {
    EAGLETRT_API_UNUSED(data);

    (void)prv_bms_monitor_report_error(bms_manager_api_read_open_wire_voltages(BMS_MANAGER_VOLTAGE_REGISTER_D, BMS_MANAGER_OPEN_WIRE_OPERATION_PUD));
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
    return fsm_api_init(
        &bms_monitor_handler.fsm,
        bms_monitor_fsm_states,
        BMS_MONITOR_FSM_STATE_COUNT,
        BMS_MONITOR_FSM_STATE_INIT);
}

enum FSMReturnCode bms_monitor_fsm_routine(void) {
    bms_monitor_handler.fsm_state = (enum BmsMonitorFsmState)fsm_api_get_state(&bms_monitor_handler.fsm);
    return fsm_api_run_state(&bms_monitor_handler.fsm, NULL);
}

enum BmsMonitorFsmState bms_monitor_fsm_get_state(void) {
    return bms_monitor_handler.fsm_state;
}

uint16_t bms_monitor_fsm_get_error_count(const enum BmsManagerReturnCode code) {
    if (code >= BMS_MANAGER_RC_COUNT) {
        return 0U;
    }
    return bms_monitor_handler.ltc_errors[code];
}
