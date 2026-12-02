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

/*!
 * \defgroup DISCHARGE_TEMP_LIMIT_V Discharge resistor voltage limits
 * \brief Minimum and maximum limits for the discharge resistor voltage (V)
 *
 * \details
 * These limits ensure the voltage remains within the valid range
 * for the polynomial conversion, allowing a plausible temperature value.
 * \{
 */
#define DISCHARGE_TEMP_MIN_LIMIT_V (0.0F)
#define DISCHARGE_TEMP_MAX_LIMIT_V (5.1F)
/*! \} */

/*!
 * \defgroup DISCHARGE_TEMP_COEFF Polynomial coefficients for discharge resistors
 * \brief Coefficients used for the polynomial conversion of the NTC temperatures values of the discharge resistors
 *
 * \{
 */
#define DISCHARGE_TEMP_COEFF_0 (210.641402547789426)
#define DISCHARGE_TEMP_COEFF_1 (-229.675597262809305)
#define DISCHARGE_TEMP_COEFF_2 (183.408958289812375)
#define DISCHARGE_TEMP_COEFF_3 (-79.342085848426848)
#define DISCHARGE_TEMP_COEFF_4 (16.358984712381918)
#define DISCHARGE_TEMP_COEFF_5 (-1.279537928208531)
/*! \} */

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
