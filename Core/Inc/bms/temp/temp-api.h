/*!
 * \file temp-api.h
 * \date 2024-04-19
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Temperature measurment and control
 */

#ifndef TEMP_API_H
#define TEMP_API_H

#include "temp.h"

/*!
 * \brief Initialize the temperature module
 *
 * \retval TEMP_RC_OK
 */
enum TempReturnCode temp_api_init(void);

/*!
 * \brief Update a single temperature value
 *
 * \param index The index of the value to update
 * \param value The new value in °C
 *
 * \retval TEMP_RC_OUT_OF_BOUNDS if the index is greater than the total number of values
 * \retval TEMP_RC_OK otherwise
 */
enum TempReturnCode temp_api_update_value(size_t index, celsius value);

/*!
 * \brief Get a pointer to the array where the temperature values are stored
 *
 * \returns cells_temp* The pointer to the array
 */
const cells_temp *temp_api_get_values(void);

/*!
 * \brief Get the minimum cell temperature in the pack
 *
 * \returns celsius The minimum temperature value in °C
 */
celsius temp_api_get_min(void);

/*!
 * \brief Get the maximum cell temperature in the pack
 *
 * \returns celsius The maximum temperature value in °C
 */
celsius temp_api_get_max(void);

/*!
 * \brief Get the sum of the cells temperatures of the pack
 *
 * \returns celsius The sum of the temperatures in °C
 */
celsius temp_api_get_sum(void);

/*!
 * \brief Get the average cell temperature of the pack
 *
 * \returns celsius The average temperature in °C
 */
celsius temp_api_get_avg(void);

#endif // TEMP_API_H