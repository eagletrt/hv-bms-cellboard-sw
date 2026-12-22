/*!
 * \file discharge-temp-api.h
 * \date 2026-12-02
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Discharge resistors temperature measurment
 */

#ifndef DISCHARGE_TEMP_API_H
#define DISCHARGE_TEMP_API_H

#include <stddef.h>

#include "cellboard-def.h"

#include "discharge-temp.h"

/*!
 * \brief Initialize the discharge temperature module
 *
 * \retval DISCHARGE_TEMP_RC_OK
 */
enum DischargeTempReturnCode discharge_temp_api_init(void);

/*!
 * \brief Update a single temperature value of the discharge resistors
 *
 * \param index The index of the value to update
 * \param value The value read from the ADC in V
 *
 * \retval DISCHARGE_TEMP_RC_OUT_OF_BOUNDS if the index is greater than the total number of values
 * \retval DISCHARGE_TEMP_RC_OK otherwise
 */
enum DischargeTempReturnCode discharge_temp_api_update_value(size_t index, volt value);

/*!
 * \brief Get a pointer to the array where the discharge temperature values are stored
 *
 * \returns discharge_temp* The pointer to the array
 */
const discharge_temp *discharge_temp_api_get_values(void);

#endif // DISCHARGE_TEMP_API_H
