/*!
 * \file serializer-api.c
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief CAN serializer: gets the updated values and builds the packets to send
 *
 * \details Every function fills a SerializerMessage with the frame ID and the signals of one BMS
 * network message; the caller turns it into bytes with can_bms_api_serialize_from_id.
 *
 * libcan generates a distinct struct for each cellboard (TsacCellboard1Voltage, TsacCellboard2Voltage, ...)
 * but all of them share the same layout and live at offset 0 of the same messages union, so every
 * message is written through the cellboard 1 member of the union and a table gives the frame ID of
 * the current cellboard. The static assertions below break the build if a libcan update makes the
 * layouts diverge.
 */

#include "serializer-api.h"

#include <stddef.h>
#include <string.h>

#include "bms-manager-api.h"
#include "can-bms.h"
#include "can-version.h"
#include "cellboard-conf.h"
#include "cellboard-def.h"
#include "cellboard-faults-api.h"
#include "cellboard-fsm-api.h"
#include "discharge-temp-api.h"
#include "eagletrt.h"
#include "identity-api.h"
#include "temp-api.h"
#include "volt-api.h"

/*! \brief Check that a message has the same layout for every cellboard */
#define SERIALIZER_ASSERT_SAME_LAYOUT(name)                                                                                   \
    static_assert(sizeof(struct CanBmsTsaccellboard2##name) == sizeof(struct CanBmsTsaccellboard1##name), "Layout mismatch"); \
    static_assert(sizeof(struct CanBmsTsaccellboard3##name) == sizeof(struct CanBmsTsaccellboard1##name), "Layout mismatch"); \
    static_assert(sizeof(struct CanBmsTsaccellboard4##name) == sizeof(struct CanBmsTsaccellboard1##name), "Layout mismatch"); \
    static_assert(sizeof(struct CanBmsTsaccellboard5##name) == sizeof(struct CanBmsTsaccellboard1##name), "Layout mismatch"); \
    static_assert(sizeof(struct CanBmsTsaccellboard6##name) == sizeof(struct CanBmsTsaccellboard1##name), "Layout mismatch")

/*! \brief Frame IDs of a message, one for each cellboard. The CAN numbering starts from 1, the cellboard IDs from 0 */
#define SERIALIZER_FRAME_IDS(name)                                        \
    {                                                                     \
        [CELLBOARD_ID_0] = CAN_BMS_MESSAGE_FRAME_ID_TSACCELLBOARD1##name, \
        [CELLBOARD_ID_1] = CAN_BMS_MESSAGE_FRAME_ID_TSACCELLBOARD2##name, \
        [CELLBOARD_ID_2] = CAN_BMS_MESSAGE_FRAME_ID_TSACCELLBOARD3##name, \
        [CELLBOARD_ID_3] = CAN_BMS_MESSAGE_FRAME_ID_TSACCELLBOARD4##name, \
        [CELLBOARD_ID_4] = CAN_BMS_MESSAGE_FRAME_ID_TSACCELLBOARD5##name, \
        [CELLBOARD_ID_5] = CAN_BMS_MESSAGE_FRAME_ID_TSACCELLBOARD6##name, \
    }

SERIALIZER_ASSERT_SAME_LAYOUT(fsm);
SERIALIZER_ASSERT_SAME_LAYOUT(error);
SERIALIZER_ASSERT_SAME_LAYOUT(voltage);
SERIALIZER_ASSERT_SAME_LAYOUT(voltageinfo);
SERIALIZER_ASSERT_SAME_LAYOUT(temperature);
SERIALIZER_ASSERT_SAME_LAYOUT(temperatureinfo);
SERIALIZER_ASSERT_SAME_LAYOUT(balancing);
SERIALIZER_ASSERT_SAME_LAYOUT(balancingtemperature);
SERIALIZER_ASSERT_SAME_LAYOUT(version);
SERIALIZER_ASSERT_SAME_LAYOUT(versioninfo);
SERIALIZER_ASSERT_SAME_LAYOUT(libcanversion);
SERIALIZER_ASSERT_SAME_LAYOUT(libcanversioninfo);

/*! \brief Number of bytes of the balancing flags carried by the balancing message */
#define SERIALIZER_BALANCING_FLAG_SIZE ((CELLBOARD_SEGMENT_SERIES_COUNT + 7U) / 8U)

static_assert(SERIALIZER_BALANCING_FLAG_SIZE <= sizeof(bit_flag32), "Too many cells for the balancing flags");
static_assert(sizeof(struct CanBmsTsaccellboard1balancing) == SERIALIZER_BALANCING_FLAG_SIZE, "Unexpected balancing layout");

// The discharge resistors temperatures are copied as a plain float array: the message must contain nothing but them
static_assert(sizeof(struct CanBmsTsaccellboard1balancingtemperature) == sizeof(discharge_temp), "Unexpected balancing temperature layout");

// Every group carries the same number of floats, the last one can have unused slots
static_assert(sizeof(union CanBmsTsaccellboard1voltageGroupPayload) == SERIALIZER_VOLTAGES_PER_GROUP * sizeof(float), "Unexpected voltage group layout");
static_assert(sizeof(union CanBmsTsaccellboard1temperatureGroupPayload) == SERIALIZER_TEMPERATURES_PER_GROUP * sizeof(float), "Unexpected temperature group layout");

EAGLETRT_STATIC const enum CanBmsMessageFrameId status_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(FSM);
EAGLETRT_STATIC const enum CanBmsMessageFrameId errors_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(ERROR);
EAGLETRT_STATIC const enum CanBmsMessageFrameId voltages_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(VOLTAGE);
EAGLETRT_STATIC const enum CanBmsMessageFrameId voltage_info_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(VOLTAGEINFO);
EAGLETRT_STATIC const enum CanBmsMessageFrameId temperatures_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(TEMPERATURE);
EAGLETRT_STATIC const enum CanBmsMessageFrameId temperature_info_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(TEMPERATUREINFO);
EAGLETRT_STATIC const enum CanBmsMessageFrameId balancing_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(BALANCING);
EAGLETRT_STATIC const enum CanBmsMessageFrameId balancing_temperatures_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(BALANCINGTEMPERATURE);
EAGLETRT_STATIC const enum CanBmsMessageFrameId version_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(VERSION);
EAGLETRT_STATIC const enum CanBmsMessageFrameId version_info_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(VERSIONINFO);
EAGLETRT_STATIC const enum CanBmsMessageFrameId libcan_version_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(LIBCANVERSION);
EAGLETRT_STATIC const enum CanBmsMessageFrameId libcan_version_info_frame_ids[CELLBOARD_COUNT] = SERIALIZER_FRAME_IDS(LIBCANVERSIONINFO);

#undef SERIALIZER_ASSERT_SAME_LAYOUT
#undef SERIALIZER_FRAME_IDS

/*!
 * \brief The global serializer handler
 */
EAGLETRT_STATIC struct SerializerHandler serializer_handler;

/*!
 * \brief Clear a message and set its frame ID to the one of the current cellboard
 *
 * \param[out] message The message to prepare
 * \param[in] frame_ids The frame IDs of the message, one for each cellboard
 *
 * \retval SERIALIZER_RC_NULL_POINTER if message is NULL
 * \retval SERIALIZER_RC_INVALID_CELLBOARD if the identity of the current cellboard is not valid
 * \retval SERIALIZER_RC_OK otherwise
 */
EAGLETRT_STATIC enum SerializerReturnCode prv_serializer_prepare_message(
    struct SerializerMessage *message,
    const enum CanBmsMessageFrameId frame_ids[CELLBOARD_COUNT]) {
    if (message == NULL) {
        return SERIALIZER_RC_NULL_POINTER;
    }
    const enum CellboardId cellboard = identity_api_get_cellboard_id();
    if (cellboard >= CELLBOARD_COUNT) {
        return SERIALIZER_RC_INVALID_CELLBOARD;
    }

    memset(message, 0, sizeof(*message));
    message->id = frame_ids[cellboard];
    return SERIALIZER_RC_OK;
}

/*!
 * \brief Convert the state of the main FSM to its CAN signal value
 *
 * \param[in] state The FSM state
 *
 * \return The CAN signal value, CAN_BMS_TSAC_CELLBOARD_STATUS_FATAL if the state is unknown
 */
EAGLETRT_STATIC enum CanBmsTsacCellboardStatus prv_serializer_state_to_message(const enum CellboardFsmState state) {
    switch (state) {
        case CELLBOARD_FSM_STATE_INIT:
            return CAN_BMS_TSAC_CELLBOARD_STATUS_INIT;
        case CELLBOARD_FSM_STATE_IDLE:
            return CAN_BMS_TSAC_CELLBOARD_STATUS_IDLE;
        case CELLBOARD_FSM_STATE_FLASH:
            return CAN_BMS_TSAC_CELLBOARD_STATUS_FLASH;
        case CELLBOARD_FSM_STATE_BALANCING:
            return CAN_BMS_TSAC_CELLBOARD_STATUS_DISCHARGE;
        case CELLBOARD_FSM_STATE_FATAL:
        default:
            return CAN_BMS_TSAC_CELLBOARD_STATUS_FATAL;
    }
}

void serializer_api_init(void) {
    memset(&serializer_handler, 0, sizeof(serializer_handler));
}

// STATUS

enum SerializerReturnCode serializer_api_get_status_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, status_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    message->payload.tsaccellboard1fsm.status = prv_serializer_state_to_message(cellboard_fsm_api_get_state());
    return SERIALIZER_RC_OK;
}

enum SerializerReturnCode serializer_api_get_errors_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, errors_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    // The other fields stay at 0, the limits of the cells are checked by the mainboard
    struct CanBmsTsaccellboard1error *payload = &message->payload.tsaccellboard1error;
    payload->post = cellboard_faults_api_is_set(CELLBOARD_FAULTS_POST_FAILED);
    payload->can_communication = cellboard_faults_api_is_set(CELLBOARD_FAULTS_CAN_COMMUNICATION);
    payload->bms_monitor_communication = cellboard_faults_api_is_set(CELLBOARD_FAULTS_LTC_CONFIGURATION) ||
                                         cellboard_faults_api_is_set(CELLBOARD_FAULTS_STALE_VOLTAGES) ||
                                         cellboard_faults_api_is_set(CELLBOARD_FAULTS_STALE_DISCHARGE_TEMPERATURES);
    return SERIALIZER_RC_OK;
}

// VOLTAGES

enum SerializerReturnCode serializer_api_get_voltages_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, voltages_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    const uint8_t group = serializer_handler.voltages_group;
    serializer_handler.voltages_group = (uint8_t)((group + 1U) % SERIALIZER_VOLTAGES_GROUP_COUNT);

    // The unused slots of the last group stay at 0
    float cells[SERIALIZER_VOLTAGES_PER_GROUP] = { 0 };
    const size_t first = (size_t)group * SERIALIZER_VOLTAGES_PER_GROUP;
    for (size_t i = 0U; i < SERIALIZER_VOLTAGES_PER_GROUP && first + i < CELLBOARD_SEGMENT_SERIES_COUNT; ++i) {
        cells[i] = (*volt_api_get_values())[first + i];
    }

    // The payload is packed and can be unaligned, copy it instead of writing it through a float pointer
    message->payload.tsaccellboard1voltage.group = group;
    memcpy(&message->payload.tsaccellboard1voltage.group_payload, cells, sizeof(cells));
    return SERIALIZER_RC_OK;
}

enum SerializerReturnCode serializer_api_get_voltage_info_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, voltage_info_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    struct CanBmsTsaccellboard1voltageinfo *payload = &message->payload.tsaccellboard1voltageinfo;
    payload->total = volt_api_get_sum();
    payload->average = volt_api_get_avg();
    payload->min = volt_api_get_min();
    payload->max = volt_api_get_max();
    return SERIALIZER_RC_OK;
}

// TEMPERATURES

enum SerializerReturnCode serializer_api_get_temperatures_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, temperatures_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    const uint8_t group = serializer_handler.temperatures_group;
    serializer_handler.temperatures_group = (uint8_t)((group + 1U) % SERIALIZER_TEMPERATURES_GROUP_COUNT);

    // The unused slots of the last group stay at 0
    float cells[SERIALIZER_TEMPERATURES_PER_GROUP] = { 0 };
    const size_t first = (size_t)group * SERIALIZER_TEMPERATURES_PER_GROUP;
    for (size_t i = 0U; i < SERIALIZER_TEMPERATURES_PER_GROUP && first + i < CELLBOARD_SEGMENT_TEMP_SENSOR_COUNT; ++i) {
        cells[i] = (*temp_api_get_values())[first + i];
    }

    // The payload is packed and can be unaligned, copy it instead of writing it through a float pointer
    message->payload.tsaccellboard1temperature.group = group;
    memcpy(&message->payload.tsaccellboard1temperature.group_payload, cells, sizeof(cells));
    return SERIALIZER_RC_OK;
}

enum SerializerReturnCode serializer_api_get_temperature_info_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, temperature_info_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    struct CanBmsTsaccellboard1temperatureinfo *payload = &message->payload.tsaccellboard1temperatureinfo;
    payload->min = temp_api_get_min();
    payload->max = temp_api_get_max();
    payload->average = temp_api_get_avg();
    return SERIALIZER_RC_OK;
}

// BALANCING

enum SerializerReturnCode serializer_api_get_balancing_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, balancing_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    // The cell flags are packed 1-bit bitfields; on GCC little-endian targets cell1 is bit 0
    // of the first byte, which is already the layout of the discharge cells flags
    const bit_flag32 cells = bms_manager_api_get_discharge_cells();
    memcpy(&message->payload.tsaccellboard1balancing, &cells, SERIALIZER_BALANCING_FLAG_SIZE);
    return SERIALIZER_RC_OK;
}

enum SerializerReturnCode serializer_api_get_balancing_temperatures_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, balancing_temperatures_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    memcpy(&message->payload.tsaccellboard1balancingtemperature, discharge_temp_api_get_values(), sizeof(discharge_temp));
    return SERIALIZER_RC_OK;
}

// VERSION

enum SerializerReturnCode serializer_api_get_version_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, version_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    struct CanBmsTsaccellboard1version *payload = &message->payload.tsaccellboard1version;
    payload->major = CELLBOARD_VERSION_MAJOR;
    payload->minor = CELLBOARD_VERSION_MINOR;
    payload->patch = CELLBOARD_VERSION_PATCH;
    return SERIALIZER_RC_OK;
}

enum SerializerReturnCode serializer_api_get_version_info_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, version_info_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    struct CanBmsTsaccellboard1versioninfo *payload = &message->payload.tsaccellboard1versioninfo;
    payload->build_time = identity_api_get_build_time();
    payload->commit_hash = GIT_COMMIT;
    payload->dirty = GIT_DIRTY;
    return SERIALIZER_RC_OK;
}

enum SerializerReturnCode serializer_api_get_libcan_version_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, libcan_version_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    struct CanBmsTsaccellboard1libcanversion *payload = &message->payload.tsaccellboard1libcanversion;
    payload->major = (uint16_t)can_version_major;
    payload->minor = (uint16_t)can_version_minor;
    payload->patch = (uint16_t)can_version_patch;
    return SERIALIZER_RC_OK;
}

enum SerializerReturnCode serializer_api_get_libcan_version_info_message(struct SerializerMessage *message) {
    const enum SerializerReturnCode code = prv_serializer_prepare_message(message, libcan_version_info_frame_ids);
    if (code != SERIALIZER_RC_OK) {
        return code;
    }

    struct CanBmsTsaccellboard1libcanversioninfo *payload = &message->payload.tsaccellboard1libcanversioninfo;
    payload->generation_time = (uint32_t)can_generation_time;
    // TODO: send the libcan commit hash and dirty flag once can-version.h provides them
    return SERIALIZER_RC_OK;
}
