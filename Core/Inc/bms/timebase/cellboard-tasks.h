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

enum CellboardTasksID : uint8_t {
    CELLBOARD_TASK_RUN_ADC,
    CELLBOARD_TASK_RUN_BMS_FSM,
    CELLBOARD_TASK_RUN_CONTROL_FSM,
    CELLBOARD_TASK_PROCESS_TX,
    CELLBOARD_TASK_PROCESS_RX,
    CELLBOARD_TASKS_COUNT /*!< Number of tasks */
};

#endif // CELLBOARD_TASKS_H
