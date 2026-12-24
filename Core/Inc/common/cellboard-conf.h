/**
 * @file cellboard-conf.h
 * @date 2024-04-16
 * @author Antonio Gelain [antonio.gelain2@gmail.com]
 *
 * @brief Main configuration for the cellboard project
 *
 * @attention Do not touch unless you known whay you are doing
 */

#ifndef CELLBOARD_CONF_H
#define CELLBOARD_CONF_H

/*** ######################### VERSION ################################### ***/

/**
 * @defgroup version
 * @brief Version of the cellboard firmware, sent via CAN
 * {@
 */
#define CELLBOARD_VERSION_MAJOR (1U)
#define CELLBOARD_VERSION_MINOR (0U)
#define CELLBOARD_VERSION_PATCH (0U)

/** @} */

/*** ######################### MODULE SELECTION ########################## ***/

/**
 * @defgroup modules
 * @brief Enable or disable the internal modules of the project
 * {@
 */
#define CONF_POST_MODULE_ENABLE
#define CONF_IDENTITY_MODULE_ENABLE
#define CONF_TIMEBASE_MODULE_ENABLE
#define CONF_TASKS_MODULE_ENABLE
#define CONF_VOLTAGE_MODULE_ENABLE
#define CONF_TEMPERATURE_MODULE_ENABLE
#define CONF_CAN_COMM_MODULE_ENABLE
#define CONF_WATCHDOG_MODULE_ENABLE
#define CONF_BALANCING_MODULE_ENABLE
#define CONF_BMS_MANAGER_MODULE_ENABLE
#define CONF_LED_MODULE_ENABLE
#define CONF_ERROR_MODULE_ENABLE

/** @} */

/*** ######################### STRINGS INFORMATION ####################### ***/

/**
 * @defgroup strings
 * @brief Add useful strings that can be printed to get more info
 * {@
 */
// #define CONF_POST_STRINGS_ENABLE
// #define CONF_IDENTITY_STRINGS_ENABLE
// #define CONF_TIMEBASE_STRINGS_ENABLE
// #define CONF_TASKS_STRINGS_ENABLE
// #define CONF_VOLTAGE_STRINGS_ENABLE
// #define CONF_TEMPERATURE_STRINGS_ENABLE
// #define CONF_CAN_COMM_STRINGS_ENABLE
// #define CONF_WATCHDOG_STRINGS_ENABLE
// #define CONF_BALANCING_STRINGS_ENABLE
// #define CONF_BMS_MANAGER_STRINGS_ENABLE
// #define CONF_LED_STRINGS_ENABLE
// #define CONF_ERROR_STRINGS_ENABLE

/** @} */

/*** ######################### DEBUG INFORMATION ####################### ***/

/**
 * @defgroup debug
 * @brief Add useful debug utilities
 * {@
 */

// Enable small demo to test all cellboard functionality
#define CONF_DEMO_ENABLE

// Enable small demo to test all cellboard functionality
#define CONF_DEMO_DISCHARGE_ENABLE

// Enable custom asserts
#define CONF_FULL_ASSERT_ENABLE

// Enable manual discharge
// #define CONF_MANUAL_DISCHARGE_ENABLE

/** @} */

/*** ######################### TASKS INTERVALS ########################### ***/

/**
 * @defgroup tasks_intervals
 * @brief Intervals of the cellboard tasks in ms
 * {@
 */

// Start of the temperatures ADC conversion
#define CELLBOARD_TASKS_ADC_INTERVAL_MS (10U)

// Run of the BMS monitor FSM
#define CELLBOARD_TASKS_BMS_FSM_INTERVAL_MS (2U)

// Run of the main control FSM
#define CELLBOARD_TASKS_CONTROL_FSM_INTERVAL_MS (1U)

// Flush of the CAN transmission queues
#define CELLBOARD_TASKS_PROCESS_TX_INTERVAL_MS (1U)

// Drain of the CAN reception queues
#define CELLBOARD_TASKS_PROCESS_RX_INTERVAL_MS (1U)

// Update of the LED state
#define CELLBOARD_TASKS_LED_INTERVAL_MS (10U)

/** @} */

/*** ######################### FSM ########################### ***/

/**
 * @defgroup fsm
 * @brief Fsm configurations
 * {@
 */

// Time that a safe state needs to persist to go back to idle
#define CELLBOARD_FSM_EXIT_TIMEOUT_MS (2000U)

/** @} */

#endif // CELLBOARD_CONF_H
