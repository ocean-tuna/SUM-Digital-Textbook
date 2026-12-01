
/*
 ******************************************************************************
 * BEGIN: Banner
 *-----------------------------------------------------------------------------
 *                                 ETAS GmbH
 *                      D-70469 Stuttgart, Borsigstr. 24
 *-----------------------------------------------------------------------------
 *
 * COPYRIGHT RESERVED, 2020 ETAS GmbH. All rights reserved.
 * The reproduction, distribution and utilization of this document as well as
 * the communication of its contents to others without explicit authorization
 * is prohibited. Offenders will be held liable for the payment of damages.
 * All rights reserved in the event of the grant of a patent, utility model or
 * design.
 *-----------------------------------------------------------------------------
 *    Administrative Information (automatically filled in)
 *-----------------------------------------------------------------------------
 * Project     : GM SUM
 * Component   : SUM_SSC
 * Date        : May 18, 2026
 * Revision    : 8.0.1_Pr36
 * Description : File for managing XCP Handling functionality
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#define SSC_DCM_SLEVEL_09   (5u)
#define SSC_DCM_SLEVEL_0B   (6u)

/*
 ******************************************************************************
 * Includes
 ******************************************************************************
 */
#include "Sum_Ssc_XcpHandling.h"
#include "Sum_Ssc_SBAT_Validation.h"

/*
 ******************************************************************************
 * XCP Service Category Definitions
 ******************************************************************************
 */
typedef enum
{
    XCP_BasicService_request       = 0u,
    XCP_RestrictedService_request  = 1u,
    XCP_UnsupportedService_request = 2u
} Ssc_XcpServiceCategory_t;

/*
 ******************************************************************************
 * XCP Memory Range Category Definitions
 ******************************************************************************
 */
typedef enum
{
    SSC_XCP_NO_RANGE        = 0u,
    SSC_XCP_WHITELIST_RANGE = 1u,
    SSC_XCP_UNLOCK_RANGE    = 2u
} Ssc_XcpMemRangeCategory_t;

/*
 ******************************************************************************
 * Internal Function Declarations
 ******************************************************************************
 */
static Ssc_XcpServiceCategory_t Ssc_Xcp_Translate(uint8 request_id);

static Ssc_XcpMemRangeCategory_t Ssc_XCP_GetRange(const uint8* StartMemory, const uint8* EndMemory);
static Xcp_ErrorCode Ssc_XCP_CheckMemoryBoundaries(const uint8* StartMemory, const uint8* EndMemory);

/*
 ******************************************************************************
 * Internal Function Definitions
 ******************************************************************************
 */

