/*!
 * \file cellboard-watchdogs-api.c
 * \date 2026-12-23
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Single pool of watchdogs shared by the whole firmware
 */

#include "cellboard-watchdogs-api.h"

#include "cellboard-faults-api.h"
#include "eagletrt-api.h"

EAGLETRT_STATIC struct WatchdogHandler cellboard_watchdogs_handler;

/*!
 * \brief Set the watchdogs fault if a return code is an error
 *
 * \details BUSY, NOT_RUNNING and TIMED_OUT describe the state of the watchdog
 *          and are left to the caller, every other code that is not OK is an
 *          error of the pool or of its usage
 *
 * \param[in] return_code The return code of a watchdog function
 *
 * \return The same return code, unchanged
 */
EAGLETRT_STATIC enum WatchdogReturnCode prv_check(const enum WatchdogReturnCode return_code) {
    switch (return_code) {
        case WATCHDOG_RC_OK:
        case WATCHDOG_RC_BUSY:
        case WATCHDOG_RC_NOT_RUNNING:
        case WATCHDOG_RC_TIMED_OUT:
            break;

        case WATCHDOG_RC_NULL_POINTER:
        case WATCHDOG_RC_UNINITIALIZED:
        case WATCHDOG_RC_TEMPORAL_DISCONTINUITY:
        case WATCHDOG_RC_ERROR:
        default:
            // Only the first error is logged, a broken pool would fail at every routine.
            // Never called from an interrupt: the watchdog pool is only used by the main loop
            if (!cellboard_faults_api_is_set(CELLBOARD_FAULTS_WATCHDOGS)) {
                // LOG ERROR
            }
            EAGLETRT_API_UNUSED(cellboard_faults_api_set(CELLBOARD_FAULTS_WATCHDOGS));
            break;
    }

    return return_code;
}

enum WatchdogReturnCode cellboard_watchdogs_api_init(const watchdog_tick_callback get_tick) {
    return prv_check(watchdogs_api_init_pool(&cellboard_watchdogs_handler, get_tick));
}

enum WatchdogReturnCode cellboard_watchdogs_api_routine(void) {
    return prv_check(watchdogs_api_routine(&cellboard_watchdogs_handler));
}

enum WatchdogReturnCode cellboard_watchdogs_api_init_watchdog(struct Watchdog *const watchdog,
                                                              const milliseconds timeout,
                                                              const watchdog_timeout_callback callback,
                                                              void *const context) {
    return prv_check(watchdogs_api_init_watchdog(watchdog, timeout, callback, context));
}

enum WatchdogReturnCode cellboard_watchdogs_api_start(struct Watchdog *const watchdog) {
    return prv_check(watchdogs_api_watchdog_start(&cellboard_watchdogs_handler, watchdog));
}

enum WatchdogReturnCode cellboard_watchdogs_api_stop(struct Watchdog *const watchdog) {
    return prv_check(watchdogs_api_watchdog_stop(&cellboard_watchdogs_handler, watchdog));
}

enum WatchdogReturnCode cellboard_watchdogs_api_restart(struct Watchdog *const watchdog) {
    return prv_check(watchdogs_api_watchdog_restart(&cellboard_watchdogs_handler, watchdog));
}

enum WatchdogReturnCode cellboard_watchdogs_api_reset(struct Watchdog *const watchdog) {
    return prv_check(watchdogs_api_watchdog_reset(&cellboard_watchdogs_handler, watchdog));
}

enum WatchdogReturnCode cellboard_watchdogs_api_pet(struct Watchdog *const watchdog) {
    return prv_check(watchdogs_api_watchdog_pet(&cellboard_watchdogs_handler, watchdog));
}

enum WatchdogReturnCode cellboard_watchdogs_api_feed(struct Watchdog *const watchdog) {
    return prv_check(watchdogs_api_watchdog_feed(&cellboard_watchdogs_handler, watchdog));
}

bool cellboard_watchdogs_api_is_running(struct Watchdog *const watchdog) {
    return watchdogs_api_watchdog_is_running(watchdog);
}

bool cellboard_watchdogs_api_is_timed_out(struct Watchdog *const watchdog) {
    return watchdogs_api_watchdog_is_timed_out(watchdog);
}
