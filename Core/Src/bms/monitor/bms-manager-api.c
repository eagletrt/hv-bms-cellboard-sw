/*!
 * \file bms-manager-api.c
 * \date 2024-05-07
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Manager for the BMS monitor operations
 */

#include "bms-manager-api.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "cellboard-def.h"
#include "eagletrt-api.h"
#include "eagletrt.h"
#include "ltc6811-1-api.h"
#include "bms-monitor-fsm.h"
#include "volt-api.h"
#include "discharge-temp-api.h"

EAGLETRT_STATIC struct BmsManagerHandler bms_handler;

/*!
 * \brief Function used to send data via SPI if not provided by the user in the init function
 *
 * \param data A pointer to the data to send
 * \param size The number of bytes to send
 *
 * \retval BMS_MANAGER_RC_COMMUNICATION_ERROR if there is an error during the transmission of the data
 * \retval BMS_MANAGER_RC_BUSY if the peripherial is busy
 * \retval BMS_MANAGER_RC_ERROR if an unkown error happens
 * \retval BMS_MANAGER_RC_OK otherwise
 */
enum BmsManagerReturnCode prv_bms_manager_api_send(uint8_t *const data, const size_t size) {
    EAGLETRT_STATIC uint8_t aux;
    return bms_handler.send_receive(data, &aux, size, 0U);
}

/*!
 * \brief Convert the voltage of a discharge resistor NTC to a temperature using a polynomial approximation
 *
 * \param value The voltage in V
 *
 * \returns celsius The temperature in °C
 */
celsius prv_bms_manager_api_discharge_volt_to_celsius(volt value) {
    constexpr volt min_limit = BMS_MANAGER_DISCHARGE_TEMP_MIN_LIMIT_V;
    constexpr volt max_limit = BMS_MANAGER_DISCHARGE_TEMP_MAX_LIMIT_V;

    // Value is limited to fit the polynomial range
    value = EAGLETRT_API_CLAMP(value, min_limit, max_limit);
    const double val = value;
    const double val2 = val * val;
    const double val3 = val2 * val;
    const double val4 = val2 * val2;
    const double val5 = val4 * val;
    return BMS_MANAGER_DISCHARGE_TEMP_COEFF_0 +
           (BMS_MANAGER_DISCHARGE_TEMP_COEFF_1 * val) +
           (BMS_MANAGER_DISCHARGE_TEMP_COEFF_2 * val2) +
           (BMS_MANAGER_DISCHARGE_TEMP_COEFF_3 * val3) +
           (BMS_MANAGER_DISCHARGE_TEMP_COEFF_4 * val4) +
           (BMS_MANAGER_DISCHARGE_TEMP_COEFF_5 * val5);
}

/*!
 * \brief Clear the cells voltages registers of the LTCs
 *
 * \retval BMS_MANAGER_RC_ENCODE_ERROR if there was an error while encoding the command
 * \retval BMS_MANAGER_RC_COMMUNICATION_ERROR if there is an error during the transmission of the data
 * \retval BMS_MANAGER_RC_BUSY if the peripherial is busy
 * \retval BMS_MANAGER_RC_ERROR if an unkown error happens
 * \retval BMS_MANAGER_RC_OK otherwise
 */
enum BmsManagerReturnCode prv_bms_manager_api_clear_voltages(void) {
    uint8_t cmd[LTC6811_1_POLL_BUFFER_SIZE];
    const size_t byte_size = ltc6811_1_api_clrcell_encode_broadcast(&bms_handler.ltc_handler, cmd);
    if (byte_size != LTC6811_1_POLL_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }
    return bms_handler.send(cmd, byte_size);
}

/*!
 * \brief Clear the GPIOs voltages registers of the LTCs
 *
 * \retval BMS_MANAGER_RC_ENCODE_ERROR if there was an error while encoding the command
 * \retval BMS_MANAGER_RC_COMMUNICATION_ERROR if there is an error during the transmission of the data
 * \retval BMS_MANAGER_RC_BUSY if the peripherial is busy
 * \retval BMS_MANAGER_RC_ERROR if an unkown error happens
 * \retval BMS_MANAGER_RC_OK otherwise
 */
