/*!
 * \file discharge-temp-api.c
 * \date 2026-12-02
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Discharge resistors temperature measurment
 */

#include "discharge-temp-api.h"

#include <string.h>

#include "cellboard-def.h"
#include "eagletrt-api.h"

EAGLETRT_STATIC struct DischargeTempHandler discharge_temp_handler;

enum DischargeTempReturnCode discharge_temp_api_init(void) {
    memset(&discharge_temp_handler, 0U, sizeof(discharge_temp_handler));
    return DISCHARGE_TEMP_RC_OK;
}

enum DischargeTempReturnCode discharge_temp_api_update_value(const size_t index, const celsius value) {
    if (index >= CELLBOARD_SEGMENT_DISCHARGE_TEMP_COUNT) {
        return DISCHARGE_TEMP_RC_OUT_OF_BOUNDS;
    }
    discharge_temp_handler.temperatures[index] = value;
    return DISCHARGE_TEMP_RC_OK;
}

const discharge_temp *discharge_temp_api_get_values(void) {
    return &discharge_temp_handler.temperatures;
}
