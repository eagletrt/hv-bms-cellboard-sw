/*!
 * \file identity-api.c
 * \date 2024-04-26
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Module that stores the information about the identity of the current board
 */

#include "identity.h"

#include <string.h>
#include "eagletrt.h"

EAGLETRT_STATIC struct IdentityHandler identity_handler;

enum IdentityReturnCode identity_api_init(const enum CellboardId cellboard_id) {
    memset(&identity_handler, 0U, sizeof(identity_handler));
    if (cellboard_id >= CELLBOARD_ID_COUNT) {
        return IDENTITY_RC_INVALID_ID;
    }

    identity_handler.cellboard_id = cellboard_id;
    return IDENTITY_RC_OK;
}

enum CellboardId identity_api_get_cellboard_id(void) {
    return identity_handler.cellboard_id;
}

seconds identity_api_get_build_time(void) {
    return BUILD_TIME;
}