enum BmsManagerReturnCode prv_bms_manager_api_clear_temperatures(void) {
    uint8_t cmd[LTC6811_1_POLL_BUFFER_SIZE];
    const size_t byte_size = ltc6811_1_api_clraux_encode_broadcast(&bms_handler.ltc_handler, cmd);
    if (byte_size != LTC6811_1_POLL_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }
    return bms_handler.send(cmd, byte_size);
}

/*!
 * \brief Check if all the values read from the LTCs are the result of a conversion
 *
 * \param values The raw values read from the LTCs
 * \param size The number of values
 *
 * \retval true if all the values were converted
 * \retval false if at least one register was cleared and never updated
 */
bool prv_bms_manager_api_is_converted(const uint16_t *const values, const size_t size) {
    for (size_t i = 0U; i < size; ++i) {
        if (values[i] == BMS_MANAGER_RAW_CLEARED_VALUE) {
            return false;
        }
    }
    return true;
}

enum BmsManagerReturnCode bms_manager_api_init(const bms_manager_send_callback_t send, const bms_manager_send_receive_callback_t send_receive) {

    const uint8_t gpio_default = 0b11111;
    const uint8_t refon_default = 1U;

    if (send_receive == NULL) {
        return BMS_MANAGER_RC_NULL_POINTER;
    }
    memset(&bms_handler, 0U, sizeof(bms_handler));

    // Set callbacks
    bms_handler.send = (send == NULL) ? prv_bms_manager_api_send : send;
    bms_handler.send_receive = send_receive;

    // Initialize the LTCs
    ltc6811_1_api_init(&bms_handler.ltc_handler, CELLBOARD_SEGMENT_LTC_COUNT);

    // Initialize the LTCs configurations
    for (size_t i = 0U; i < CELLBOARD_SEGMENT_LTC_COUNT; ++i) {
        bms_handler.requested_config[i].GPIO = gpio_default;
        bms_handler.requested_config[i].REFON = refon_default;
    }

    // Initialize the FSM that runs the BMS monitor operations
    if (bms_monitor_fsm_init() != FSM_RC_OK) {
        return BMS_MANAGER_RC_ERROR;
    }
    return BMS_MANAGER_RC_OK;
}

enum BmsManagerReturnCode bms_manager_api_routine(void) {
    EAGLETRT_API_UNUSED(bms_monitor_fsm_routine());
    return BMS_MANAGER_RC_OK;
}

enum BmsManagerReturnCode bms_manager_api_write_configuration(void) {
    // Encode the command
    uint8_t cmd[LTC6811_1_WRITE_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)];
    const size_t byte_size = ltc6811_1_api_wrcfg_encode_broadcast(
        &bms_handler.ltc_handler,
        bms_handler.requested_config,
        cmd);
    if (byte_size != LTC6811_1_WRITE_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    // Send command bytes
    const enum BmsManagerReturnCode code = bms_handler.send(cmd, byte_size);
    if (code == BMS_MANAGER_RC_OK) {
        memcpy(bms_handler.sent_config, bms_handler.requested_config, sizeof(bms_handler.sent_config));
    }
    return code;
}

enum BmsManagerReturnCode bms_manager_api_read_configuration(void) {
    // Encode the command
    uint8_t cmd[LTC6811_1_READ_BUFFER_SIZE];
    size_t byte_size = ltc6811_1_api_rdcfg_encode_broadcast(&bms_handler.ltc_handler, cmd);
    if (byte_size != LTC6811_1_READ_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    uint8_t data[LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)] = { 0 };

