/*!
 * \file cellboard-faults.h
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Data types and structures for the cellboard faults
 *
 * \details A fault is set and reset only by the module that detects it
 */

#ifndef CELLBOARD_FAULTS_H
#define CELLBOARD_FAULTS_H

#include <stdbool.h>
#include <stdint.h>

#include "cellboard-def.h"

/*!
 * \brief Return code for the cellboard faults module functions
 */
enum CellboardFaultsReturnCode {
    CELLBOARD_FAULTS_RC_OK,            /*!< Function executed successfully */
    CELLBOARD_FAULTS_RC_INVALID_FAULT, /*!< The given fault does not exist */
};

// TODO: Set LTC_CONFIGURATION, STALE_VOLTAGES and STALE_DISCHARGE_TEMPERATURES in the timeout callbacks of the BMS monitor
// TODO: Set WATCHDOGS in the shared watchdogs pool when a watchdog cannot be started or restarted
enum CellboardFault {

    CELLBOARD_FAULTS_POST_FAILED,                  /*!< The Power-On Self Test failed */
    CELLBOARD_FAULTS_LTC_CONFIGURATION,            /*!< The configuration of the LTCs was not confirmed in time */
    CELLBOARD_FAULTS_STALE_VOLTAGES,               /*!< The cell voltages were not read from the LTCs in time */
    CELLBOARD_FAULTS_STALE_DISCHARGE_TEMPERATURES, /*!< The discharge resistor temperatures were not read from the LTCs in time */
    CELLBOARD_FAULTS_STALE_CELL_TEMPERATURES,      /*!< The ADC did not convert the cell temperatures in time */
    CELLBOARD_FAULTS_BALANCING,                    /*!< The discharged cells do not match the requested ones */
    CELLBOARD_FAULTS_WATCHDOGS,                    /*!< A watchdog could not be started or restarted */
    CELLBOARD_FAULTS_CAN_COMMUNICATION,            /*!< An error with can happened */

    CELLBOARD_FAULTS_COUNT

};

struct CellboardFaultHandler {
    bool cellboard_faults[CELLBOARD_FAULTS_COUNT];
};

#endif // CELLBOARD_FAULTS_H
