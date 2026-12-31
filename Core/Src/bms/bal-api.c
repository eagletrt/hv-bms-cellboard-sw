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
#include "bms-manager-api.h"
#include "cellboard-watchdogs-api.h"
#include "eagletrt-api.h"
#include "cellboard-def.h"
#include "volt-api.h"

EAGLETRT_STATIC struct BalHandler balancing_handler;

/*! \brief The timeout callback (not needed as the module looks if the watchdogs have timed out)*/
void prv_bal_api_timeout(void *context) {
    EAGLETRT_API_UNUSED(context);
}

enum BalReturnCode bal_api_init(void) {
    memset(&balancing_handler, 0U, sizeof(balancing_handler));

    // Set default balancing parameters
    balancing_handler.params.target = BAL_TARGET_MAX_V;
    balancing_handler.params.threshold = BAL_THRESHOLD_MAX_V;

    balancing_handler.period = BAL_DEFAULT_PERIOD;
    balancing_handler.duty_cycle = BAL_DEFAULT_DUTY_CYCLE;

    balancing_handler.status = BAL_STATUS_STOPPED;

    // Initialize main balancing watchdogs
    cellboard_watchdogs_api_init_watchdog(&balancing_handler.discharge_watchdog, BAL_DEFAULT_PERIOD * BAL_DEFAULT_DUTY_CYCLE, prv_bal_api_timeout, NULL);
    cellboard_watchdogs_api_init_watchdog(&balancing_handler.cooldown_watchdog, BAL_DEFAULT_PERIOD * (1 - BAL_DEFAULT_DUTY_CYCLE), prv_bal_api_timeout, NULL);

    cellboard_watchdogs_api_init_watchdog(&balancing_handler.timeout_watchdog, BAL_TIMEOUT_MS, prv_bal_api_timeout, NULL);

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
    cellboard_watchdogs_api_restart(&balancing_handler.timeout_watchdog);
    cellboard_watchdogs_api_start(&balancing_handler.cooldown_watchdog);

    balancing_handler.status = BAL_STATUS_PAUSED;
    return BAL_OK;
}

enum BalReturnCode bal_api_stop(void) {
    // Check actual balancing status
    if (!bal_api_is_active()) {
        return BAL_OK;
    }

    // Set discharge configuration
    bms_manager_api_set_discharge_cells(0U);

    // Stop watchdog
    cellboard_watchdogs_api_reset(&balancing_handler.timeout_watchdog);
    cellboard_watchdogs_api_reset(&balancing_handler.cooldown_watchdog);
    cellboard_watchdogs_api_reset(&balancing_handler.discharge_watchdog);
    balancing_handler.status = BAL_STATUS_STOPPED;
    return BAL_OK;
}

enum BalReturnCode bal_routine(void) {
}