    // Send command bytes
    const enum BmsManagerReturnCode code = bms_handler.send_receive(cmd, data, byte_size, LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT));
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }

    byte_size = ltc6811_1_api_rdcfg_decode_broadcast(&bms_handler.ltc_handler, data, bms_handler.actual_config);
    if (byte_size != LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)) {
        return BMS_MANAGER_RC_DECODE_ERROR;
    }

    /*
     * Check that the LTCs are using the last configuration sent
     *
     * The GPIO, DTEN and DCTO fields can not be compared because they contain the
     * state of the pins and the remaining discharge time instead of the written values
     */
    for (size_t ltc = 0U; ltc < CELLBOARD_SEGMENT_LTC_COUNT; ++ltc) {
        if (bms_handler.actual_config[ltc].DCC != bms_handler.sent_config[ltc].DCC ||
            bms_handler.actual_config[ltc].REFON != bms_handler.sent_config[ltc].REFON) {
            return BMS_MANAGER_RC_CONFIGURATION_ERROR;
        }
    }
    return BMS_MANAGER_RC_OK;
}

enum BmsManagerReturnCode bms_manager_api_start_volt_conversion(void) {
    // Encode the command
    uint8_t cmd[LTC6811_1_POLL_BUFFER_SIZE];
    const size_t byte_size = ltc6811_1_api_adcv_encode_broadcast(
        &bms_handler.ltc_handler,
        LTC6811_1_MD_27KHZ,
        LTC6811_1_DCP_DISABLED,
        LTC6811_1_CH_ALL,
        cmd);
    if (byte_size != LTC6811_1_POLL_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    // Clear the previous values to detect if the conversion does not start
    const enum BmsManagerReturnCode code = prv_bms_manager_api_clear_voltages();
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }

    // Send command bytes
    return bms_handler.send(cmd, byte_size);
}

enum BmsManagerReturnCode bms_manager_api_start_temp_conversion(void) {
    // Encode the command
    uint8_t cmd[LTC6811_1_POLL_BUFFER_SIZE];
    const size_t byte_size = ltc6811_1_api_adax_encode_broadcast(
        &bms_handler.ltc_handler,
        LTC6811_1_MD_27KHZ,
        LTC6811_1_CHG_GPIO_ALL,
        cmd);
    if (byte_size != LTC6811_1_POLL_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    // Clear the previous values to detect if the conversion does not start
    const enum BmsManagerReturnCode code = prv_bms_manager_api_clear_temperatures();
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }

    // Send command bytes
    return bms_handler.send(cmd, byte_size);
}

enum BmsManagerReturnCode bms_manager_api_start_open_wire_conversion(const enum BmsManagerOpenWireOperation pull_up) {
    // Encode the command

    if (pull_up >= BMS_MANAGER_OPEN_WIRE_OPERATION_COUNT) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    uint8_t cmd[LTC6811_1_POLL_BUFFER_SIZE];
    size_t byte_size = ltc6811_1_api_adow_encode_broadcast(
        &bms_handler.ltc_handler,
        LTC6811_1_MD_27KHZ,
        (enum Ltc68111Pup)pull_up,
        LTC6811_1_DCP_DISABLED,
        LTC6811_1_CH_ALL,
        cmd);
    if (byte_size != LTC6811_1_POLL_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    // Clear the previous values to detect if the conversion does not start
    const enum BmsManagerReturnCode code = prv_bms_manager_api_clear_voltages();
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }

    // Send command bytes
    return bms_handler.send(cmd, byte_size);
}

enum BmsManagerReturnCode bms_manager_api_poll_conversion_status(void) {
    // Encode command
    uint8_t cmd[LTC6811_1_POLL_BUFFER_SIZE];
    const size_t byte_size = ltc6811_1_api_pladc_encode_broadcast(&bms_handler.ltc_handler, cmd);
    if (byte_size != LTC6811_1_POLL_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    // Send command bytes
    uint8_t poll_status = 0;
    const enum BmsManagerReturnCode code = bms_handler.send_receive(cmd, &poll_status, byte_size, LTC6811_1_POLL_BYTE_COUNT);
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }
    return ltc6811_1_api_pladc_is_completed(poll_status) ? BMS_MANAGER_RC_OK : BMS_MANAGER_RC_BUSY;
}

