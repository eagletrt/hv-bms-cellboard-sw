/*!
 * \file flash-control-api.h
 * \date 2027-01-01
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Flash procedure control: resets the microcontroller when this cellboard is the
 *        target, so that the bootloader can load the new firmware
 */

#ifndef FLASH_CONTROL_API_H
#define FLASH_CONTROL_API_H

#include "flash-control.h"

/*!
 * \brief Initialize the internal flash control handler structure
 *
 * \attention The shared watchdogs have to be initialized before this function is called
 *
 * \param[in] reset The function that resets the microcontroller, it must not be NULL
 *
 * \retval FLASH_RC_OK
 */
enum FlashReturnCodes flash_api_init(system_reset_callback reset);

/*!
 * \brief Check if another cellboard is being flashed
 *
 * \returns bool True if a flashing message for another cellboard was received in the last FLASHING_TIMEOUT ms, false otherwise
 */
bool flash_api_is_flashing(void);

/*!
 * \brief Handle a received flashing message
 *
 * \details If this cellboard is the target the microcontroller is reset, so that the bootloader can load the new firmware.
 * Otherwise the other cellboard is considered flashing until no message is received for FLASHING_TIMEOUT ms
 *
 * \attention This function can reset the microcontroller
 *
 * \param[in] is_target True if the message is for this cellboard, false if it is for another one
 *
 * \retval FLASH_RC_ERROR if this cellboard is the target but its cells are discharging
 * \retval FLASH_RC_OK otherwise
 */
enum FlashReturnCodes flash_api_handle_message(bool is_target);

#endif // FLASH_CONTROL_API_H
