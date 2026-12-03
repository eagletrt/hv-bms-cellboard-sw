/*!
 * \file volt-api.c
 * \date 2024-04-20
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Voltage measurment and control
 */

#include "volt-api.h"

#include <string.h>

#include "cellboard-def.h"
#include "identity-api.h"

#include "can-bms.h"
#include "eagletrt-api.h"
#include "volt.h"

EAGLETRT_STATIC struct VoltHandler volt_handler;

enum VoltReturnCode volt_api_init(void) {
    memset(&volt_handler, 0U, sizeof(volt_handler));
    return VOLT_RC_OK;
}

enum VoltReturnCode volt_api_update_value(const size_t index, const volt value) {
    if (index >= CELLBOARD_SEGMENT_SERIES_COUNT) {
        return VOLT_RC_OUT_OF_BOUNDS;
    }
    volt_handler.voltages[index] = value;
    return VOLT_RC_OK;
}

const cells_volt *volt_api_get_values(void) {
    return (const cells_volt *)&volt_handler.voltages;
}

volt volt_api_get_min(void) {
    volt min = volt_handler.voltages[0];
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_SERIES_COUNT; ++i) {
        min = EAGLETRT_API_MIN(min, volt_handler.voltages[i]);
    }
    return min;
}

volt volt_api_get_max(void) {
    volt max = volt_handler.voltages[0];
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_SERIES_COUNT; ++i) {
        max = EAGLETRT_API_MAX(max, volt_handler.voltages[i]);
    }
    return max;
}

volt volt_api_get_avg(void) {
    return volt_api_get_sum() / CELLBOARD_SEGMENT_SERIES_COUNT;
}

volt volt_api_get_sum(void) {
    volt sum = 0U;
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_SERIES_COUNT; ++i) {
        sum += volt_handler.voltages[i];
    }
    return sum;
}

bit_flag32 volt_api_select_values_above_target(const volt target) {
    bit_flag32 bits = 0U;

    // Iterate over cells and choose the one which voltage is greater than the target
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_SERIES_COUNT; ++i) {
        if (volt_handler.voltages[i] > target) {
            bits = EAGLETRT_API_BIT_SET(bits, i);
        }
    }
    return bits;
}