/******************************************************************************
 * Function name   : Ssc_Xcp_Translate
 * Description     : Translates an XCP command ID to its service category.
 * Parameter in    : request_id - XCP command byte 0
 * Return value    : Ssc_XcpServiceCategory_t category of the request
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 615] */
static Ssc_XcpServiceCategory_t Ssc_Xcp_Translate(uint8 request_id)
{
    Ssc_XcpServiceCategory_t category;

    switch (request_id)
    {
        /* ---- XCP Basic Services ----------------------------------------- */
        case 0xFFu: /* CONNECT                  */
        case 0xFEu: /* DISCONNECT               */
        case 0xFDu: /* GET_STATUS / SYNCH        */
        case 0xFAu: /* GET_ID                   */
        case 0xF6u: /* SET_MTA                  */
        case 0xF5u: /* UPLOAD                   */
        case 0xF4u: /* SHORT_UPLOAD             */
        case 0xF2u: /* TRANSPORT_LAYER_CMD      */
        case 0xC0u: /* GET_VERSION / SET_DAQ_PACKED_MODE / GET_DAQ_PACKED_MODE */
        case 0xE3u: /* CLEAR_DAQ_LIST           */
        case 0xE2u: /* SET_DAQ_PTR              */
        case 0xE1u: /* WRITE_DAQ                */
        case 0xE0u: /* SET_DAQ_LIST_MODE        */
        case 0xDFu: /* GET_DAQ_LIST_MODE        */
        case 0xDEu: /* START_STOP_DAQ_LIST      */
        case 0xDDu: /* START_STOP_SYNCH         */
        case 0xDCu: /* GET_DAQ_CLOCK            */
        case 0xDBu: /* READ_DAQ                 */
        case 0xDAu: /* GET_DAQ_PROCESSOR_INFO   */
        case 0xD9u: /* GET_DAQ_RESOLUTION_INFO  */
        case 0xD8u: /* GET_DAQ_LIST_INFO        */
        case 0xD7u: /* GET_DAQ_EVENT_INFO       */
        case 0xD6u: /* FREE_DAQ                 */
        case 0xD5u: /* ALLOC_DAQ               */
        case 0xD4u: /* ALLOC_ODT               */
        case 0xD3u: /* ALLOC_ODT_ENTRY         */
        case 0xC7u: /* WRITE_DAQ_MULTIPLE       */
        case 0xC6u: /* TIME_CORRELATION_PROPERTIES */
        case 0xC5u: /* DTO_CTR_PROPERTIES       */
            category = XCP_BasicService_request;
            break;

        /* ---- XCP Restricted Services ------------------------------------ */
        case 0xFCu: /* GET_COMM_MODE_INFO        */
        case 0xF9u: /* SET_REQUEST               */
        case 0xF3u: /* BUILD_CHECKSUM            */
        case 0xF1u: /* USER_CMD                  */
        case 0xF0u: /* DOWNLOAD                  */
        case 0xEFu: /* DOWNLOAD_NEXT             */
        case 0xEEu: /* DOWNLOAD_MAX              */
        case 0xEDu: /* SHORT_DOWNLOAD            */
        case 0xECu: /* MODIFY_BITS               */
        case 0xEBu: /* SET_CAL_PAGE              */
        case 0xEAu: /* GET_CAL_PAGE              */
        case 0xE9u: /* GET_PAG_PROCESSOR_INFO    */
        case 0xE8u: /* GET_SEGMENT_INFO          */
        case 0xE7u: /* GET_PAGE_INFO             */
        case 0xE6u: /* SET_SEGMENT_MODE          */
        case 0xE5u: /* GET_SEGMENT_MODE          */
        case 0xE4u: /* COPY_CAL_PAGE             */
            category = XCP_RestrictedService_request;
            break;

        /* ---- XCP Unsupported Services ----------------------------------- */
        case 0xF8u: /* GET_SEED                  */
        case 0xF7u: /* UNLOCK                    */
        case 0xD2u: /* PROGRAM_START             */
        case 0xD1u: /* PROGRAM_CLEAR             */
        case 0xD0u: /* PROGRAM                   */
        case 0xCFu: /* PROGRAM_RESET             */
        case 0xCEu: /* GET_PGM_PROCESSOR_INFO    */
        case 0xCDu: /* GET_SECTOR_INFO           */
        case 0xCCu: /* PROGRAM_PREPARE           */
        case 0xCBu: /* PROGRAM_FORMAT            */
        case 0xCAu: /* PROGRAM_NEXT              */
        case 0xC9u: /* PROGRAM_MAX               */
        case 0xC8u: /* PROGRAM_VERIFY            */
            category = XCP_UnsupportedService_request;
            break;

        /* ---- Default: treat as unsupported Service (Other / unrecognized IDs) - */
        default:
            category = XCP_UnsupportedService_request;
            break;
    }

    return category;
}
/******************************************************************************
 * Function name   : Ssc_XCP_GetRange
 * Description     : Determines the memory range category for the given address
 *                   interval by checking configured whitelisted and unlock
 *                   ranges. The full interval [StartMemory, EndMemory] must
 *                   be contained within a configured range to match.
 * Parameter in    : StartMemory - Start address of the memory region
 * Parameter in    : EndMemory   - End address of the memory region
 * Return value    : SSC_XCP_WHITELIST_RANGE - address is in a whitelisted range
 *                   SSC_XCP_UNLOCK_RANGE    - address is in an unlock range
 *                   SSC_XCP_NO_RANGE        - address is not in any range
 *****************************************************************************/

