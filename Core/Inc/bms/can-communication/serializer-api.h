/*!
 * \file serializer-api.h
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief CAN serializer: gets the updated values and builds the packets to send
 */

#ifndef SERIALIZER_API_H
#define SERIALIZER_API_H

#include "serializer.h"

/*!
 * \brief Initialize the serializer
 *
 * \details The cell voltages and temperatures restart from their first group
 */
void serializer_api_init(void);

/*!
 * \brief Build the status message (TsacCellboardNFsm)
 *
 * \details Carries the state of the main FSM
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_status_message(struct SerializerMessage *message);

/*!
 * \brief Build the errors message (TsacCellboardNError)
 *
 * \details Carries the expired errors and the open wires given by the error module
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message or the errors payload is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_errors_message(struct SerializerMessage *message);

/*!
 * \brief Build the cell voltages message (TsacCellboardNVoltage)
 *
 * \details Carries one group of cells, each call moves to the next group
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_voltages_message(struct SerializerMessage *message);

/*!
 * \brief Build the cell voltages info message (TsacCellboardNVoltageInfo)
 *
 * \details Carries the total, average, minimum and maximum voltage in V
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_voltage_info_message(struct SerializerMessage *message);

/*!
 * \brief Build the cell temperatures message (TsacCellboardNTemperature)
 *
 * \details Carries one group of cells, each call moves to the next group
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_temperatures_message(struct SerializerMessage *message);

/*!
 * \brief Build the cell temperatures info message (TsacCellboardNTemperatureInfo)
 *
 * \details Carries the minimum, maximum and average temperature in °C
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_temperature_info_message(struct SerializerMessage *message);

/*!
 * \brief Build the balancing status message (TsacCellboardNBalancing)
 *
 * \details Carries the cells that are being discharged
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_balancing_message(struct SerializerMessage *message);

/*!
 * \brief Build the discharge resistors temperatures message (TsacCellboardNBalancingTemperature)
 *
 * \details Carries the temperatures in °C
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_balancing_temperatures_message(struct SerializerMessage *message);

/*!
 * \brief Build the firmware version message (TsacCellboardNVersion)
 *
 * \details Carries the major, minor and patch numbers
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_version_message(struct SerializerMessage *message);

/*!
 * \brief Build the firmware version info message (TsacCellboardNVersionInfo)
 *
 * \details Carries the build time, the commit hash and if there were uncommitted changes
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_version_info_message(struct SerializerMessage *message);

/*!
 * \brief Build the libcan version message (TsacCellboardNLibcanVersion)
 *
 * \details Carries the major, minor and patch numbers
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_libcan_version_message(struct SerializerMessage *message);

/*!
 * \brief Build the libcan version info message (TsacCellboardNLibcanVersionInfo)
 *
 * \details Carries the generation time, the commit hash and the dirty flag are not provided by libcan
 *
 * \param[out] message The message to fill
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
enum SerializerReturnCode serializer_api_get_libcan_version_info_message(struct SerializerMessage *message);

#endif // SERIALIZER_API_H
