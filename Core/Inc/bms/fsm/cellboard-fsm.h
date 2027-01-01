/*!
 * \file cellboard-fsm.h
 * \date 2026-12-24
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Data types and structures for the cellboard FSM
 */

#ifndef CELLBOARD_FSM_H
#define CELLBOARD_FSM_H

/*!
 * \brief States of the cellboard FSM
 */
enum CellboardFsmState {
    CELLBOARD_FSM_STATE_INIT,      /*!< Initialize the modules and run the POST */
    CELLBOARD_FSM_STATE_IDLE,      /*!< Wait for a request */
    CELLBOARD_FSM_STATE_FATAL,     /*!< At least a fault is set, wait for it to be cleared or for a flash */
    CELLBOARD_FSM_STATE_FLASH,     /*!< Flash procedure */
    CELLBOARD_FSM_STATE_BALANCING, /*!< Balancing, the discharge and cooldown phases are handled by the balancing module */
    CELLBOARD_FSM_STATE_COUNT      /*!< Number of states */
};

#endif // CELLBOARD_FSM_H
