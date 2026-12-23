/*!
 * \file cellboard-tasks-api.h
 * \date 2026-12-23
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Tasks that have to be executed at a certain interval
 */

#ifndef CELLBOARD_TASKS_API_H
#define CELLBOARD_TASKS_API_H

#include "cellboard-tasks.h"
#include "tasks-api.h"

/*!
 * \brief Initialize the cellboard tasks
 *
 * \attention The modules used by the tasks have to be initialized before the first call to cellboard_tasks_api_routine
 *
 * \param[in] tick_callback The function that returns the current tick in milliseconds, it must be monotonic
 *
 * \returns The return code of the tasks module initialization, TASKS_RC_OK on success
 */
enum TasksReturnCode cellboard_tasks_api_init(task_tick_callback tick_callback);

/*!
 * \brief Run every cellboard task that is due
 *
 * \details This function has to be called at every iteration of the main loop
 *
 * \returns The return code of the tasks module routine, TASKS_RC_OK on success
 */
enum TasksReturnCode cellboard_tasks_api_routine(void);

#endif // CELLBOARD_TASKS_API_H
