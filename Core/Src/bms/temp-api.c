/*!
 * \file temp-api.c
 * \date 2026-11-02
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 *
 * \brief Temperature measurment and control
 */

#include "temp-api.h"

#include <string.h>

#include "cellboard-def.h"
#include "identity-api.h"
#include "eagletrt-api.h"

EAGLETRT_STATIC struct TempHandler temp_handler;

enum TempReturnCode temp_api_init(void) {
    memset(&temp_handler, 0U, sizeof(temp_handler));
    return TEMP_RC_OK;
}

enum TempReturnCode temp_api_update_value(const size_t index, const celsius value) {
    if (index >= CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT) {
        return TEMP_RC_OUT_OF_BOUNDS;
    }
    temp_handler.temperatures[index] = value;
    return TEMP_RC_OK;
}

const cells_temp *temp_api_get_values(void) {
    return &temp_handler.temperatures;
}

celsius temp_api_get_min(void) {
    celsius min = temp_handler.temperatures[0U];
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT; ++i) {
        min = EAGLETRT_API_MIN(min, temp_handler.temperatures[i]);
    }
    return min;
}

celsius temp_api_get_max(void) {
    celsius max = temp_handler.temperatures[0U];
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT; ++i) {
        max = EAGLETRT_API_MAX(max, temp_handler.temperatures[i]);
    }
    return max;
}

celsius temp_api_get_avg(void) {
    return temp_api_get_sum() / CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT;
}

celsius temp_api_get_sum(void) {
    celsius sum = 0U;
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT; ++i) {
        sum += temp_handler.temperatures[i];
    }
    return sum;
}