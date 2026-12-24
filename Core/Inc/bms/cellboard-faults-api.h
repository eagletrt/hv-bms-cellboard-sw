/*!
 * \file cellboard-faults-api.h
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Functions to set and read the cellboard faults
 */

#ifndef CELLBOARD_FAULTS_API_H
#define CELLBOARD_FAULTS_API_H

#include "cellboard-faults.h"

/*!
 * \brief Set a fault
 *
 * \param fault The fault to set
 *
 * \retval CELLBOARD_FAULTS_RC_OK if the fault is set
 * \retval CELLBOARD_FAULTS_RC_INVALID_FAULT if the fault does not exist
 */
enum CellboardFaultsReturnCode cellboard_faults_api_set(enum CellboardFault fault);

/*!
 * \brief Reset a fault
 *
 * \attention The mainboard latches the faults it receives, resetting a fault here does not clear it there
 *
 * \param fault The fault to reset
 *
 * \retval CELLBOARD_FAULTS_RC_OK if the fault is reset
 * \retval CELLBOARD_FAULTS_RC_INVALID_FAULT if the fault does not exist
 */
enum CellboardFaultsReturnCode cellboard_faults_api_reset(enum CellboardFault fault);

/*!
 * \brief Check if a fault is set
 *
 * \param fault The fault to check
 *
 * \retval true if the fault is set
 * \retval false if the fault is not set or does not exist
 */
bool cellboard_faults_api_is_set(enum CellboardFault fault);

/*!
 * \brief Check if any fault is set
 *
 * \retval true if at least one fault is set
 * \retval false otherwise
 */
bool cellboard_faults_api_has_faults(void);

#endif // CELLBOARD_FAULTS_API_H
