/*!
 * \file serializer-tasks.h
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Data types and structures for the CAN serializer tasks
 */

#ifndef SERIALIZER_TASKS_H
#define SERIALIZER_TASKS_H

#include <stdint.h>

#include "serializer.h"

/*!
 * \brief Enum for the different serializer tasks
 */
enum SerializerTasksID : uint8_t {
    SERIALIZER_TASKS_SEND_STATUS,                /*!< Send the status message */
    SERIALIZER_TASKS_SEND_ERRORS,                /*!< Send the errors message */
    SERIALIZER_TASKS_SEND_VOLTAGE,               /*!< Send the cell voltages message */
    SERIALIZER_TASKS_SEND_VOLTAGE_INFO,          /*!< Send the cell voltages info message */
    SERIALIZER_TASKS_SEND_TEMPERATURE,           /*!< Send the cell temperatures message */
    SERIALIZER_TASKS_SEND_TEMPERATURE_INFO,      /*!< Send the cell temperatures info message */
    SERIALIZER_TASKS_SEND_BALANCING,             /*!< Send the balancing status message */
    SERIALIZER_TASKS_SEND_BALANCING_TEMPERATURE, /*!< Send the discharge resistors temperatures message */
    SERIALIZER_TASKS_SEND_VERSION,               /*!< Send the firmware version message */
    SERIALIZER_TASKS_SEND_VERSION_INFO,          /*!< Send the firmware version info message */
    SERIALIZER_TASKS_SEND_LIBCAN_VERSION,        /*!< Send the libcan version message */
    SERIALIZER_TASKS_SEND_LIBCAN_VERSION_INFO,   /*!< Send the libcan version info message */
    SERIALIZER_TASKS_COUNT                       /*!< Number of tasks */
};

/*!
 * \brief Priority of a serializer task
 *
 * \details It does not change the execution order, it selects the tasks to suppress
 */
enum SerializerTasksPriority {
    SERIALIZER_TASKS_PRIORITY_LOW,  /*!< Low priority */
    SERIALIZER_TASKS_PRIORITY_HIGH, /*!< High priority */
};

/*!
 * \brief Return codes for the serializer tasks
 */
enum SerializerTasksReturnCode {
    SERIALIZER_TASKS_RC_OK,            /*!< The operation was successful */
    SERIALIZER_TASKS_RC_ERROR,         /*!< An error occurred */
    SERIALIZER_TASKS_RC_NULL_POINTER,  /*!< A NULL pointer was passed to the function */
    SERIALIZER_TASKS_RC_INVALID_PERIOD /*!< A task has an invalid period */
};

/*!
 * \brief Function pointer type for the serializer functions that build a message
 */
typedef enum SerializerReturnCode (*serializer_task_function)(struct SerializerMessage *message);

/*!
 * \brief Description of a periodic serializer task
 *
 * \details The tasks are stored in a table indexed by \ref SerializerTasksID, so the ID is not repeated here
 */
struct SerializerTask {
    enum SerializerTasksPriority priority; /*!< The task priority */
    int32_t period_ms;                     /*!< The task period in milliseconds */
    serializer_task_function function;     /*!< The function to call to build the message */
};

#endif // SERIALIZER_TASKS_H
