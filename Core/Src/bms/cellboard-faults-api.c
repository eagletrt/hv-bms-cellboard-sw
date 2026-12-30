/*!
 * \file cellboard-faults-api.c
 * \date 2026-12-22
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Functions to set and read the cellboard faults
 */

#include "cellboard-faults-api.h"

#include <stddef.h>

#include "eagletrt-api.h"

EAGLETRT_STATIC struct CellboardFaultHandler cellboard_faults_handler;

enum CellboardFaultsReturnCode cellboard_faults_api_set(const enum CellboardFault fault) {
    if (fault >= CELLBOARD_FAULTS_COUNT) {
        return CELLBOARD_FAULTS_RC_INVALID_FAULT;
    }
    cellboard_faults_handler.cellboard_faults[fault] = true;
    return CELLBOARD_FAULTS_RC_OK;
}

enum CellboardFaultsReturnCode cellboard_faults_api_reset(const enum CellboardFault fault) {
    if (fault >= CELLBOARD_FAULTS_COUNT) {
        return CELLBOARD_FAULTS_RC_INVALID_FAULT;
    }
    cellboard_faults_handler.cellboard_faults[fault] = false;
    return CELLBOARD_FAULTS_RC_OK;
}

bool cellboard_faults_api_is_set(const enum CellboardFault fault) {
    if (fault >= CELLBOARD_FAULTS_COUNT) {
        return false;
    }
    return cellboard_faults_handler.cellboard_faults[fault];
}

bool cellboard_faults_api_has_faults(void) {
    for (size_t i = 0U; i < CELLBOARD_FAULTS_COUNT; ++i) {
        if (cellboard_faults_handler.cellboard_faults[i]) {
            return true;
        }
    }
    return false;
}
