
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
 * Description : Manages the GHSM (Generic Hardware Security Module) status,
 *               including initialization, status checks, and response handling.
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

/*
 **********************************************************************************************************************
 * Includes
 **********************************************************************************************************************
 */
#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Utilities.h"
#include "Sum_Ssc_SBAT_Validation.h"
/*************************************************************************************************************************
 * Global Variables
 ************************************************************************************************************************/
/* PRQA S 5087 30 */ /* Required to map variables in proper section */
/* PRQA S 3214 30 */ /* Required to map variables in proper section */
#define SUM_SSC_IVNA_START_SEC_VAR_CLEARED
#include "SUM_SSC_IVNA_MemMap.h"
static boolean Ssc_CheckGHSMInitStatus = FALSE;
static boolean Ssc_isGHSMCheckFinish = (boolean)SSC_GHSM_SP_PROCESS_INCOMPLETED;
#define SUM_SSC_IVNA_STOP_SEC_VAR_CLEARED
#include "SUM_SSC_IVNA_MemMap.h"
/*
 ******************************************************************************
 * Internal Functions
 ******************************************************************************
 */
static FUNC(void, SUM_SSC_CODE) Ssc_HandleGHSMResponse(const ecy_hsm_GhsmCdd_PgrmgStatus *Ssc_SP_SBAT_PgrmgStatus);

// Function to get the GHSM status
/**
 ******************************************************************************
 * Function:   Ssc_GetGHSMStatus
 * Desc:       Retrieves the current status of the GHSM.
 *
 * @return Current status of the GHSM as a boolean.
 ******************************************************************************
 */
 /* PRQA S 1505 1*/ /*This function can be called in another unit in the future */
FUNC(boolean, SUM_SSC_CODE) Ssc_GetGHSMStatus(void)
{
    return Ssc_CheckGHSMInitStatus;
}

// Function to set the GHSM status
/**
 ******************************************************************************
 * Function:   Ssc_SetGHSMStatus
 * Desc:       Sets the status of the GHSM.
 *
 * @param[in] GHSM_Status The new status to set for the GHSM (true/false).
 ******************************************************************************
 **/
/* PRQA S 1505 1*/ /*This function can be called in another unit in the future */
FUNC(void, SUM_SSC_CODE) Ssc_SetGHSMStatus(boolean GHSM_Status)
{
    Ssc_CheckGHSMInitStatus = GHSM_Status;
}

// Function to get the GHSM check finish status
/**
 ******************************************************************************
 * Function:   Ssc_GetGHSMCheckFinish
 * Desc:       Retrieves the completion status of the GHSM check.
 *
 * @return Current check finish status of the GHSM as a boolean.
 ******************************************************************************
 **/
/* PRQA S 1505 1*/ /*This function can be called in another unit in the future */
FUNC(boolean, SUM_SSC_CODE) Ssc_GetGHSMCheckFinish(void)
{
    return Ssc_isGHSMCheckFinish;
}

// Function to set the GHSM check finish status
/**
 ******************************************************************************
 * Function:   Ssc_SetGHSMCheckFinish
 * Desc:       Sets the completion status of the GHSM check.
 *
 * @param[in] isGHSMCheckFinish The new completion status to set (true/false).
 ******************************************************************************
 **/
/* PRQA S 1505 1*/ /*This function can be called in another unit in the future */
FUNC(void, SUM_SSC_CODE) Ssc_SetGHSMCheckFinish(boolean isGHSMCheckFinish)
{
    Ssc_isGHSMCheckFinish = isGHSMCheckFinish;
}

/*
 ******************************************************************************
 * Function:   Ssc_GetInitializeHWIO_SP_Status
 * Desc:       Calls the RTE function to initialize the HWIO SP status and updates
 *             the GHSM status. The function updates the GHSM status based on the
 *             return result and the command state from SP_PgrmgStatus.
 * Arguments:  - ecy_hsm_GhsmCdd_PgrmgStatus* SP_PgrmgStatus: Pointer to the status structure
 *             SP_PgrmgStatus to store information about the command status.
 * Return:     - Std_ReturnType: Result from the RTE function, indicating whether
 *             the initialization was successful or not.
 ******************************************************************************
 **/