static Ssc_XcpMemRangeCategory_t Ssc_XCP_GetRange(const uint8* StartMemory, const uint8* EndMemory)
{
    Ssc_XcpMemRangeCategory_t category = SSC_XCP_NO_RANGE;
    uint8 idx;

    /* PRQA S 2877 2*/ /* SSC_NUMBER_WHITELISTED_RANGES is configured and can be more than 1 */
    for (idx = 0u; idx < SSC_NUMBER_WHITELISTED_RANGES; idx++)
    {
        if ((StartMemory >= Ssc_WhitelistedMemoryRanges[idx].addressRangeStart) &&
            (EndMemory   <= Ssc_WhitelistedMemoryRanges[idx].addressRangeEnd))
        {
            category = SSC_XCP_WHITELIST_RANGE;
            break;
        }
    }

    if (category == SSC_XCP_NO_RANGE)
    {
        /* PRQA S 2877 2*/ /* SSC_NUMBER_UNLOCK_RANGES is configured and can be more than 1 */
        for (idx = 0u; idx < SSC_NUMBER_UNLOCK_RANGES; idx++)
        {
            if ((StartMemory >= Ssc_UnlockMemoryRanges[idx].addressRangeStart) &&
                (EndMemory   <= Ssc_UnlockMemoryRanges[idx].addressRangeEnd))
            {
                category = SSC_XCP_UNLOCK_RANGE;
                break;
            }
        }
    }

    return category;
}


/******************************************************************************
 * Function name   : Ssc_XCP_CheckMemoryBoundaries
 * Description     : Checks whether access to a memory region is permitted
 *                   based on its range category and the current security level.
 * Parameter in    : StartMemory - Start address of the memory region
 * Parameter in    : EndMemory   - End address of the memory region
 * Return value    : Xcp_ErrorCode no error if boundaries and conditions are correct, otherwise an error code is returned.
 *****************************************************************************/
static Xcp_ErrorCode Ssc_XCP_CheckMemoryBoundaries(const uint8* StartMemory, const uint8* EndMemory)
{
    Xcp_ErrorCode ret = XCP_ERR_ACCESS_DENIED;
    Dcm_SecLevelType secLevel;
    Ssc_XcpMemRangeCategory_t range = Ssc_XCP_GetRange(StartMemory, EndMemory);
    uint8 rmec_value;

    (void)Rte_Call_RP_DcmService_GetSecurityLevel_GetSecurityLevel(&secLevel);
    rmec_value = Ssc_Get_RMEC_Value();

    if ((range == SSC_XCP_WHITELIST_RANGE) &&
        ((rmec_value != 0u) ||
         (SSC_DCM_SLEVEL_09 == secLevel) ||
         (SSC_DCM_SLEVEL_0B == secLevel)))
    {
        ret = XCP_NO_ERROR;
    }
    else if ((range == SSC_XCP_UNLOCK_RANGE) &&
             ((SSC_DCM_SLEVEL_09 == secLevel) ||
              (SSC_DCM_SLEVEL_0B == secLevel)))
    {
        ret = XCP_NO_ERROR;
    }
    else
    {
        /* ret remains XCP_ERR_ACCESS_DENIED */
    }

    return ret;
}

/*
 ******************************************************************************
 * Function Definitions
 ******************************************************************************
 */

