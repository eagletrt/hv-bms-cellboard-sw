/*!
 * \file cellboard-tasks-api.c
 * \date 2026-12-23
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Tasks that have to be executed at a certain interval
 */

#include "cellboard-tasks-api.h"

#include "bms-monitor-fsm.h"
#include "cellboard-conf.h"
#include "eagletrt-api.h"

EAGLETRT_STATIC struct TasksHandler cellboard_tasks_handler;

/*! \brief Return code of the last routine, used to log only its changes */
EAGLETRT_STATIC enum TasksReturnCode cellboard_tasks_last_routine_rc;

/*!
 * \brief 
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_run_adc(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
}

/*!
 * \brief 
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_run_bms_fsm(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    bms_monitor_fsm_routine();
}
/*!
 * \brief 
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_run_control_fsm(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
}

/*!
 * \brief Task initializer, repeats 0 means the task runs forever
 *
 * \details The start spreads the first executions over consecutive ticks
 */
#define TASK(id, period, fn)          \
    [(id)] = {                        \
        .task_id = (id),              \
        .state = TASKS_STATE_ENABLED, \
        .repeats = 0U,                \
        .function = (fn),             \
        .interval = (period),         \
        .start = (id),                \
    }

EAGLETRT_STATIC TaskList mainboard_control_tasks = {
    TASK(CELLBOARD_TASK_RUN_ADC, CELLBOARD_TASKS_ADC_INTERVAL_MS, prv_cellboard_tasks_run_adc),
    TASK(CELLBOARD_TASK_RUN_BMS_FSM, CELLBOARD_TASKS_BMS_FSM_INTERVAL_MS, prv_cellboard_tasks_run_bms_fsm),
    TASK(CELLBOARD_TASK_RUN_CONTROL_FSM, CELLBOARD_TASKS_CONTROL_FSM_INTERVAL_MS, prv_cellboard_tasks_run_control_fsm),
};

enum TasksReturnCode cellboard_tasks_api_init(task_tick_callback tick_callback) {
    if (tick_callback == NULL) {
        return TASKS_RC_NULL_POINTER;
    }

    cellboard_tasks_last_routine_rc = TASKS_RC_OK;

    const enum TasksReturnCode return_code = tasks_api_init(&cellboard_tasks_handler, mainboard_control_tasks, CELLBOARD_TASKS_COUNT, tick_callback);

    return return_code;
}

enum TasksReturnCode mainboard_tasks_api_routine(void) {
    const enum TasksReturnCode return_code = tasks_api_routine(&cellboard_tasks_handler);

    // Run at every main loop iteration, only the change is logged
    if (return_code != cellboard_tasks_last_routine_rc) {
        if (return_code != TASKS_RC_OK) {
            // LOG ERROR
        } else {
            // LOG RETURN TO NORMAL
        }
        cellboard_tasks_last_routine_rc = return_code;
    }
    return return_code;
}