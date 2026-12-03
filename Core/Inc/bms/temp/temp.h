/*!
 * \file temp.h
 * \date 2024-04-19
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Temperature measurment and control
 */

#ifndef TEMP_H
#define TEMP_H

#include <stddef.h>

#include "cellboard-def.h"

#include "can-bms.h"

/*! \brief Type definition for the array of cells*/
typedef celsius cells_temp[CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT];

/*!
 * \brief Return code for the temperature module functions
 */
enum TempReturnCode {
    TEMP_RC_OK,           /*!< Function executed successfully */
    TEMP_RC_OUT_OF_BOUNDS /*!< An index (or pointer) value is greater/lower than the maximum/minimum allowed value */
};

/*!
 * \brief Type definition for the temperature module handler structure
 *
 * \attention Do not use this structure outside of this module
 */
struct TempHandler {
    cells_temp temperatures; /*!< The cells temperature values in °C */
};

#endif // TEMP_H
