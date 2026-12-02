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

// TODO: Send discharge temperatures
EAGLETRT_STATIC struct DischargeTempHandler discharge_temp_handler;

// TODO: move to interface module
celsius prv_discharge_temp_api_volt_to_celsius(volt value) {
    constexpr volt min_limit = DISCHARGE_TEMP_MIN_LIMIT_V;
    constexpr volt max_limit = DISCHARGE_TEMP_MAX_LIMIT_V;

    // Value is converted in V and limited to fit the polynomial range
    value = EAGLETRT_API_CLAMP(value, min_limit, max_limit);
    const double val = value;
    const double val2 = val * val;
    const double val3 = val2 * val;
    const double val4 = val2 * val2;
    const double val5 = val4 * val;
    return DISCHARGE_TEMP_COEFF_0 +
           (DISCHARGE_TEMP_COEFF_1 * val) +
           (DISCHARGE_TEMP_COEFF_2 * val2) +
           (DISCHARGE_TEMP_COEFF_3 * val3) +
           (DISCHARGE_TEMP_COEFF_4 * val4) +
           (DISCHARGE_TEMP_COEFF_5 * val5);
}

enum DischargeTempReturnCode discharge_temp_api_init(void) {
    memset(&discharge_temp_handler, 0U, sizeof(discharge_temp_handler));
    return DISCHARGE_TEMP_RC_OK;
}

enum DischargeTempReturnCode discharge_temp_api_update_value(const size_t index, const volt value) {
    if (index >= CELLBOARD_SEGMENT_DISCHARGE_TEMP_COUNT) {
        return DISCHARGE_TEMP_RC_OUT_OF_BOUNDS;
    }
    discharge_temp_handler.temperatures[index] = prv_discharge_temp_api_volt_to_celsius(value);
    return DISCHARGE_TEMP_RC_OK;
}

const discharge_temp *discharge_temp_api_get_values(void) {
    return &discharge_temp_handler.temperatures;
}

// TODO: update libcan
// bms_cellboard_discharge_temperature_converted_t *discharge_temp_api_get_canlib_payload(size_t *const byte_size) {
//     if (byte_size != NULL) {
//         *byte_size = sizeof(discharge_temp_handler.can_payload);
//     }
//
//     discharge_temp_handler.can_payload.temperature_0 = discharge_temp_handler.temperatures[0U];
//     discharge_temp_handler.can_payload.temperature_1 = discharge_temp_handler.temperatures[1U];
//     discharge_temp_handler.can_payload.temperature_2 = discharge_temp_handler.temperatures[2U];
//     discharge_temp_handler.can_payload.temperature_3 = discharge_temp_handler.temperatures[3U];
//     discharge_temp_handler.can_payload.temperature_4 = discharge_temp_handler.temperatures[4U];
//     return &discharge_temp_handler.can_payload;
// }