enum BmsManagerReturnCode bms_manager_api_read_voltages(const enum BmsManagerVoltageRegister reg) {
    // Encode the command

    if (reg >= BMS_MANAGER_VOLTAGE_REGISTER_COUNT) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    uint8_t cmd[LTC6811_1_READ_BUFFER_SIZE];
    size_t byte_size = ltc6811_1_api_rdcv_encode_broadcast(
        &bms_handler.ltc_handler,
        (enum Ltc68111Cvxr)reg,
        cmd);
    if (byte_size != LTC6811_1_READ_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    uint8_t data[LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)];
    raw_volt volts[LTC6811_1_REG_CELL_COUNT * CELLBOARD_SEGMENT_LTC_COUNT];

    // Send command bytes
    const enum BmsManagerReturnCode code = bms_handler.send_receive(cmd, data, byte_size, LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT));
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }

    byte_size = ltc6811_1_api_rdcv_decode_broadcast(&bms_handler.ltc_handler, data, volts);
    if (byte_size != LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)) {
        return BMS_MANAGER_RC_DECODE_ERROR;
    }

    if (!prv_bms_manager_api_is_converted(volts, LTC6811_1_REG_CELL_COUNT * CELLBOARD_SEGMENT_LTC_COUNT)) {
        return BMS_MANAGER_RC_CONVERSION_ERROR;
    }

    // Save voltages
    for (size_t ltc = 0U; ltc < CELLBOARD_SEGMENT_LTC_COUNT; ++ltc) {
        /*
         * Each register contains 3 voltages up to 12, the first LTC is connected
         * to the first 12 cells and the second to the last 12 but the single register
         * is read from all the LTCs in the chain so the object has to be calculated
         * accordingly to the register and LTC from which the voltage is read
         *
         * The FIRST cell is connected to the FIRST pin of the LAST LTC, so the order
         * of the cells has to be swapped (cells 0 to 11 goes to 12 and cells 12 to 23 goes to 0)
         */
        const size_t index = (reg * LTC6811_1_REG_CELL_COUNT) + (ltc * LTC6811_1_CELL_COUNT);
        const size_t off = (CELLBOARD_SEGMENT_LTC_COUNT - ltc - 1U) * LTC6811_1_REG_CELL_COUNT;
        for (size_t i = 0U; i < LTC6811_1_REG_CELL_COUNT; ++i) {
            const volt value = BMS_MANAGER_RAW_VOLTAGE_TO_VOLT(volts[off + i]);

            volt_api_update_value(index + i, value);
        }
    }
    return BMS_MANAGER_RC_OK;
}

enum BmsManagerReturnCode bms_manager_api_read_temperatures(const enum BmsManagerTemperatureRegister reg) {
    // Encode the command
    uint8_t cmd[LTC6811_1_READ_BUFFER_SIZE];
    size_t byte_size = ltc6811_1_api_rdaux_encode_broadcast(
        &bms_handler.ltc_handler,
        (enum Ltc68111Avxr)reg,
        cmd);
    if (byte_size != LTC6811_1_READ_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    uint8_t data[LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)];
    raw_temp_t temp[LTC6811_1_REG_AUX_COUNT * CELLBOARD_SEGMENT_LTC_COUNT];

