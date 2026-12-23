/*!
 * \file sensing-api.c
 * \date 2026-12-03
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Analog sensing acquisition (multiplexer and ADC conversion handling)
 */

#include "sensing-api.h"

#include <string.h>

#include "cellboard-def.h"
#include "cellboard-faults-api.h"
#include "temp-api.h"
#include "eagletrt-api.h"

EAGLETRT_STATIC struct SensingHandler sensing_handler;

/*!
 * \brief Convert a NTC voltage to a temperature using a polynomial approximation
 *
 * \param value The voltage in V
 *
 * \returns celsius The temperature in °C
 */
celsius prv_sensing_api_volt_to_celsius(volt value) {
    constexpr volt temp_min_limit = SENSING_TEMP_MIN_LIMIT_V;
    constexpr volt temp_max_limit = SENSING_TEMP_MAX_LIMIT_V;

    // Value is limited to fit the polynomial range
    value = EAGLETRT_API_CLAMP(value, temp_min_limit, temp_max_limit);
    const double val = value;
    const double val2 = val * val;
    const double val3 = val2 * val;
    const double val4 = val2 * val2;
    const double val5 = val4 * val;
    const double val6 = val3 * val3;
    return SENSING_TEMP_COEFF_0 +
           (SENSING_TEMP_COEFF_1 * val) +
           (SENSING_TEMP_COEFF_2 * val2) +
           (SENSING_TEMP_COEFF_3 * val3) +
           (SENSING_TEMP_COEFF_4 * val4) +
           (SENSING_TEMP_COEFF_5 * val5) +
           (SENSING_TEMP_COEFF_6 * val6);
}

enum SensingReturnCode sensing_api_init(const sensing_set_mux_address_callback set_address, const sensing_start_conversion_callback start_conversion) {
    if (set_address == NULL || start_conversion == NULL) {
        return SENSING_RC_NULL_POINTER;
    }
    memset(&sensing_handler, 0U, sizeof(sensing_handler));

    // Copy callback pointers
    sensing_handler.set_address = set_address;
    sensing_handler.start_conversion = start_conversion;
    return SENSING_RC_OK;
}

enum SensingReturnCode sensing_api_start_conversion(void) {
    // TODO: Use a watchdog of the shared pool, the fault is not set if this function is no longer called
    if (sensing_handler.busy) {
        if (sensing_handler.busy_count < SENSING_MAX_BUSY_COUNT) {
            ++sensing_handler.busy_count;
        }
        if (sensing_handler.busy_count >= SENSING_MAX_BUSY_COUNT) {
            EAGLETRT_API_UNUSED(cellboard_faults_api_set(CELLBOARD_FAULTS_STALE_CELL_TEMPERATURES));
        }
        return SENSING_RC_BUSY;
    }
    sensing_handler.busy_count = 0U;
    EAGLETRT_API_UNUSED(cellboard_faults_api_reset(CELLBOARD_FAULTS_STALE_CELL_TEMPERATURES));

    // Set busy flag
    sensing_handler.busy = true;

    // Set mux address and start conversion
    if (++sensing_handler.address >= CELLBOARD_SEGMENT_TEMP_SENSOR_PER_CHANNEL_COUNT) {
        sensing_handler.address = 0U;
    }
    sensing_handler.set_address(sensing_handler.address);
    sensing_handler.start_conversion();
    return SENSING_RC_OK;
}

enum SensingReturnCode sensing_api_notify_conversion_complete(const volt *const values, size_t size) {
    const size_t index = sensing_handler.address * CELLBOARD_SEGMENT_TEMP_CHANNEL_COUNT;
    // Convert the raw value to celsius
    for (size_t i = 0U; i < size; ++i) {
        const celsius temp = prv_sensing_api_volt_to_celsius(values[i]);
        (void)temp_api_update_value(index + i, temp);
    }
    sensing_handler.busy = false;
    return SENSING_RC_OK;
}
