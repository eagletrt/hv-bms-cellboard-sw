/*!
 * \file post-api.c
 * \date 2024-04-16
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Power-On Self Test function to check that every internal system and
 * peripheral is working correctly
 */

#include "post-api.h"

#include "identity-api.h"
#include "cellboard-tasks-api.h"
#include "cellboard-watchdogs-api.h"
#include "bal-api.h"
#include "bms-manager-api.h"
#include "temp-api.h"
#include "sensing-api.h"
#include "discharge-temp-api.h"
#include "led-api.h"
#include "volt-api.h"
#include "can-communication-api.h"
#include "serializer-api.h"
#include "serializer-tasks-api.h"

/*!
 * \brief Initialize all the cellboard modules
 *
 * \attention The order in which the init functions are called matters
 *
 * \param data A pointer to the initialization data
 *
 * \retval POST_RC_UNINITIALIZED if the shared watchdogs, the serializer tasks or the cellboard tasks cannot be initialized
 * \retval POST_RC_OK otherwise
 */
enum PostReturnCode prv_post_api_modules_init(const struct PostInitData *const data) {
    /*
     * The identity initialization function has to be executed
     * before every other function to ensure the proper functionality
     */
    identity_api_init(data->id);

    // Before the modules that use the shared watchdogs
    if (cellboard_watchdogs_api_init(data->get_tick) != WATCHDOG_RC_OK) {
        return POST_RC_UNINITIALIZED;
    }

    /**
     * Some of the function return values can be ignored because they are either
     * always OK or some assertion can be made (like for the NULL checks)
     */
    (void)bms_manager_api_init(data->spi_send, data->spi_send_receive);
    (void)volt_api_init();
    (void)temp_api_init();
    (void)sensing_api_init(data->gpio_set_address, data->adc_start);
    (void)discharge_temp_api_init();
    (void)can_communication_api_init(data->can_networks);
    (void)bal_api_init();
    // TODO: Initialize the flash procedure when it is implemented again, it needs data->system_reset
    (void)led_api_init(data->led_set, data->led_toggle);

    // After the modules that give the values to send
    serializer_api_init();
    if (serializer_tasks_api_init(data->get_tick) != SERIALIZER_TASKS_RC_OK) {
        return POST_RC_UNINITIALIZED;
    }

    // After every module used by the tasks
    if (cellboard_tasks_api_init(data->get_tick) != TASKS_RC_OK) {
        return POST_RC_UNINITIALIZED;
    }

    return POST_RC_OK;
}

enum PostReturnCode prv_post_api_module_setup(void) {
    led_api_set_enable(true);
    return POST_RC_OK;
}

enum PostReturnCode post_api_run(const struct PostInitData data) {
    if (data.id >= CELLBOARD_ID_COUNT) {
        return POST_RC_INVALID_CELLBOARD_ID;
    }
    if (data.system_reset == NULL ||
        data.get_tick == NULL ||
        data.spi_send == NULL ||
        data.spi_send_receive == NULL ||
        data.led_set == NULL ||
        data.led_toggle == NULL) {
        return POST_RC_NULL_POINTER;
    }
    enum PostReturnCode post_code = prv_post_api_modules_init(&data);
    if (post_code != POST_RC_OK) {
        return post_code;
    }

    post_code = prv_post_api_module_setup();

    // TODO: Test that every peripheral is working?

    return post_code;
}