    // Send command bytes
    const enum BmsManagerReturnCode code = bms_handler.send_receive(cmd, data, byte_size, LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT));
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }

    byte_size = ltc6811_1_api_rdaux_decode_broadcast(&bms_handler.ltc_handler, data, temp);
    if (byte_size != LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)) {
        return BMS_MANAGER_RC_DECODE_ERROR;
    }

    // Save temperatures
    // Only the last LTC has the temperature sensors attached
    const size_t ltc = 1U;
    /*
     * Each register contains 3 temperatures up to 10 (the last value of the last
     * register is not counted) the first LTC is connected to the first 5 temperature
     * sensors and the second to the last 5 but the single register
     * is read from all the LTCs in the chain so the object has to be calculated
     * accordingly to the register and LTC from which the temperature is read
     *
     * The FIRST sensor is connected to the LAST LTC, so the order of the temperatures
     * has to be swapped (temperature 0 to 4 goes to 5 and temperature 5 to 9 goes to 0)
     */
    const size_t temp_size = reg >= BMS_MANAGER_TEMPERATURE_REGISTER_B ? LTC6811_1_REG_AUX_COUNT - 1U : LTC6811_1_REG_AUX_COUNT;
    const size_t index = reg * LTC6811_1_REG_AUX_COUNT;
    const size_t off = ltc * LTC6811_1_REG_AUX_COUNT;
    if (!prv_bms_manager_api_is_converted(&temp[off], temp_size)) {
        return BMS_MANAGER_RC_CONVERSION_ERROR;
    }
    for (size_t i = 0U; i < temp_size; ++i) {
        const volt value = BMS_MANAGER_RAW_GPIO_VALUE_TO_VOLT(temp[off + i]);
        discharge_temp_api_update_value(index + i, prv_bms_manager_api_discharge_volt_to_celsius(value));
    }
    return BMS_MANAGER_RC_OK;
}

enum BmsManagerReturnCode bms_manager_api_read_open_wire_voltages(const enum BmsManagerVoltageRegister reg, const enum BmsManagerOpenWireOperation pull_up_operation) {

    if (reg >= BMS_MANAGER_VOLTAGE_REGISTER_COUNT || pull_up_operation >= BMS_MANAGER_OPEN_WIRE_OPERATION_COUNT) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    // Encode the command
    uint8_t cmd[LTC6811_1_READ_BUFFER_SIZE];
    size_t byte_size = ltc6811_1_api_rdcv_encode_broadcast(
        &bms_handler.ltc_handler,
        (enum Ltc68111Cvxr)reg,
        cmd);
    if (byte_size != LTC6811_1_READ_BUFFER_SIZE) {
        return BMS_MANAGER_RC_ENCODE_ERROR;
    }

    uint8_t data[LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)];
    raw_volt volts[LTC6811_1_REG_CELL_COUNT * CELLBOARD_SEGMENT_LTC_COUNT];

    // Send command bytes
    const enum BmsManagerReturnCode code = bms_handler.send_receive(cmd, data, byte_size, LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT));
    if (code != BMS_MANAGER_RC_OK) {
        return code;
    }

    byte_size = ltc6811_1_api_rdcv_decode_broadcast(&bms_handler.ltc_handler, data, volts);
    if (byte_size != LTC6811_1_DATA_BUFFER_SIZE(CELLBOARD_SEGMENT_LTC_COUNT)) {
        return BMS_MANAGER_RC_DECODE_ERROR;
    }

    if (!prv_bms_manager_api_is_converted(volts, LTC6811_1_REG_CELL_COUNT * CELLBOARD_SEGMENT_LTC_COUNT)) {
        return BMS_MANAGER_RC_CONVERSION_ERROR;
    }

    // Save voltages
    for (size_t ltc = 0U; ltc < CELLBOARD_SEGMENT_LTC_COUNT; ++ltc) {
        /*
         * Each register contains 3 voltages up to 12, the first LTC is connected
         * to the first 12 cells and the second to the last 12 but the single register
         * is read from all the LTCs in the chain so the object has to be calculated
         * accordingly to the register and LTC from which the voltage is read
         *
         * The FIRST cell is connected to the FIRST pin of the LAST LTC, so the order
         * of the cells has to be swapped (cells 0 to 11 goes to 12 and cells 12 to 23 goes to 0)
         */
        const size_t index = (reg * LTC6811_1_REG_CELL_COUNT) + (ltc * LTC6811_1_CELL_COUNT);
        const size_t off = (CELLBOARD_SEGMENT_LTC_COUNT - ltc - 1U) * LTC6811_1_REG_CELL_COUNT;
        for (size_t i = 0U; i < LTC6811_1_REG_CELL_COUNT; ++i) {
            const volt value = BMS_MANAGER_RAW_VOLTAGE_TO_VOLT(volts[off + i]);
            bms_handler.pup[pull_up_operation][index + i] = value;
        }
    }
    return BMS_MANAGER_RC_OK;
}

