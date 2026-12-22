/**
 * \brief tasks.c
 * \date 2024-05-16
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 *
 * \brief Tasks that have to be executed at a certain interval
 */

#include "tasks.h"

#include <stdint.h>
#include <string.h>

#include "bms-manager-api.h"
#include "sensing-api.h"
#include "cellboard-def.h"
#include "timebase.h"

#ifdef CONF_TASKS_MODULE_ENABLE

EAGLETRT_STATIC struct TaskHandler htasks;

/** \brief Start the temperatures conversion */
void prv_tasks_read_temperatures(void) {
    (void)sensing_api_start_conversion();
}

/** \brief Run the bms manager procedures */
void prv_tasks_run_bms_manager(void) {
    bms_manager_api_routine();
}

enum TasksReturnCode tasks_init(milliseconds_t resolution) {
    if (resolution == 0U) {
        resolution = 1U;
    }
    memset(&htasks, 0U, sizeof(htasks));

    // Initialize the tasks with the X macro
#define TASKS_X(NAME, ENABLED, START, INTERVAL, EXEC)                                               \
    do {                                                                                            \
        htasks.tasks[TASKS_NAME_TO_ID(NAME)].id = TASKS_NAME_TO_ID(NAME);                           \
        htasks.tasks[TASKS_NAME_TO_ID(NAME)].start = (START);                                       \
        htasks.tasks[TASKS_NAME_TO_ID(NAME)].interval = TIMEBASE_MS_TO_TICKS(INTERVAL, resolution); \
        htasks.tasks[TASKS_NAME_TO_ID(NAME)].exec = (EXEC);                                         \
        htasks.tasks[TASKS_NAME_TO_ID(NAME)].enabled = (ENABLED);                                   \
    } while (0U);

    TASKS_X_LIST
#undef TASKS_X

    return TASKS_RC_OK;
}

struct Task *tasks_get_task(const enum TasksId task_id) {
    if (task_id >= TASKS_ID_COUNT) {
        return NULL;
    }
    return &htasks.tasks[task_id];
}

ticks_t tasks_get_start(const enum TasksId task_id) {
    if (task_id >= TASKS_ID_COUNT) {
        return 0U;
    }
    return htasks.tasks[task_id].start;
}

ticks_t tasks_get_interval(const enum TasksId task_id) {
    if (task_id >= TASKS_ID_COUNT) {
        return 0U;
    }
    return htasks.tasks[task_id].interval;
}

tasks_callback tasks_get_callback(const enum TasksId task_id) {
    if (task_id >= TASKS_ID_COUNT) {
        return 0U;
    }
    return htasks.tasks[task_id].exec;
}

enum TasksReturnCode tasks_set_enable(const enum TasksId task_id, const bool enabled) {
    if (task_id >= TASKS_ID_COUNT) {
        return TASKS_RC_INVALID_ID;
    }
    htasks.tasks[task_id].enabled = enabled;
    return TASKS_RC_OK;
}

bool tasks_is_enabled(const enum TasksId task_id) {
    if (task_id >= TASKS_ID_COUNT) {
        return false;
    }
    return htasks.tasks[task_id].enabled;
}

#ifdef CONF_TASKS_STRINGS_ENABLE

EAGLETRT_STATIC char *tasks_module_name = "tasks";

EAGLETRT_STATIC char *tasks_return_code_name[] = {
    [TASKS_OK] = "ok"
};

EAGLETRT_STATIC char *tasks_return_code_descritpion[] = {
    [TASKS_OK] = "executed successfully"
};

#define TASKS_X(NAME, START, INTERVAL, EXEC) [TASKS_NAME_TO_ID(NAME)] = #NAME,
EAGLETRT_STATIC char *tasks_id_name[] = {
    TASKS_X_LIST
};
#undef TASKS_X

#endif // CONF_TASKS_STRINGS_ENALBE

#endif // CONF_TASKS_MODULE_ENABLE
