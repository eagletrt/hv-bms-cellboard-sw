/*!
 * \file sensing.h
 * \date 2026-12-03
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Analog sensing acquisition (multiplexer and ADC conversion handling)
 */

#ifndef SENSING_H
#define SENSING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cellboard-def.h"

/*!
 * \defgroup SENSING_TEMP_LIMIT_V Temperature voltage limits
 * \brief Minimum and maximum limit for the temperature voltages in V
 *
 * \details This limit is applied to fit into the polynomial conversion
 * to get a plausible temperature value
 *
 * \{
 */
#define SENSING_TEMP_MIN_LIMIT_V (0.0F)
#define SENSING_TEMP_MAX_LIMIT_V (3.0F)
/*! \} */

/*!
 * \defgroup SENSING_TEMP_COEFF Polynomial coefficients
 * \brief Coefficients used for the polynomial conversion of the NTC cells temperatures values
 *
 * \{
 */
#define SENSING_TEMP_COEFF_0 (148.305319086073000)
#define SENSING_TEMP_COEFF_1 (-317.553729396941300)
#define SENSING_TEMP_COEFF_2 (444.564306449468700)
#define SENSING_TEMP_COEFF_3 (-378.912004657724100)
#define SENSING_TEMP_COEFF_4 (180.457759604731300)
#define SENSING_TEMP_COEFF_5 (-44.504609710405890)
#define SENSING_TEMP_COEFF_6 (4.399756702462762)
/*! \} */

/*!
 * \brief Number of consecutive times the ADC can be found still busy before the temperatures are considered stale
 *
 * \details A conversion is requested every 10 ms, so this corresponds to 100 ms without a completed conversion
 */
#define SENSING_MAX_BUSY_COUNT (10U)

/*!
 * \brief Type definition for a function callback that sets the muliplexer address
 *
 * \param address The address to set
 */
typedef void (*sensing_set_mux_address_callback)(const uint8_t address);

/*! \brief Type definition for a function callback that starts the ADC conversion */
typedef void (*sensing_start_conversion_callback)(void);

/*!
 * \brief Return code for the sensing module functions
 */
enum SensingReturnCode {
    SENSING_RC_OK,           /*!< Function executed successfully */
    SENSING_RC_NULL_POINTER, /*!< A NULL pointer is given as parameter or used inside the function */
    SENSING_RC_BUSY,         /*!< The module is busy and cannot execute the requested function */
};

/*!
 * \brief Type definition for the sensing module handler structure
 *
 * \attention Do not use this structure outside of this module
 */
struct SensingHandler {
    sensing_set_mux_address_callback set_address;       /*!< A pointer to the function callback used to set the multiplexer address */
    sensing_start_conversion_callback start_conversion; /*!< A pointer to the function callback used to start the ADC conversion */

    bool busy;          /*!< Flag that is true if the ADC is busy making conversions */
    uint8_t busy_count; /*!< Number of consecutive times a conversion was requested while the ADC was busy */
    uint8_t address;    /*!< The current address of the multiplexer */
};

#endif // SENSING_H
