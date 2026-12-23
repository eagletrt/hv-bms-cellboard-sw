/*!
 * \file cellboard-tasks.h
 * \date 2026-12-23
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Data types and structures for the cellboard tasks
 */

#ifndef CELLBOARD_TASKS_H
#define CELLBOARD_TASKS_H

#include <stdint.h>

/*!
 * \brief IDs of the cellboard tasks
 *
 * \details The IDs are sequential and start from 0, as required by the tasks module,
 * so they can be used directly as indices of the task list
 */
enum CellboardTasksID : uint8_t {
    CELLBOARD_TASK_RUN_ADC,         /*!< Start the ADC conversion of the cell temperatures */
    CELLBOARD_TASK_RUN_BMS_FSM,     /*!< Run the BMS monitor FSM */
    CELLBOARD_TASK_RUN_CONTROL_FSM, /*!< Run the main control FSM */
    CELLBOARD_TASK_PROCESS_TX,      /*!< Send the queued CAN frames */
    CELLBOARD_TASK_PROCESS_RX,      /*!< Dispatch the received CAN frames */
    CELLBOARD_TASK_LED,             /*!< Update the state of the LED */
    CELLBOARD_TASKS_COUNT           /*!< Number of tasks */
};

#endif // CELLBOARD_TASKS_H
