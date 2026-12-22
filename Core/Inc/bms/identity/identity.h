/**
 * \file identity.h
 * \date 2024-04-26
 * \author Antonio Gelain [antonio.gelain2@gmail.com]
 * \author Alessandro Giustina [giustinalessandro@gmail.com]
 *
 * \brief Module that stores the information about the identity of the current cellboard
 * running this code
 */

#ifndef IDENTITY_H
#define IDENTITY_H

#include <stddef.h>

#include "cellboard-def.h"

/**
 * \brief Identity module handler structure
 *
 * \attention This structure should not be used outside of this function
 *
 * \param cellboard_id The identifier of the current cellboard
 */
struct IdentityHandler {
    enum CellboardId cellboard_id;
};

/**
 * \brief Return code for the identity module functions
 *
 * \details
 *     - IDENTITY_RC_OK the function executed succesfully
 *     - IDENTITY_RC_INVALID_ID the given cellboard id is invalid
 */
enum IdentityReturnCode {
    IDENTITY_RC_OK,
    IDENTITY_RC_INVALID_ID
};

#endif // IDENTITY_H