bit_flag32 bms_manager_api_check_open_wire(void) {
    bit_flag32 open_wire_cells = 0U;

    size_t offset = 0;
    for (size_t ltc = 0U; ltc < CELLBOARD_SEGMENT_LTC_COUNT; ltc++) {

        offset = ltc * CELLBOARD_SEGMENT_SERIES_PER_LTC_COUNT;

        // BUG: Not reliable
        // Check first and last voltages

        // if (fabs(bms_handler.pup[LTC6811_1_PUP_ACTIVE][0U + offset]) <= BMS_MANAGER_OPEN_WIRE_ZERO_V) {
        //     open_wire_cells = EAGLETRT_API_BIT_SET(open_wire_cells, 0U + offset);
        // }
        // if (fabs(bms_handler.pup[LTC6811_1_PUP_INACTIVE][CELLBOARD_SEGMENT_SERIES_PER_LTC_COUNT - 1U + offset]) <= BMS_MANAGER_OPEN_WIRE_ZERO_V) {
        //     open_wire_cells = EAGLETRT_API_BIT_SET(open_wire_cells, CELLBOARD_SEGMENT_SERIES_PER_LTC_COUNT - 1U + offset);
        // }

        // Check other voltages
        for (size_t i = 1U; i < CELLBOARD_SEGMENT_SERIES_PER_LTC_COUNT; ++i) {
            // BUG: Not reliable
            if (i == 0 || i == 13) {
                const volt delta_v = bms_handler.pup[LTC6811_1_PUP_ACTIVE][i + offset] - bms_handler.pup[LTC6811_1_PUP_INACTIVE][i + offset];
                if (delta_v < LTC6811_1_OPEN_WIRE_THRESHOLD_V) {
                    // Check for dip switches
                    open_wire_cells = EAGLETRT_API_BIT_SET(open_wire_cells, i + offset);
                }
            }
        }
    }
    return open_wire_cells;
}

enum BmsManagerReturnCode bms_manager_api_set_discharge_cells(bit_flag32 cells) {
    for (size_t ltc = 0U; ltc < CELLBOARD_SEGMENT_LTC_COUNT; ++ltc) {
        // The first 12 cells are connected to the last LTC
        const size_t ltc_index = CELLBOARD_SEGMENT_LTC_COUNT - ltc - 1U;

        // Select the correct cells for each LTC
        const bit_flag16_t dcc = (bit_flag16_t)((cells >> (ltc_index * CELLBOARD_SEGMENT_SERIES_PER_LTC_COUNT)) &
                                                ((1U << CELLBOARD_SEGMENT_SERIES_PER_LTC_COUNT) - 1U));

        // Set configuration
        bms_handler.requested_config[ltc].DCTO = (dcc == 0U) ? LTC6811_1_DCTO_OFF : LTC6811_1_DCTO_30S;
        bms_handler.requested_config[ltc].DCC = dcc;
    }
    return BMS_MANAGER_RC_OK;
}

bit_flag32 bms_manager_api_get_discharge_cells(void) {
    bit_flag32 cells = 0U;
    for (size_t ltc = 0U; ltc < CELLBOARD_SEGMENT_LTC_COUNT; ++ltc) {
        // The first 12 cells are connected to the last LTC
        const size_t ltc_index = CELLBOARD_SEGMENT_LTC_COUNT - ltc - 1U;

        // Get cells from config
        cells |= ((bit_flag32)bms_handler.actual_config[ltc].DCC << (ltc_index * CELLBOARD_SEGMENT_SERIES_PER_LTC_COUNT));
    }
    return cells;
}
