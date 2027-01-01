/*!
 * \file flash-control.h
 * \date 2027-01-01
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Data types and structures for the flash procedure control
 */

#ifndef FLASH_CONTROL_H
#define FLASH_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#include "cellboard-def.h"
#include "watchdogs-api.h"

/*! \brief Time without flashing messages after which the flash of another cellboard is considered finished in ms */
#define FLASHING_TIMEOUT (500U)

/*!
 * \brief Return code for the flash control module functions
 */
enum FlashReturnCodes {
    FLASH_RC_OK,   /*!< The function executed successfully */
    FLASH_RC_ERROR /*!< The flash cannot be started */
};

/*!
 * \brief Type definition for the flash control handler structure
 *
 * \attention This structure should not be used outside of this module
 */
struct FlashHandler {
    struct Watchdog flashing_timeout; /*!< The watchdog restarted by every flashing message of another cellboard */
    system_reset_callback reset;      /*!< The function that resets the microcontroller */
    bool flashing;                    /*!< True if another cellboard is being flashed, false otherwise */
};

#endif // FLASH_CONTROL_H
