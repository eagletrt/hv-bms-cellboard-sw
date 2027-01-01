/*!
 * \file bal-api.c
 * \date 2024-04-17
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Balancing handling functions
 */

#include "bal-api.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "bal.h"
#include "bms-manager-api.h"
#include "cellboard-watchdogs-api.h"
#include "eagletrt-api.h"
#include "cellboard-def.h"
#include "volt-api.h"

EAGLETRT_STATIC struct BalHandler balancing_handler;

/*! \brief The timeout callback */
void prv_bal_api_timeout(void *context) {
    EAGLETRT_API_UNUSED(context);
    balancing_handler.status = BAL_STATUS_STOPPED;
}

/*! \brief Callback for the cooldown timeout */
void prv_bal_api_cooldown_end(void *context) {
    EAGLETRT_API_UNUSED(context);
    if (!bal_api_is_active()) {
        return;
    }
    cellboard_watchdogs_api_restart(&balancing_handler.discharge_watchdog);
    balancing_handler.status = BAL_STATUS_DISCHARCING;
}

/*! \brief Callback for the cooldown timeout */
void prv_bal_api_discharge_end(void *context) {
    EAGLETRT_API_UNUSED(context);
    if (!bal_api_is_active()) {
        return;
    }
    cellboard_watchdogs_api_restart(&balancing_handler.cooldown_watchdog);
    balancing_handler.status = BAL_STATUS_COOLDOWN;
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
    cellboard_watchdogs_api_init_watchdog(&balancing_handler.discharge_watchdog, BAL_DEFAULT_PERIOD * BAL_DEFAULT_DUTY_CYCLE, prv_bal_api_discharge_end, NULL);
    cellboard_watchdogs_api_init_watchdog(&balancing_handler.cooldown_watchdog, BAL_DEFAULT_PERIOD * (1 - BAL_DEFAULT_DUTY_CYCLE), prv_bal_api_cooldown_end, NULL);

    cellboard_watchdogs_api_init_watchdog(&balancing_handler.timeout_watchdog, BAL_TIMEOUT_MS, prv_bal_api_timeout, NULL);

    return BAL_OK;
}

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
    cellboard_watchdogs_api_restart(&balancing_handler.timeout_watchdog);

    if (!start) {
        balancing_handler.status = BAL_STATUS_STOPPED;
    } else if (balancing_handler.status == BAL_STATUS_STOPPED) {
        balancing_handler.status = BAL_STATUS_STARTING;
    }
}

enum BalReturnCode bal_api_update_duty_cycle(float duty_cycle) {
    // Needed to exclude NaNs
    if (!(duty_cycle <= BAL_MAX_DUTY_CYCLE && duty_cycle > 0)) {
        return BAL_ERROR;
    }

    // This is not intended behaviour on the library part but it works
    balancing_handler.discharge_watchdog.timeout = BAL_DEFAULT_PERIOD * duty_cycle;
    balancing_handler.cooldown_watchdog.timeout = BAL_DEFAULT_PERIOD * (1 - duty_cycle);
    balancing_handler.duty_cycle = duty_cycle;
    return BAL_OK;
}

bool bal_api_is_ready(void) {
    return balancing_handler.status == BAL_STATUS_STARTING;
}

bool bal_api_is_active(void) {
    return balancing_handler.status != BAL_STATUS_STOPPED;
}

bool bal_api_is_paused(void) {
    return balancing_handler.status == BAL_STATUS_COOLDOWN;
}

bool bal_api_is_discharging(void) {
    return balancing_handler.status == BAL_STATUS_DISCHARCING;
}

enum BalReturnCode bal_api_start(void) {

    // Start watchdog
    cellboard_watchdogs_api_restart(&balancing_handler.timeout_watchdog);
    cellboard_watchdogs_api_start(&balancing_handler.cooldown_watchdog);

    balancing_handler.status = BAL_STATUS_COOLDOWN;
    return BAL_OK;
}

enum BalReturnCode bal_api_stop(void) {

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
    if (cellboard_watchdogs_api_is_timed_out(&balancing_handler.timeout_watchdog)) {
        return BAL_TIMEOUT;
    }

    bit_flag32 cells = volt_api_select_values_above_target(balancing_handler.params.target + balancing_handler.params.threshold);

    switch (balancing_handler.status) {
        case BAL_STATUS_DISCHARCING:
            bms_manager_api_set_discharge_cells(cells);
            break;
        case BAL_STATUS_COOLDOWN:
            bms_manager_api_set_discharge_cells(0U);
            break;
        default:
            bms_manager_api_set_discharge_cells(0U);
            return BAL_TIMEOUT;
    }

    return BAL_OK;
}
