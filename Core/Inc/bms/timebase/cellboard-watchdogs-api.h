/*!
 * \file cellboard-watchdogs-api.h
 * \date 2026-12-23
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Single pool of watchdogs shared by the whole firmware
 *
 * \details Errors of the pool or of its usage set CELLBOARD_FAULTS_WATCHDOGS
 *
 * \attention Must not be used from an interrupt
 */

#ifndef CELLBOARD_WATCHDOGS_API_H
#define CELLBOARD_WATCHDOGS_API_H

#include <stdbool.h>

#include "cellboard-def.h"
#include "cellboard-watchdogs.h"
#include "watchdogs-api.h"

/*!
 * \brief Initialize the shared pool of watchdogs
 *
 * \param[in] get_tick The function that returns the current tick in milliseconds, it must be monotonic
 *
 * \returns The return code of watchdogs_api_init_pool, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_init(watchdog_tick_callback get_tick);

/*!
 * \brief Execute the callback of every watchdog that has timed out
 *
 * \returns The return code of watchdogs_api_routine, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_routine(void);

/*!
 * \brief Initialize a watchdog without starting it
 *
 * \param[out] watchdog The watchdog to initialize
 * \param[in] timeout The time after which the watchdog times-out in ms
 * \param[in] callback The function executed when the watchdog times-out
 * \param[in] context The pointer passed to the callback, may be NULL
 *
 * \returns The return code of watchdogs_api_init_watchdog, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_init_watchdog(struct Watchdog *watchdog,
                                                              milliseconds timeout,
                                                              watchdog_timeout_callback callback,
                                                              void *context);

/*!
 * \brief Start a watchdog, a timed out watchdog cannot be started
 *
 * \param[in,out] watchdog The watchdog
 *
 * \returns The return code of watchdogs_api_watchdog_start, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_start(struct Watchdog *watchdog);

/*!
 * \brief Stop a watchdog, a timed out watchdog cannot be stopped
 *
 * \param[in,out] watchdog The watchdog
 *
 * \returns The return code of watchdogs_api_watchdog_stop, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_stop(struct Watchdog *watchdog);

/*!
 * \brief Restart a watchdog no matter its state
 *
 * \param[in,out] watchdog The watchdog
 *
 * \returns The return code of watchdogs_api_watchdog_restart, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_restart(struct Watchdog *watchdog);

/*!
 * \brief Move a watchdog back to the not running state without executing its callback
 *
 * \param[in,out] watchdog The watchdog
 *
 * \returns The return code of watchdogs_api_watchdog_reset, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_reset(struct Watchdog *watchdog);

/*!
 * \brief Replenish the time of a running watchdog
 *
 * \param[in,out] watchdog The watchdog
 *
 * \returns The return code of watchdogs_api_watchdog_pet, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_pet(struct Watchdog *watchdog);

/*!
 * \brief Signal liveness: a running watchdog is petted, a timed out one is restarted, a stopped one is left stopped
 *
 * \param[in,out] watchdog The watchdog
 *
 * \returns The return code of watchdogs_api_watchdog_feed, WATCHDOG_RC_OK on success
 */
enum WatchdogReturnCode cellboard_watchdogs_api_feed(struct Watchdog *watchdog);

/*!
 * \brief Check if a watchdog is running
 *
 * \param[in] watchdog The watchdog
 *
 * \returns true if the watchdog is running, false otherwise
 */
bool cellboard_watchdogs_api_is_running(struct Watchdog *watchdog);

/*!
 * \brief Check if a watchdog has timed out
 *
 * \param[in] watchdog The watchdog
 *
 * \returns true if the watchdog has timed out, false otherwise
 */
bool cellboard_watchdogs_api_is_timed_out(struct Watchdog *watchdog);

#endif // CELLBOARD_WATCHDOGS_API_H
