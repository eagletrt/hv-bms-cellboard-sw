/*!
 * \file bal.h
 * \date 2024-04-17
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Balancing handling functions
 */

#ifndef BAL_H
#define BAL_H

#include <stdbool.h>

#include "cellboard-def.h"

#include "watchdogs-api.h"

/*! \brief Balancing threshold range in V */
#define BAL_THRESHOLD_MIN_V (0.005F)
#define BAL_THRESHOLD_MAX_V (0.200F)

/*! \brief Balancing target range in V */
#define BAL_TARGET_MIN_V (2.8F)
#define BAL_TARGET_MAX_V (4.2F)

/*! \brief Balancing timeouts in ms */
#define BAL_TIMEOUT_MS (5000U)

/*! \brief Default period */
#define BAL_DEFAULT_PERIOD (1000U)

/*! \brief Default duty cycle*/
#define BAL_DEFAULT_DUTY_CYCLE (0.4F)
#define BAL_MAX_DUTY_CYCLE (0.8F)

/*!
 * \brief Return code for the balancing module functions
 */
enum BalReturnCode {
    BAL_OK,           /*<! The function executed succesfully */
    BAL_NULL_POINTER, /*<! A NULL pointer was given to a function */
    BAL_BUSY,         /*<! The function cannot be executed because the LTCs are busy */
    BAL_ERROR,        /*<! There was an error during balancing */
    BAL_TIMEOUT       /*<! The balancing procedure timed out*/
};

/*!
 * \brief Balancing status
 */
enum BalStatus {
    BAL_STATUS_STOPPED = 0U, /*<! The balancing procedure is stopped */
    BAL_STATUS_COOLDOWN,     /*<! The balancing procedure is paused, the cells are not discharging */
    BAL_STATUS_DISCHARCING,  /*<! The balancing procedure is active and the cells are discharging */
    BAL_STATUS_STARTING      /*!< The module recieved a balancing request and wants to start */
};

/*!
 * \brief Definition of the balancing parameters
 */
struct BalParams {
    volt target;    /*!< The minimum target voltage that can be reached while discharging in V */
    volt threshold; /*!< The minimum difference between the maximum and minimum cell voltage value that can be reached in V */
};

/*!
 * \brief Type definition for the balancing handler structure
 *
 * \attention This structure should not be used outside of this module
 *
 * \details The requested parameters are expected to be equals to the actual parameters
 */
struct BalHandler {
    struct Watchdog timeout_watchdog; /*!< The watchdog that stops the balancing procedure when timed out */

    struct Watchdog discharge_watchdog; /*!< The watchdog handling the discharge procedure */
    struct Watchdog cooldown_watchdog;  /*!< The watchdog handling the cooldown procedure */

    uint16_t period;  /*!< The total time of a balancing cycle */
    float duty_cycle; /*!< The duty cycle of the discharging period(0, 1)*/

    enum BalStatus status;   /*!< The actual balancing status */
    struct BalParams params; /*!< The balancing parameters */
};

#endif // BAL_H