/* PRQA S 1532 1*/ /*This function called in another unit */
FUNC(void, SUM_SSC_CODE) Ssc_GetInitializeHWIO_SP_Status(void)
{
    Std_ReturnType ret;
	ecy_hsm_GhsmCdd_PgrmgStatus SP_PgrmgStatus;
    ret = Rte_Call_RP_GHSM_SSC_HWIO_SP_GhsmCdd_OP_CompleteInit(&SP_PgrmgStatus);

    if ((SP_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_COMPLETE) && (ret == E_OK))
    {
        Ssc_SetGHSMStatus((boolean)SSC_GHSM_SP_INIT_RESULT_OK);
        Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_COMPLETION );
    }
    else if ((SP_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_BUSY_OK) && (ret == E_OK))
    {
        Ssc_SetGHSMStatus((boolean)SSC_GHSM_SP_INIT_RESULT_NOK);
        Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_INCOMPLETED);
    }
    else
    {
        Ssc_SetGHSMStatus((boolean)SSC_GHSM_SP_INIT_RESULT_NOK);
        Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_COMPLETION );
    }
}

// Function to verify the GHSM status
/**
 ******************************************************************************
 * Function:   Ssc_VerifyGHSMStatus
 * Desc:       Verifies and updates the GHSM status based on current conditions.
 *             This function checks the current state and handles transitions accordingly.
 ******************************************************************************
 **/
 /* PRQA S 1532 1*/ /*This function relates to SBAT, so it should be here */
FUNC(void, SUM_SSC_CODE) Ssc_VerifyGHSMStatus(void)
{
    Std_ReturnType ret;                            // Variable to hold the return status from function calls
    ecy_hsm_GhsmCdd_PgrmgStatus Ssc_SP_SBAT_PgrmgStatus; // Structure to hold status from GHSM

    // Check initial conditions for GHSM status and completion
    if (((boolean)SSC_GHSM_SP_INIT_RESULT_NOK == Ssc_GetGHSMStatus()) &&
        ((boolean)SSC_GHSM_SP_PROCESS_INCOMPLETED == Ssc_GetGHSMCheckFinish()))
    {
        // Call to get the programming status from GHSM
        ret = Rte_Call_RP_GHSM_SSC_HWIO_SP_GhsmCdd_OP_GetPgrmgStatus(&Ssc_SP_SBAT_PgrmgStatus);

        if (ret == E_OK)
        {
            // Handle the response if the call is successful
            Ssc_HandleGHSMResponse(&Ssc_SP_SBAT_PgrmgStatus);
        }
        else
        {
            // Set GHSM status to not allowed and mark check as completed if the call fails
            Ssc_SetGHSMStatus((boolean)SSC_GHSM_SP_INIT_RESULT_NOK);
            Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_COMPLETION );
        }
    }
}

// Function to handle GHSM response
/**
 ******************************************************************************
 * Function:   Ssc_HandleGHSMResponse
 * Desc:       Handles the response based on the status of the GHSM.
 *
 * @param[in] Ssc_SP_SBAT_PgrmgStatus Pointer to the status structure from GHSM.
 ******************************************************************************
 */
static FUNC(void, SUM_SSC_CODE) Ssc_HandleGHSMResponse(const ecy_hsm_GhsmCdd_PgrmgStatus *Ssc_SP_SBAT_PgrmgStatus)
{
    static uint16 Ssc_Timer50000us = 0; // Static timer variable for 50ms intervals

    // Check if the command state indicates completion
    if (Ssc_SP_SBAT_PgrmgStatus->cmdState == SSC_GHSM_SP_CMD_STATE_COMPLETE)
    {
        // Update GHSM status to allowed and mark check as completed
        Ssc_SetGHSMStatus((boolean)SSC_GHSM_SP_INIT_RESULT_OK);
        Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_COMPLETION );
    }
    else if (Ssc_SP_SBAT_PgrmgStatus->cmdState == SSC_GHSM_SP_CMD_STATE_BUSY_OK)
    {
        // Check if the timer has reached the limit
        if (Ssc_Timer50000us >= (uint16)SSC_TIMER_50000US_LIMIT)
        {
            // Update GHSM status to not allowed and mark check as completed
            Ssc_SetGHSMStatus((boolean)SSC_GHSM_SP_INIT_RESULT_NOK);
            Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_COMPLETION );
            Ssc_Timer50000us = 0; // Reset timer
        }
        else
        {
            // Increment timer and update check status
            Ssc_Timer50000us = Ssc_Timer50000us + SSC_MAIN_EXECUTION_RATE_IN_US;
            Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_INCOMPLETED);
        }
    }
    else
    {
        // Set GHSM status to not allowed if none of the above conditions are met
        Ssc_SetGHSMStatus((boolean)SSC_GHSM_SP_INIT_RESULT_NOK);
        Ssc_SetGHSMCheckFinish((boolean)SSC_GHSM_SP_PROCESS_COMPLETION );
    }
}
