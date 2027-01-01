/*!
 * \file flash-control-api.c
 * \date 2027-01-01
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Flash procedure control: resets the microcontroller when this cellboard is the
 *        target, so that the bootloader can load the new firmware
 */

#include "flash-control-api.h"

#include "bal-api.h"
#include "cellboard-fsm-api.h"
#include "cellboard-watchdogs-api.h"
#include "eagletrt-api.h"
#include "eagletrt.h"
#include "flash-control.h"
#include "identity-api.h"
#include <string.h>

/*! \brief The global flash control handler */
EAGLETRT_STATIC struct FlashHandler flash_handler;

/*!
 * \brief Callback executed when no flashing message for another cellboard is received in time
 *
 * \param[in] context Unused
 */
EAGLETRT_STATIC void prv_flash_timeout(void *context) {
    EAGLETRT_API_UNUSED(context);

    flash_handler.flashing = false;
}

enum FlashReturnCodes flash_api_init(system_reset_callback reset) {
    memset(&flash_handler, 0, sizeof(flash_handler));

    flash_handler.flashing = false;
    flash_handler.reset = reset;

    cellboard_watchdogs_api_init_watchdog(&flash_handler.flashing_timeout, FLASHING_TIMEOUT, prv_flash_timeout, NULL);

    return FLASH_RC_OK;
}

bool flash_api_is_flashing(void) {
    return flash_handler.flashing;
}

enum FlashReturnCodes flash_api_handle_message(uint8_t cell_id) {

    bool is_target = (cell_id == identity_api_get_cellboard_id());

    if (is_target && !bal_api_is_discharging()) {
        flash_handler.reset();
        return FLASH_RC_OK;
    }
    if (!is_target) {
        flash_handler.flashing = true;
        cellboard_watchdogs_api_restart(&flash_handler.flashing_timeout);
        return FLASH_RC_OK;
    }
    return FLASH_RC_ERROR;
}