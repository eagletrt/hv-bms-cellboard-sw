/*!
 * \file cellboard-tasks-api.c
 * \date 2026-12-23
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Tasks that have to be executed at a certain interval
 */

#include "cellboard-tasks-api.h"

#include "bms-monitor-fsm.h"
#include "can-communication-api.h"
#include "cellboard-conf.h"
#include "cellboard-fsm-api.h"
#include "eagletrt-api.h"
#include "sensing-api.h"
#include "led-api.h"
#include "tasks.h"

/*! \brief Handler of the cellboard tasks */
EAGLETRT_STATIC struct TasksHandler cellboard_tasks_handler;

/*! \brief Return code of the last routine, used to log only its changes */
EAGLETRT_STATIC enum TasksReturnCode cellboard_tasks_last_routine_rc;

/*! \brief Function that returns the current tick in ms, used by the LED task */
EAGLETRT_STATIC task_tick_callback cellboard_tasks_get_tick;

/*!
 * \brief Start the ADC conversion of the cell temperatures
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_run_adc(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    sensing_api_start_conversion();
}

/*!
 * \brief Run a step of the BMS monitor FSM, which communicates with the LTCs
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_run_bms_fsm(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    bms_monitor_fsm_routine();
}

/*!
 * \brief Run the main control FSM
 *
 * \details The INIT state is run before the main loop, because it also initializes the tasks
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_run_control_fsm(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    EAGLETRT_API_UNUSED(cellboard_fsm_api_run(NULL));
}

/*!
 * \brief Send the queued frames of every CAN network
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_process_tx(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    for (enum CanCommunicationNetwork network = 0; network < CAN_COMMUNICATION_NETWORK_COUNT; ++network) {
        // TODO: Handle return codes
        EAGLETRT_API_UNUSED(can_communication_api_process_tx(network));
    }
}

/*!
 * \brief Dispatch the received frames of every CAN network
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_process_rx(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    for (enum CanCommunicationNetwork network = 0; network < CAN_COMMUNICATION_NETWORK_COUNT; ++network) {
        // TODO: Handle return codes
        EAGLETRT_API_UNUSED(can_communication_api_process_rx(network));
    }
}

/*!
 * \brief Update the state of the LED
 *
 * \param[in] task_id Unused
 */
EAGLETRT_STATIC void prv_cellboard_tasks_led(uint8_t task_id) {
    EAGLETRT_API_UNUSED(task_id);
    led_api_routine(cellboard_tasks_get_tick());
}

/*!
 * \brief Task initializer, repeats 0 means the task runs forever
 *
 * \details The start spreads the first executions over consecutive ticks
 *
 * \param id The ID of the task
 * \param period The interval between two executions in ms
 * \param fn The function executed by the task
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

/*! \brief List of the cellboard tasks, indexed by \ref CellboardTasksID */
EAGLETRT_STATIC TaskList cellboard_control_tasks = {
    TASK(CELLBOARD_TASK_RUN_ADC, CELLBOARD_TASKS_ADC_INTERVAL_MS, prv_cellboard_tasks_run_adc),
    TASK(CELLBOARD_TASK_RUN_BMS_FSM, CELLBOARD_TASKS_BMS_FSM_INTERVAL_MS, prv_cellboard_tasks_run_bms_fsm),
    TASK(CELLBOARD_TASK_RUN_CONTROL_FSM, CELLBOARD_TASKS_CONTROL_FSM_INTERVAL_MS, prv_cellboard_tasks_run_control_fsm),
    TASK(CELLBOARD_TASK_PROCESS_TX, CELLBOARD_TASKS_PROCESS_TX_INTERVAL_MS, prv_cellboard_tasks_process_tx),
    TASK(CELLBOARD_TASK_PROCESS_RX, CELLBOARD_TASKS_PROCESS_RX_INTERVAL_MS, prv_cellboard_tasks_process_rx),
    TASK(CELLBOARD_TASK_LED, CELLBOARD_TASKS_LED_INTERVAL_MS, prv_cellboard_tasks_led)
};

enum TasksReturnCode cellboard_tasks_api_init(task_tick_callback tick_callback) {
    if (tick_callback == NULL) {
        return TASKS_RC_NULL_POINTER;
    }

    cellboard_tasks_get_tick = tick_callback;

    cellboard_tasks_last_routine_rc = TASKS_RC_OK;

    const enum TasksReturnCode return_code = tasks_api_init(&cellboard_tasks_handler, cellboard_control_tasks, CELLBOARD_TASKS_COUNT, tick_callback);

    return return_code;
}

enum TasksReturnCode cellboard_tasks_api_routine(void) {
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