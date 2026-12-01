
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
 * Description : File for message processing functions related to PCSM and
 *               Regional Key Provisioning
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */
#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Counters.h"



/* The following array is used to store the status of TX msg counter processing.
** The purpose is to prevent a race condition between incrementing auth counters, in
** the protected message case vs. pcsm message case. */
static PCSM_Syncronization Ssc_TxMsg_Increment_Counter_State[SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES] = {
    {
        108,
        SSC_TXMSG_INCREMENT_STATE_NONE
    },
};

/* PRQA S 1532 2*/ /* Here for modularity */
FUNC(uint8, SUM_SSC_CODE) Ssc_get_Ssc_TxMsg_Increment_Counter_State(Ssc_message_index tx_message_index){
    uint8 ret = SSC_TXMSG_INCREMENT_STATE_NONE;
    uint64 local_secOCFreshnessValueId = Ssc_TxMessage_Configuration[tx_message_index].SecOC_FreshnessValueId;

    #if (SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES < 255)
        uint8 i;
    #else
        uint16 i;
    #endif
    /* This cycle is needed in order to find the correct index of the syncronization flag matching the corresponding
    secOCFreshnessValueId between Ssc_TxMsg_Increment_Counter_State and Ssc_TxMessage_Configuration            */
    /* PRQA S 2877 1*/ // The number of iterations depends on the configuration
    for(i = 0; i < SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES; i++){
        if(Ssc_TxMsg_Increment_Counter_State[i].secOCFreshnessValueId == local_secOCFreshnessValueId){
            ret = Ssc_TxMsg_Increment_Counter_State[i].syncronization_flag;
            /* PRQA S 2469 1*/ // The following assignment is done in order to terminate the loop instead of waste cycle
            i = SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES;
        }
    }

    return ret;
}

FUNC(void, SUM_SSC_CODE) Ssc_set_Ssc_TxMsg_Increment_Counter_State(Ssc_message_index tx_message_index, uint8 state){

    uint64 local_secOCFreshnessValueId = Ssc_TxMessage_Configuration[tx_message_index].SecOC_FreshnessValueId;

    #if (SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES < 255)
        uint8 i;
    #else
        uint16 i;
    #endif
    /* This cycle is needed in order to find the correct index of the syncronization flag matching the corresponding
    secOCFreshnessValueId between Ssc_TxMsg_Increment_Counter_State and Ssc_TxMessage_Configuration            */
    /* PRQA S 2877 1*/ // The number of iterations depends on the configuration
    for(i = 0; i < SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES; i++){
        if(Ssc_TxMsg_Increment_Counter_State[i].secOCFreshnessValueId == local_secOCFreshnessValueId){
            Ssc_TxMsg_Increment_Counter_State[i].syncronization_flag = state;
            /* PRQA S 2469 1*/ // The following assignment is done in order to terminate the loop instead of waste cycle
            i = SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES;
        }
    }

    return;
}

/* Define the TX Process Aggregators */
/**
 * Function:   VehSpd_PCSM_NotificationCallback
 * Desc:       This function is an ipducallback to increment the authoritative counter after confirmation of transmission.
 */
  /* PRQA S 1503 3*/ /* This function will be called by COM */
FUNC(void, SUM_SSC_CODE) VehSpd_PCSM_NotificationCallback(void)
{
/* SYNCHRONOUS CASE */
  (void)Ssc_Counter_increment_authoritative_counter(SSC_TxMessageId_Tx_VehSpd_Prtctd);
  Ssc_set_Ssc_TxMsg_Increment_Counter_State(SSC_TxMessageId_Tx_VehSpd_Prtctd, SSC_TXMSG_INCREMENT_STATE_COMPLETE);
}


/**
 * Function:   VehSpd_PCSM_IpduCallout
 * Desc:       This function is an ipducallout to transmit the 64 bit counter ipdu.
 */
  /* PRQA S 1503 3*/ /* This function will be called by COM */
  /* PRQA S 3673 1 */ /* This is w.r.t making the pointer argument as constant, which is not possible as function varies depending on configuration*/
FUNC(boolean, SUM_SSC_CODE) VehSpd_PCSM_IpduCallout(PduIdType id, PduInfoType * ptr)
{
    uint32 i;
    uint64 counter = Ssc_Counter_GetAuthCounter(SSC_TxMessageId_Tx_VehSpd_Prtctd);

    SUM_PARAM_UNUSED(id);
    /* SYNCHRONOUS CASE */
    for (i = 0u; i < SSC_SIZE_OF_COUNTER; i++)
    {
        ptr->SduDataPtr[SSC_SIZE_OF_COUNTER - 1u - i] = (uint8)(counter & 0xFFu); // Store MSB first
        counter /= 256u; /* Let compiler optimize */
    }

    return TRUE;
}
 


