/*!
 * \file serializer-tasks-api.c
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief CAN serializer tasks definition
 *
 * \details The periods come from the libcan cycle times, which are the same for every cellboard
 */

#include "serializer-tasks-api.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "can-bms-api.h"
#include "can-bms.h"
#include "can-communication-api.h"
#include "eagletrt-api.h"
#include "serializer-api.h"

// Every task needs a slot in the tasks module
static_assert(SERIALIZER_TASKS_COUNT <= TASKS_MAX_COUNT, "Increase TASKS_MAX_COUNT");

/*! \brief Check that a message has the same cycle time for every cellboard */
#define SERIALIZER_TASKS_ASSERT_SAME_PERIOD(NAME)                                                           \
    static_assert(can_bms_cycle_time_tsaccellboard2##NAME == can_bms_cycle_time_tsaccellboard1##NAME &&     \
                      can_bms_cycle_time_tsaccellboard3##NAME == can_bms_cycle_time_tsaccellboard1##NAME && \
                      can_bms_cycle_time_tsaccellboard4##NAME == can_bms_cycle_time_tsaccellboard1##NAME && \
                      can_bms_cycle_time_tsaccellboard5##NAME == can_bms_cycle_time_tsaccellboard1##NAME && \
                      can_bms_cycle_time_tsaccellboard6##NAME == can_bms_cycle_time_tsaccellboard1##NAME,   \
                  "Cycle time mismatch")

SERIALIZER_TASKS_ASSERT_SAME_PERIOD(fsm);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(error);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(voltage);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(voltageinfo);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(temperature);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(temperatureinfo);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(balancing);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(balancingtemperature);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(version);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(versioninfo);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(libcanversion);
SERIALIZER_TASKS_ASSERT_SAME_PERIOD(libcanversioninfo);

#undef SERIALIZER_TASKS_ASSERT_SAME_PERIOD

EAGLETRT_STATIC struct TasksHandler serializer_tasks_handler;

/*!
 * \brief Table of the serializer tasks
 *
 * \details The high priority tasks are the ones the mainboard needs to monitor the cells
 */
EAGLETRT_STATIC const struct SerializerTask serializer_tasks[SERIALIZER_TASKS_COUNT] = {
    [SERIALIZER_TASKS_SEND_STATUS] = { SERIALIZER_TASKS_PRIORITY_HIGH, can_bms_cycle_time_tsaccellboard1fsm,                  serializer_api_get_status_message                 },
    [SERIALIZER_TASKS_SEND_ERRORS] = { SERIALIZER_TASKS_PRIORITY_HIGH, can_bms_cycle_time_tsaccellboard1error,                serializer_api_get_errors_message                 },
    [SERIALIZER_TASKS_SEND_VOLTAGE] = { SERIALIZER_TASKS_PRIORITY_HIGH, can_bms_cycle_time_tsaccellboard1voltage,              serializer_api_get_voltages_message               },
    [SERIALIZER_TASKS_SEND_VOLTAGE_INFO] = { SERIALIZER_TASKS_PRIORITY_HIGH, can_bms_cycle_time_tsaccellboard1voltageinfo,          serializer_api_get_voltage_info_message           },
    [SERIALIZER_TASKS_SEND_TEMPERATURE] = { SERIALIZER_TASKS_PRIORITY_HIGH, can_bms_cycle_time_tsaccellboard1temperature,          serializer_api_get_temperatures_message           },
    [SERIALIZER_TASKS_SEND_TEMPERATURE_INFO] = { SERIALIZER_TASKS_PRIORITY_HIGH, can_bms_cycle_time_tsaccellboard1temperatureinfo,      serializer_api_get_temperature_info_message       },
    [SERIALIZER_TASKS_SEND_BALANCING] = { SERIALIZER_TASKS_PRIORITY_LOW,  can_bms_cycle_time_tsaccellboard1balancing,            serializer_api_get_balancing_message              },
    [SERIALIZER_TASKS_SEND_BALANCING_TEMPERATURE] = { SERIALIZER_TASKS_PRIORITY_LOW,  can_bms_cycle_time_tsaccellboard1balancingtemperature, serializer_api_get_balancing_temperatures_message },
    [SERIALIZER_TASKS_SEND_VERSION] = { SERIALIZER_TASKS_PRIORITY_LOW,  can_bms_cycle_time_tsaccellboard1version,              serializer_api_get_version_message                },
    [SERIALIZER_TASKS_SEND_VERSION_INFO] = { SERIALIZER_TASKS_PRIORITY_LOW,  can_bms_cycle_time_tsaccellboard1versioninfo,          serializer_api_get_version_info_message           },
    [SERIALIZER_TASKS_SEND_LIBCAN_VERSION] = { SERIALIZER_TASKS_PRIORITY_LOW,  can_bms_cycle_time_tsaccellboard1libcanversion,        serializer_api_get_libcan_version_message         },
    [SERIALIZER_TASKS_SEND_LIBCAN_VERSION_INFO] = { SERIALIZER_TASKS_PRIORITY_LOW,  can_bms_cycle_time_tsaccellboard1libcanversioninfo,    serializer_api_get_libcan_version_info_message    },
};

