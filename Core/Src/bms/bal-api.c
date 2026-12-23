/*!
 * \file bal-api.c
 * \date 2024-04-17
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Balancing handling functions
 */

#include "bal-api.h"

#include <stdint.h>
#include <string.h>

#include "bal.h"
#include "eagletrt-api.h"
#include "cellboard-def.h"
#include "timebase.h"
#include "volt-api.h"
#include "watchdog.h"

#ifdef CONF_BALANCING_MODULE_ENABLE

EAGLETRT_STATIC struct BalHandler balancing_handler;

void prv_bal_api_timeout(void) {
    // Stop balancing
    balancing_handler.event.type = FSM_EVENT_TYPE_BALANCING_STOP;
    fsm_event_trigger(&balancing_handler.event);
}

enum BalReturnCode bal_api_init(void) {
    memset(&balancing_handler, 0U, sizeof(balancing_handler));

    // Set default event
    balancing_handler.event.type = FSM_EVENT_TYPE_IGNORED;

    // Set default balancing parameters
    balancing_handler.params.target = BAL_TARGET_MAX_V;
    balancing_handler.params.threshold = BAL_THRESHOLD_MAX_V;

    balancing_handler.status = BAL_STATUS_STOPPED;

    // Initialize main balancing watchdog
    (void)watchdog_init(
        &balancing_handler.watchdog,
        TIMEBASE_MS_TO_TICKS(BAL_TIMEOUT_MS, timebase_get_resolution()),
        prv_bal_api_timeout);
    return BAL_OK;
}

// TODO: Handle unavailable watchdog
void bal_api_balancing_set_handle(bool start, volt target, volt threshold) {
    // Ignore stop command if not balancing
    if (!bal_api_is_active() && !start) {
        return;
    }

    // Update data
    constexpr float min_target = BAL_TARGET_MIN_V;
    constexpr float max_target = BAL_TARGET_MAX_V;
    constexpr float min_threshold = BAL_THRESHOLD_MIN_V;
    constexpr float max_threshold = BAL_THRESHOLD_MAX_V;
    balancing_handler.params.target = EAGLETRT_API_CLAMP(target, min_target, max_target);
    balancing_handler.params.threshold = EAGLETRT_API_CLAMP(threshold, min_threshold, max_threshold);

    // Reset watchdog for each new message
    const WatchdogReturnCode code = watchdog_reset(&balancing_handler.watchdog);
    switch (code) {
        case WATCHDOG_TIMED_OUT:
            watchdog_restart(&balancing_handler.watchdog);
            break;
        case WATCHDOG_OK:
        case WATCHDOG_NOT_RUNNING:
            break;
        default:
            return;
    }

    // Send event to the FSM
    if (bal_api_is_active() == !start) {
        balancing_handler.event.type = start ? FSM_EVENT_TYPE_BALANCING_START : FSM_EVENT_TYPE_BALANCING_STOP;
        fsm_event_trigger(&balancing_handler.event);
    }
}

bool bal_api_is_active(void) {
    return balancing_handler.status != BAL_STATUS_STOPPED;
}

bool bal_api_is_paused(void) {
    return balancing_handler.status == BAL_STATUS_PAUSED;
}

enum BalReturnCode bal_api_start(void) {
    // Check actual balancing state
    if (bal_api_is_active()) {
        return BAL_OK;
    }

    // Start watchdog
    const WatchdogReturnCode code = watchdog_restart(&balancing_handler.watchdog);
    if (code != WATCHDOG_OK && code != WATCHDOG_NOT_RUNNING) {
        return BAL_WATCHDOG_ERROR;
    }

    // Set discharge configuration
    const volt target = balancing_handler.params.target + balancing_handler.params.threshold;
    const bit_flag32 cells_to_discharge = volt_api_select_values_above_target(target);
    (void)bms_manager_api_set_discharge_cells(cells_to_discharge);
    // TODO: Set CELLBOARD_FAULTS_BALANCING if the discharged cells read from the LTCs do not match the requested ones

    balancing_handler.status = BAL_STATUS_DISCHARCING;
    return BAL_OK;
}

enum BalReturnCode bal_api_stop(void) {
    // Check actual balancing status
    if (!bal_api_is_active()) {
        return BAL_OK;
    }

    // Set discharge configuration
    (void)bms_manager_api_set_discharge_cells(0U);

    // Stop watchdog
    (void)watchdog_stop(&balancing_handler.watchdog);
    balancing_handler.status = BAL_STATUS_STOPPED;
    return BAL_OK;
}

enum BalReturnCode bal_api_pause(void) {
    if (!bal_api_is_active() || bal_api_is_paused()) {
        return BAL_OK;
    }
    // Set discharge configuration
    (void)bms_manager_api_set_discharge_cells(0U);
    balancing_handler.status = BAL_STATUS_PAUSED;
    return BAL_OK;
}

enum BalReturnCode bal_api_resume(void) {
    if ((bal_api_is_active() && !bal_api_is_paused()) || balancing_handler.status == BAL_STATUS_STOPPED) {
        return BAL_OK;
    }
    // Set discharge configuration
    const volt target = balancing_handler.params.target + balancing_handler.params.threshold;
    const bit_flag32 cells_to_discharge = volt_api_select_values_above_target(target);
    (void)bms_manager_api_set_discharge_cells(cells_to_discharge);
    balancing_handler.status = BAL_STATUS_DISCHARCING;
    return BAL_OK;
}

#ifdef CONF_BALANCING_STRINGS_ENABLE

EAGLETRT_STATIC char *bal_module_name = "balancing";

EAGLETRT_STATIC char *bal_return_code_name[] = {
    [BAL_OK] = "ok",
    [BAL_NULL_POINTER] = "null pointer",
    [BAL_BUSY] = "busy",
    [BAL_WATCHDOG_ERROR] = "watchdog error"
};

EAGLETRT_STATIC char *bal_return_code_description[] = {
    [BAL_OK] = "executed succesfully",
    [BAL_NULL_POINTER] = "attempt to dereference a null pointer",
    [BAL_BUSY] = "the target is busy",
    [BAL_WATCHDOG_ERROR] = "the internal watchdog encountered an error"
};

#endif // CONF_BALANCING_STRINGS_ENABLE

#endif // CONF_BALANCING_MODULE_ENABLE
