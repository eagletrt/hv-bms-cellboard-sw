/*!
 * \file discharge-temp.h
 * \date 2026-12-02
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Discharge resistors temperature measurment
 */

#ifndef DISCHARGE_TEMP_H
#define DISCHARGE_TEMP_H

#include <stddef.h>

#include "cellboard-def.h"

/*! \brief Type definition for the array of discharge resistors temperatures */
typedef celsius discharge_temp[CELLBOARD_SEGMENT_DISCHARGE_TEMP_COUNT];

/*!
 * \brief Return code for the discharge temperature module functions
 */
enum DischargeTempReturnCode {
    DISCHARGE_TEMP_RC_OK,           /*!< Function executed successfully */
    DISCHARGE_TEMP_RC_OUT_OF_BOUNDS /*!< An index (or pointer) value is greater/lower than the maximum/minimum allowed value */
};

/*!
 * \brief Type definition for the discharge temperature module handler structure
 *
 * \attention Do not use this structure outside of this module
 */
struct DischargeTempHandler {
    discharge_temp temperatures; /*!< The discharge resistors temperature values in °C */

    // TODO: update libcan
    // bms_cellboard_discharge_temperature_converted_t can_payload; /*!< The canlib payload used to send the discharge resistors temperature data via CAN */
};

#endif // DISCHARGE_TEMP_H
