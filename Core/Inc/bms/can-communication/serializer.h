/*!
 * \file serializer.h
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Data types and structures for the CAN serializer
 */

#ifndef SERIALIZER_H
#define SERIALIZER_H

#include <stdint.h>

#include "can-bms.h"
#include "cellboard-def.h"

/*! \brief Number of cell voltages carried by one group of the voltage message */
#define SERIALIZER_VOLTAGES_PER_GROUP (sizeof(struct CanBmsTsaccellboard1voltageGroupMux0) / sizeof(float))

/*! \brief Number of groups needed to send all the cell voltages */
#define SERIALIZER_VOLTAGES_GROUP_COUNT ((CELLBOARD_SEGMENT_SERIES_COUNT + SERIALIZER_VOLTAGES_PER_GROUP - 1U) / SERIALIZER_VOLTAGES_PER_GROUP)

/*! \brief Number of cell temperatures carried by one group of the temperature message */
#define SERIALIZER_TEMPERATURES_PER_GROUP (sizeof(struct CanBmsTsaccellboard1temperatureGroupMux0) / sizeof(float))

/*! \brief Number of groups needed to send all the cell temperatures */
#define SERIALIZER_TEMPERATURES_GROUP_COUNT ((CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT + SERIALIZER_TEMPERATURES_PER_GROUP - 1U) / SERIALIZER_TEMPERATURES_PER_GROUP)

/*!
 * \brief Return code for the serializer module functions
 */
enum SerializerReturnCode {
    SERIALIZER_RC_OK,               /*!< The function executed succesfully */
    SERIALIZER_RC_NULL_POINTER,     /*!< An invalid NULL pointer was given */
    SERIALIZER_RC_INVALID_CELLBOARD /*!< The identity of the current cellboard is not valid */
};

/*!
 * \brief A BMS network message ready to be serialized with libcan
 *
 * \details Pass both fields to can_bms_api_serialize_from_id to get the raw bytes
 */
struct SerializerMessage {
    enum CanBmsMessageFrameId id; /*!< The frame ID of the message */
    union CanBmsMessage payload;  /*!< The message signals */
};

/*!
 * \brief Serializer handler structure
 *
 * \details The cell voltages and temperatures do not fit in one frame, so they are
 * sent one group at a time; the handler keeps the next group to send
 */
struct SerializerHandler {
    uint8_t voltages_group;     /*!< The next voltages group to send */
    uint8_t temperatures_group; /*!< The next temperatures group to send */
};

#endif // SERIALIZER_H