/******************************************************************************
 * Function name   : XcpAppl_CmdReceived
 * Description     : Called when a XCP command is received.
 * Parameter in    : XcpCmd          - Command pointer
 * Parameter in    : Length          - Command length
 * Parameter in    : ProtocolLayerId - Protocol layer id
 * Return value    : void
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 613] */
/* PRQA S 1503 2*/ /* Called by the Xcp */
void XcpAppl_CmdReceived(const uint8* XcpCmd,
                                    uint8 Length,
                                    uint8 ProtocolLayerId)
{
    uint8 mode = 0x00u;
    Dcm_SecLevelType secLevel;
    Xcp_GetStatus_t xcp_status;
    uint8 rmec_value;
    boolean sbat_status;

    (void)XcpCmd;
    (void)Length;
    (void)ProtocolLayerId;

    (void)Rte_Call_RP_DcmService_GetSecurityLevel_GetSecurityLevel(&secLevel);
    xcp_status = Xcp_GetStatus();

    if (xcp_status.XcpStatus_en == XCP_STATE_CONNECTED)
    {
        sbat_status = Ssc_SBAT_Is_Status_Valid();
        rmec_value = Ssc_Get_RMEC_Value();
        if (sbat_status == TRUE)
        {
            mode = 0x05u;
        }
        else if ((SSC_DCM_SLEVEL_09 == secLevel) ||
                 (SSC_DCM_SLEVEL_0B == secLevel) ||
                 (rmec_value != 0u))
        {
            mode = 0x04u;
        }
        else
        {
            /* mode remains 0x00 (all resources deactivated) */
        }
    }

    Xcp_SetControlMode(mode);

}
/******************************************************************************
 * Function name   : XcpAppl_CmdCheck
 * Description     : Checks a received XCP command.
 * Parameter in    : XcpCmd_pcu8       - Command pointer
 * Parameter inout : Length_u8         - Command length
 * Parameter in    : ProtocolLayerId_u8 - Protocol layer id
 * Return value    : Std_ReturnType
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 612] */
/* PRQA S 1503 2*/ /* Called by the Xcp */
/*PRQA S 3206 10*/ /* the input parameter Length_u8 is not needed but can't be removed because the function is declared by XCP */
Std_ReturnType XcpAppl_CmdCheck(const uint8* XcpCmd_pcu8,
                                 uint8 Length_u8,
                                 uint8 ProtocolLayerId_u8)
{

    Std_ReturnType result = E_NOT_OK;
    uint8 request_id = XcpCmd_pcu8[0u];
    Ssc_XcpServiceCategory_t category = Ssc_Xcp_Translate(request_id);
    Dcm_SecLevelType secLevel;
    uint8 rmec_value;
    boolean sbat_status;

    sbat_status= Ssc_SBAT_Is_Status_Valid();

    /* SBAT is the Most powerful rule - checked first */
    if (((category == XCP_BasicService_request) ||
         (category == XCP_RestrictedService_request)) &&
        /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
        (Rte_CData_MAC_OPS_CAL() == SSC_MAC_OPS_CAL_DEV_ONLY_CAL_ALLOWED)
        &&
        (sbat_status == TRUE))
    {
        result = E_OK;
    }
    /* Only for Basic Service then check the other conditions */
    else if (category == XCP_BasicService_request)
    {
        rmec_value = Ssc_Get_RMEC_Value();
        (void)Rte_Call_RP_DcmService_GetSecurityLevel_GetSecurityLevel(&secLevel);
        if((rmec_value != 0u) || (SSC_DCM_SLEVEL_09 == secLevel) || (SSC_DCM_SLEVEL_0B == secLevel))
        {
            result = E_OK;
        }
        else
        {
            /* result remains E_NOT_OK */
        }

    }
    else
    {
        /* result remains E_NOT_OK */
    }
    return result;

}

/******************************************************************************
 * Function name   : XcpAppl_MemReadProtection
 * Description     : Check if reading from the requested memory area is allowed.
 * Parameter in    : XcpAddr - Memory start address
 * Parameter in    : Length  - Length of reading area
 * Return value    : Xcp_ErrorCode no error if boundaries and conditions are correct, otherwise an error code is returned.
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 614] */
/* PRQA S 1503 2*/ /* Called by the Xcp */
Xcp_ErrorCode XcpAppl_MemReadProtection(const Xcp_AddrType_t XcpAddr,
                                         uint8 Length)
{
    /* Reject degenerate request: zero length would underflow end-address arithmetic */
    /* Reject address wrap-around: overflow would alias low memory (fail-closed) */
    Xcp_ErrorCode ret_status;
    if ((0u == Length) || ((XcpAddr.AddrValue + (Xcp_AddrValue)Length) < XcpAddr.AddrValue))
    {
        ret_status =  XCP_ERR_ACCESS_DENIED;
    }
    else
    {
        /* PRQA S 0306 2 */ /* XCP address value is stored as integral per XCP protocol */
        const uint8* startAddr = (const uint8*)XcpAddr.AddrValue;
        const uint8* endAddr   = (const uint8*)((XcpAddr.AddrValue + (Xcp_AddrValue)Length) - (uint8)1);

        ret_status =  Ssc_XCP_CheckMemoryBoundaries(startAddr, endAddr);

    }
    return ret_status;

}
