/*!
 * \file sensing-api.h
 * \date 2026-12-03
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Analog sensing acquisition (multiplexer and ADC conversion handling)
 */

#ifndef SENSING_API_H
#define SENSING_API_H

#include "sensing.h"

/*!
 * \brief Initialize the sensing module
 *
 * \param set_address A pointer to the function callback used to set the multiplexer address
 * \param start_conversion A pointer to the function callback used to start the ADC conversion
 *
 * \retval SENSING_RC_OK if the module is initialized successfully
 * \retval SENSING_RC_NULL_POINTER if a NULL pointer is given as parameter
 */
enum SensingReturnCode sensing_api_init(sensing_set_mux_address_callback set_address, sensing_start_conversion_callback start_conversion);

/*!
 * \brief Select the next multiplexer address and start the ADC conversion
 *
 * \details Sets the stale cell temperatures fault if the ADC is still busy for SENSING_MAX_BUSY_COUNT
 * consecutive calls, and resets it once the conversion is completed
 *
 * \retval SENSING_RC_OK if the conversion is started successfully
 * \retval SENSING_RC_BUSY if the module is already busy making a conversion
 */
enum SensingReturnCode sensing_api_start_conversion(void);

/*!
 * \brief Notify the sensing module that the conversion is completed
 *
 * \details The voltages are converted to °C and forwarded to the temperature module
 *
 * \param values A pointer to the array of converted voltages in V
 * \param size The number of elements of the array
 *
 * \retval SENSING_RC_OK
 */
enum SensingReturnCode sensing_api_notify_conversion_complete(const volt *values, size_t size);

#endif // SENSING_API_H
