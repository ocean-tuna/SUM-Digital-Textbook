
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
 * Description : File for managing Counter Sync Messages
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

/******************************************************************************
 * Includes
 *****************************************************************************/
#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Counters.h"

/******************************************************************************
 * Data Variables
 *****************************************************************************/
/* PRQA S 3218 1 *//* in CAN PN configurations (SSC_PCSM_NUMBER_PNS > 0), this array is accessed by multiple functions */
static Ssc_PCSM_SendCounter_Type Ssc_PCSM_message_counter[SSC_NUM_TX_SECURED_MESSAGES];

#if ((SSC_NUM_RX_SECURED_MESSAGES > 0) && (SSC_PN_ACTIVE_COUNTER_RESYNC == STD_ON))
static boolean Ssc_RxCounter_Resync_previous_PN_status[SSC_RX_NUMBER_PNS];
#endif

/*
 ******************************************************************************
 * Internal Functions
 ******************************************************************************
 */

/*****************************************************************************
 * Functions
 *****************************************************************************/

#if (SSC_PCSM_NUMBER_PNS > 0u)
/******************************************************************************
* Function    : Ssc_PCSM_Get_PCSM_message_counter
* Description : Retrieve PCSM message counter data.
* Arguments   : None
* Return      : None
* Remarks     : None
******************************************************************************/
/* PRQA S 1532 3*/ /* Here for modularity */
FUNC(Ssc_PCSM_SendCounter_Type, SUM_SSC_CODE) Ssc_PCSM_Get_PCSM_message_counter(Ssc_message_index tx_message_index){
	return Ssc_PCSM_message_counter[tx_message_index];
}
#endif /* SSC_PCSM_NUMBER_PNS > 0u */


/******************************************************************************
* Function    : Ssc_PCSM_Protected_Message_Processed
* Description : Called each time a protected message is processed.
* Arguments   : index of message
* Return      : None
******************************************************************************/
/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(void, SUM_SSC_CODE) Ssc_PCSM_Protected_Message_Processed(Ssc_message_index index)
{
   if (index < SSC_NUM_TX_SECURED_MESSAGES)
   {
      if (Ssc_PCSM_message_counter[index] != 0u)
      {
         Ssc_PCSM_message_counter[index]--;
      }
   }
}


#if ((SSC_PN_ACTIVE_COUNTER_RESYNC == STD_ON) && (SSC_NUM_RX_SECURED_MESSAGES > 0))
/******************************************************************************
* Function    : Ssc_RxCounter_Resync_Init
* Description : Called at startup to initial data structures.
* Arguments   : None
* Return      : None
* Remarks     : [$Satisfies $SDD_SSC 016]
******************************************************************************/
FUNC(void, SUM_SSC_CODE) Ssc_RxCounter_Resync_Init(void)
{
    uint32 i;

    for (i = 0; i < SSC_RX_NUMBER_PNS; i++)
    {
        Ssc_RxCounter_Resync_previous_PN_status[i] = FALSE;
    }
}

/******************************************************************************
* Function    : Ssc_RxCounter_Resync_Process
* Description : Called periodically to check the status of RX PNs.
* Arguments   : Nome
* Return      : None
* Remarks     : [$Satisfies $SDD_SSC 017]
******************************************************************************/
FUNC(void, SUM_SSC_CODE) Ssc_RxCounter_Resync_Process(void)
{
    uint32 i, j, k;
    boolean pnactive;

    for (i = 0; i < SSC_RX_NUMBER_PNS; i++)
    {
        pnactive = Ssc_PN_RxInformation[i].Ssc_PduActive();

        /* Check in the partial network just became active. */
        if ((pnactive != FALSE) && (Ssc_RxCounter_Resync_previous_PN_status[i] == FALSE))
        {
            /* This partial network just became active, set the resync flag for all active counters
             * related to this PN.
             */
            for (j = 0; j < Ssc_PN_RxInformation[i].number_msgs; j++)
            {
                /* Process the Tentative Counter if the MACT entry is enabled. */
            	for(k=0u; k<Ssc_RxMessage_Configuration[Ssc_PN_RxInformation[i].msglist[j]].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber; k++)
            	{
                    if (FALSE != Ssc_RxMessage_Configuration[Ssc_PN_RxInformation[i].msglist[j]].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[k].EntryEnabled())
                    {
                        Ssc_Rxc_PN_active_counter_resync(Ssc_PN_RxInformation[i].msglist[j]);
                        break;
                    }
            	}
            }
        }
        Ssc_RxCounter_Resync_previous_PN_status[i] = pnactive;
    }
}
#endif