/*!
 * \brief Callback shared by every serializer task
 *
 * \details Builds the message of the task, serializes it and adds it to the BMS network TX queue.
 * The frame is dropped if any step fails or the queue is full; the next execution of the task
 * sends updated values anyway
 *
 * \param[in] task_id The ID of the executed task, a \ref SerializerTasksID
 */
EAGLETRT_STATIC void prv_serializer_tasks_run(uint8_t task_id) {
    if (task_id >= SERIALIZER_TASKS_COUNT) {
        return;
    }

    struct SerializerMessage message = { 0 };
    if (serializer_tasks[task_id].function(&message) != SERIALIZER_RC_OK) {
        return;
    }

    struct CanCommunicationFrame frame = { .id = (uint32_t)message.id };
    const int length = can_bms_api_serialize_from_id(message.id, &message.payload, frame.data);
    if (length < 0 || length > (int)CAN_COMMUNICATION_FRAME_DATA_SIZE) {
        return;
    }
    frame.length = (uint8_t)length;
    EAGLETRT_API_UNUSED(can_communication_api_add_to_tx(CAN_COMMUNICATION_NETWORK_BMS, &frame));
}

enum SerializerTasksReturnCode serializer_tasks_api_init(task_tick_callback get_tick) {
    if (get_tick == NULL) {
        return SERIALIZER_TASKS_RC_NULL_POINTER;
    }

    memset(&serializer_tasks_handler, 0, sizeof(serializer_tasks_handler));

    TaskList tasks_list = { 0 };
    for (uint8_t i = 0U; i < SERIALIZER_TASKS_COUNT; ++i) {
        const int32_t period_ms = serializer_tasks[i].period_ms;
        if (period_ms <= 0 || period_ms > UINT16_MAX) {
            return SERIALIZER_TASKS_RC_INVALID_PERIOD;
        }

        tasks_list[i].task_id = i;
        tasks_list[i].state = TASKS_STATE_ENABLED;
        tasks_list[i].repeats = 0U; // Run forever
        tasks_list[i].function = prv_serializer_tasks_run;
        tasks_list[i].interval = (uint16_t)period_ms;
        tasks_list[i].start = i; // Spread the first executions over consecutive ticks
    }

    if (tasks_api_init(&serializer_tasks_handler, tasks_list, (uint8_t)SERIALIZER_TASKS_COUNT, get_tick) != TASKS_RC_OK) {
        return SERIALIZER_TASKS_RC_ERROR;
    }
    return SERIALIZER_TASKS_RC_OK;
}

enum SerializerTasksReturnCode serializer_tasks_api_routine(void) {
    if (tasks_api_routine(&serializer_tasks_handler) != TASKS_RC_OK) {
        return SERIALIZER_TASKS_RC_ERROR;
    }
    return SERIALIZER_TASKS_RC_OK;
}

enum SerializerTasksReturnCode serializer_tasks_api_suppress_comms(enum SerializerTasksPriority priority, bool suppress) {
    enum SerializerTasksReturnCode code = SERIALIZER_TASKS_RC_OK;

    // Keep going on failure so a single task does not leave the others in the wrong state
    for (uint8_t i = 0U; i < SERIALIZER_TASKS_COUNT; ++i) {
        if (serializer_tasks[i].priority != priority) {
            continue;
        }
        const enum TasksReturnCode task_code = suppress ? tasks_api_disable_task(&serializer_tasks_handler, i)
                                                        : tasks_api_enable_task(&serializer_tasks_handler, i);
        if (task_code != TASKS_RC_OK) {
            code = SERIALIZER_TASKS_RC_ERROR;
        }
    }
    return code;
}

uint16_t serializer_tasks_api_get_dropped_task_executions(void) {
    return tasks_api_get_dropped_task_executions(&serializer_tasks_handler);
}
