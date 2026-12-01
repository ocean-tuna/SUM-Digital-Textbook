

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
 * Description : File for managing message anti-replay counters
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Counters.h"

/*******************************************************************************
  Data
 ********************************************************************************/

/* PRQA S 3214 1*/ /* Global Static variable definitions grouped into single SEC_RAM_VAR memory mapping section */
#define SUM_SSC_IVNA_START_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"

/* The counters are not part of any Rids to be written */

/* the active counter in NVM is not modified by the SSC during flashing events. */
static VAR(uint64, SUM_SSC_APPL_DATA) Ssc_Rxc_ActiveCounter[SSC_NUM_RX_SECURED_MESSAGES];

/* [$Satisfies $SDD_SSC 540]*/
static VAR(uint64, SUM_SSC_APPL_DATA) Ssc_Rxc_TentativeCounter[SSC_NUM_RX_SECURED_MESSAGES];

/* Temporary Counter is a static member with no outside access. */
static VAR(uint64, SUM_SSC_APPL_DATA) Ssc_Rxc_TemporaryCounter[SSC_NUM_RX_SECURED_MESSAGES];
static VAR(uint64, SUM_SSC_APPL_DATA) Ssc_Rxc_FallbackCounter[SSC_NUM_RX_SECURED_MESSAGES];

static Ssc_Rxc_MessageState_type Ssc_Rxc_MessageState[SSC_NUM_RX_SECURED_MESSAGES];


#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
static VAR(uint64, SUM_SSC_APPL_DATA) Ssc_Txc_AuthoritativeCounter[SSC_NUM_TX_SECURED_MESSAGES];

#endif
/* PRQA S 3214 1*//* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_STOP_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/*******************************************************************************
  Const
 *******************************************************************************/

/*******************************************************************************
  Internal
 *******************************************************************************/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(boolean, SUM_SSC_CODE) Ssc_Rxc_VerifiedOnActive(Ssc_message_index rx_message_index);
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(boolean, SUM_SSC_CODE) Ssc_Rxc_HandleServiceBasedMessage(Ssc_message_index rx_message_index);
#endif


#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(boolean, SUM_SSC_CODE) Ssc_Rxc_VerifiedOnTentative(Ssc_message_index rx_message_index);
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_Rxc_DoneFirstSync(Ssc_message_index rx_message_index);
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_Rxc_FailedOnActive(Ssc_message_index rx_message_index);
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_Rxc_FailedOnTentative(Ssc_message_index rx_message_index);
#endif

/* Do not write a setter function for Ssc_Rxc_ActiveCounter */

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_isValidFV_WithinAcceptanceWindow(uint64 freshnessValue64, Ssc_message_index RxMsg_index);
static FUNC(boolean, SUM_SSC_CODE) Ssc_check_accept_window_mask(uint32 RxMsgBitChk_index,uint32 RxMsg_index) ;
static FUNC(void, SUM_SSC_CODE)	Ssc_set_accept_window_mask(uint32 RxMsg_index,uint32 AW_MsgBitset);
static FUNC(void, SUM_SSC_CODE)	Ssc_Initialize_RxFvid_windowMaskIndex(uint8 WindowSize, uint8 Rx_Index);
static FUNC(void, SUM_SSC_CODE) Ssc_LeftShift_AcceptWindowList(uint32 shift_val,uint32 HighestFV_index);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_check_IsMsgAcceptedAlready(uint64 FreshnessVal,uint32 RxMsgIndx);


/******************************************************************************/
/* PRQA S 1503 3*/ /* This function will be called by user */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
FUNC(uint64, SUM_SSC_CODE) Ssc_Counter_GetActiveCounter(Ssc_message_index rx_message_index)
{
    uint64 ret = 0;
	/* PRQA S 3469 4*/ /*Function-like macro defined by the RTE*/
    if (rx_message_index < SSC_NUM_RX_SECURED_MESSAGES) {
        SSC_ENTER_CS_RXCOUNTERS();
        ret = Ssc_Rxc_ActiveCounter[rx_message_index];
        SSC_EXIT_CS_RXCOUNTERS();
    }
    return ret;
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES > 0 */

/******************************************************************************/
/* PRQA S 1532 3*/ /* This function will be called by OS */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
FUNC(void, SUM_SSC_CODE) Ssc_Rxc_SetMessageStateauthVerifyAttempts(Ssc_message_index rx_message_index, uint8 state)
{
	Ssc_Rxc_MessageState[rx_message_index].authVerifyAttempts = state;
    return;
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */

/******************************************************************************/
/* PRQA S 1503 3*/ /* This function will be called by OS */
/* PRQA S 1532 2 */ /*  non optimal reference of this function is tested and does not hinder functionality */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
FUNC(Ssc_Rxc_MessageState_type, SUM_SSC_CODE) Ssc_Rxc_GetMessageState(Ssc_message_index rx_message_index)
{

    Ssc_Rxc_MessageState_type ret = {0, 0, FALSE, FALSE, FALSE, 0, 0, 0};
    if (rx_message_index < SSC_NUM_RX_SECURED_MESSAGES) {
        ret = Ssc_Rxc_MessageState[rx_message_index];
    }
    return ret;
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */

/******************************************************************************/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* PRQA S 1503 3*/ /* This function will be called by OS */
/* PRQA S 1532 3*/ /* Here for modularity */
FUNC(void, SUM_SSC_CODE) Ssc_Rxc_Verified(Ssc_message_index rx_message_index)
{
    Ssc_Rxc_MessageState_type const* state = &Ssc_Rxc_MessageState[rx_message_index];
    boolean doAlert;

    /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_ENTER_CS_RXCOUNTERS();
    if (state->Tentative_Valid != FALSE) {
        doAlert = Ssc_Rxc_VerifiedOnTentative(rx_message_index);
    } else {
        doAlert = Ssc_Rxc_VerifiedOnActive(rx_message_index);
    }
    /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_EXIT_CS_RXCOUNTERS();
    if (doAlert == TRUE)
    {
        Ssc_alert_verified(rx_message_index);
    }
}
#endif

/******************************************************************************/
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(boolean, SUM_SSC_CODE) Ssc_Rxc_VerifiedOnActive(Ssc_message_index rx_message_index)
{
    /* [$Satisfies $SDD_SSC 544]*/
    boolean updateActiveCounter = TRUE;

    /* Check message type - only service-based messages with AW support need handling */
    if(Ssc_RxMessage_Configuration[rx_message_index].Ssc_MACTEntry->AcceptanceWindow_Support == TRUE)
    {
        updateActiveCounter = Ssc_Rxc_HandleServiceBasedMessage(rx_message_index);
    }

    /*
     * Update Active counter only if:
     * - Service-based (AW) message: Only update if FV > HighestFV (not within AW range) */
    if ((updateActiveCounter == TRUE) &&
        (Ssc_Rxc_TemporaryCounter[rx_message_index] > Ssc_Rxc_ActiveCounter[rx_message_index]))
    {
    	SSC_WRITE_SECURE_RAM(Ssc_Rxc_ActiveCounter[rx_message_index], Ssc_Rxc_TemporaryCounter[rx_message_index]);
    }

    if (Ssc_Rxc_MessageState[rx_message_index].FreshnessCounterLength == 64u)
    {
        /* Increment number of successful MAC verifications if not reached the threshold */
        if (Ssc_Rxc_MessageState[rx_message_index].MacVerifyPass < SSC_MAC_VERIFY_PASS_THRESHOLD)
        {
            Ssc_Rxc_MessageState[rx_message_index].MacVerifyPass++;
        }
    }

    if (FALSE == Ssc_Rxc_MessageState[rx_message_index].HasSeenTentativeVerification)
    {
        /* Active Counter is already synchronized, we shall accept only PCSM value >= ActiveCounter + 2^FCNTL */
        Ssc_Rxc_DoneFirstSync(rx_message_index);
    }
    return TRUE;
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */

/******************************************************************************/
/* PRQA S 3219 3*/ /* Helper function to handle service-based (AW) message verification */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(boolean, SUM_SSC_CODE) Ssc_Rxc_HandleServiceBasedMessage(Ssc_message_index rx_message_index)
{
    boolean updateActiveCounter = TRUE;
    uint8 i;
    uint32 RecordHighestFV_index;
    boolean entry_found = FALSE;

    /* Find the corresponding AW config entry for this service-based message */
    for(i = 0; (i < SSC_NUM_RX_SECURED_MESSAGES_SERVICEBASED) && (entry_found == FALSE); i++)
    {
        entry_found = (Ssc_RxServiceMsg_RecordHighestFVSeen_Config[i].SecOC_FreshnessValueId == \
                      Ssc_RxMessage_Configuration[rx_message_index].Ssc_MACTEntry->AuthenticationId) ? TRUE : FALSE;
    }

    if(entry_found)
    {
        /* PRQA S 3387 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
        /* PRQA S 3440 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
        RecordHighestFV_index = --i;

        /* Check if this is the first successful MAC verification for this service message */
        if(Ssc_Rxc_MessageState[rx_message_index].MacVerifyPass == 0U)
        {
            /* First message: update HighestFVSeen and set flag - already done in Ssc_UpdateAcceptanceWindow */
            updateActiveCounter = TRUE;
        }
        else
        {
            /* If TemporaryCounter < HighestFVSeen, FV was within AW,
             * so do NOT update Active counter. HighestFVSeen is updated in Ssc_UpdateAcceptanceWindow()
             * only when FV >= previous HighestFVSeen or on first message. */
            if(Ssc_Rxc_TemporaryCounter[rx_message_index] < \
               Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen)
            {
                updateActiveCounter = FALSE;
            }
        }
    }

    return updateActiveCounter;
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */


/******************************************************************************/
/* PRQA S 1532 3*/ /* This function will be called by Sum_Ss_FhreshnessValueManager.c*/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
FUNC(void, SUM_SSC_CODE) Ssc_Rxc_VerifiedOnFallback(Ssc_message_index rx_message_index)
{
    /* [$Satisfies $SDD_SSC 546] */
    /* PRQA S 3469 4*/ /*Function-like macro defined by the RTE*/
    SSC_ENTER_CS_RXCOUNTERS();
    SSC_WRITE_SECURE_RAM(Ssc_Rxc_MessageState[rx_message_index].Tentative_Valid, FALSE);

    if (Ssc_Rxc_FallbackCounter[rx_message_index] > Ssc_Rxc_ActiveCounter[rx_message_index])
    {
    	SSC_WRITE_SECURE_RAM(Ssc_Rxc_ActiveCounter[rx_message_index], Ssc_Rxc_FallbackCounter[rx_message_index]);
    }
	/* PRQA S 3469 4*/ /*Function-like macro defined by the RTE*/
    SSC_EXIT_CS_RXCOUNTERS();
    Ssc_alert_verified(rx_message_index);
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */

/******************************************************************************/
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(boolean, SUM_SSC_CODE) Ssc_Rxc_VerifiedOnTentative(Ssc_message_index rx_message_index)
{
    boolean doAlert = FALSE;
#if SSC_COUNTER_SYNC_BY_ONE_MAC_VERIFICATION
    Ssc_Rxc_MessageState_type *state = &Ssc_Rxc_MessageState[rx_message_index];

	/* HasSeenTentativeVerification is FALSE until first successful MAC verification
	   after startup; while FALSE, accept any counter value regardless of active counter */
	if ((Ssc_Rxc_TentativeCounter[rx_message_index] > Ssc_Rxc_ActiveCounter[rx_message_index])
		|| (FALSE == state->HasSeenTentativeVerification))
	{
    	SSC_WRITE_SECURE_RAM(Ssc_Rxc_ActiveCounter[rx_message_index], Ssc_Rxc_TentativeCounter[rx_message_index]);
    }

    SSC_WRITE_SECURE_RAM(state->Tentative_Valid, FALSE);
    Ssc_Rxc_DoneFirstSync(rx_message_index);
    doAlert = TRUE;
#else /* SSC_COUNTER_SYNC_BY_ONE_MAC_VERIFICATION STD_OFF */
    Ssc_Rxc_MessageState_type *state = &Ssc_Rxc_MessageState[rx_message_index];

    /* [$Satisfies $SDD_SSC 436]*/
    SSC_WRITE_SECURE_RAM(Ssc_Rxc_TentativeCounter[rx_message_index], Ssc_Rxc_TemporaryCounter[rx_message_index]);
    if (state->MAC_Pass == 0u) {
        /* [$Satisfies $SDD_SSC 545] */
        SSC_WRITE_SECURE_RAM(state->MAC_Pass, 1u);
        /* [$GB_IVNA  CYS-VMA3a102_187] No alert verified, because this is first pass */
    } else {
		/* HasSeenTentativeVerification is FALSE until first successful MAC verification
		   after startup; while FALSE, accept any counter value regardless of active counter */
    	if ((Ssc_Rxc_TentativeCounter[rx_message_index] > Ssc_Rxc_ActiveCounter[rx_message_index])
			|| (FALSE == state->HasSeenTentativeVerification))
		{
        	SSC_WRITE_SECURE_RAM(Ssc_Rxc_ActiveCounter[rx_message_index], Ssc_Rxc_TentativeCounter[rx_message_index]);
        }

        SSC_WRITE_SECURE_RAM(state->Tentative_Valid, FALSE);
        Ssc_Rxc_DoneFirstSync(rx_message_index); /* GUID: CYS-XXXXXXXX / CR 1001666 */
        /* [$GB_IVNA CYS-VMA3a102_186] */
        doAlert = TRUE;
    }
#endif /* SSC_COUNTER_SYNC_BY_ONE_MAC_VERIFICATION */
    return doAlert;
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */

/******************************************************************************/
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_Rxc_DoneFirstSync(Ssc_message_index rx_message_index)
{
    SSC_WRITE_SECURE_RAM(Ssc_Rxc_MessageState[rx_message_index].HasSeenTentativeVerification, TRUE);
}
#endif

/******************************************************************************/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* PRQA S 1503 3*/ /* This function will be called by OS */
/* PRQA S 1532 3*/ /* Here for modularity */
FUNC(void, SUM_SSC_CODE) Ssc_Rxc_Failed(Ssc_message_index rx_message_index)
{
    Ssc_Rxc_MessageState_type const* state = &Ssc_Rxc_MessageState[rx_message_index];

    /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_ENTER_CS_RXCOUNTERS();
    if (state->Tentative_Valid != FALSE) {
        Ssc_Rxc_FailedOnTentative(rx_message_index);
    } else {
        Ssc_Rxc_FailedOnActive(rx_message_index);
    }
    /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_EXIT_CS_RXCOUNTERS();

    Ssc_alert_not_verified(rx_message_index);
}
#endif

/******************************************************************************/
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_Rxc_FailedOnActive(Ssc_message_index rx_message_index)
{
    /* [$GB_IVNA CYS-VMA3a102_170] [$Satisfies $SDD_SSC 548]*/
    Ssc_report_operational_failure(rx_message_index, MAC_Active_Fail);
}
#endif

/******************************************************************************/
/* PRQA S 1532 3*/ /* This function will be called by Sum_Ss_FhreshnessValueManager.c*/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
FUNC(void, SUM_SSC_CODE) Ssc_Rxc_FailedOnFallback(Ssc_message_index rx_message_index)
{
    const Ssc_Rxc_MessageState_type *state = &Ssc_Rxc_MessageState[rx_message_index];

    if (state->MAC_Fail == 1u) {
        /* [$Satisfies $SDD_SSC 547] */
        SSC_WRITE_SECURE_RAM(Ssc_Rxc_MessageState[rx_message_index].Tentative_Valid, FALSE);
    } else {
        /* [$GB_IVNA CYS-VMA3a102_171] [$Satisfies $SDD_SSC 549]*/
		/* PRQA S 3469 4*/ /*Function-like macro defined by the RTE*/
        Ssc_report_operational_failure(rx_message_index, MAC_Tentative_Fail_Active_Fail);
        SSC_ENTER_CS_RXCOUNTERS();
        Ssc_Rxc_FailedOnTentative(rx_message_index);
        SSC_EXIT_CS_RXCOUNTERS();
    }
    Ssc_alert_not_verified(rx_message_index);
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */

/******************************************************************************/
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_Rxc_FailedOnTentative(Ssc_message_index rx_message_index)
{
    /* [$Satisfies $SDD_SSC 547] */
    SSC_WRITE_SECURE_RAM(Ssc_Rxc_MessageState[rx_message_index].MAC_Fail, 1u);
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */

/*
 * NOTE: This code is limited to cases with no more than 32 bits of
 * authoritative counter in the received message. Current ECUs use
 * 27 bits.
 */
/******************************************************************************/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
 /* [$Satisfies $SDD_SSC 537] */
/* PRQA S 1532 3 */ //Here for modularity
/* PRQA S 1503 3*/ /* This function will be called by OS */
FUNC(uint64, SUM_SSC_CODE) Ssc_Rxc_create_temporary_counter(Ssc_message_index rx_message_index, uint64 truncatedFreshnessValue)
{
    Ssc_Rxc_MessageState_type const* state = &Ssc_Rxc_MessageState[rx_message_index];
    uint64 lsbitmask = Ssc_LSB_BitMaskTable[state->FreshnessCounterLength];
    /* [$Satisfies $SDD_SSC 542] */
    uint64 Local_Counter;
    uint32 Local_Counter_LSB;      /* [$GB_IVNA CYS-VMA3a102_252] */
    uint64 Local_Counter_MSB;      /* [$GB_IVNA CYS-VMA3a102_255] */

    if (state->Tentative_Valid != FALSE) {
        Local_Counter = Ssc_Rxc_TentativeCounter[rx_message_index];
    } else {
        /* [$Satisfies $SDD_SSC 541] */
        Local_Counter = Ssc_Rxc_ActiveCounter[rx_message_index];
    }

    /* [$GB_IVNA CYS-VMA3a102_253] [$GB_IVNA CYS-VMA3a102_254]*/
    Local_Counter_LSB = (uint32)(Local_Counter & lsbitmask);
    /* [$GB_IVNA CYS-VMA3a102_271] [$GB_IVNA CYS-VMA3a102_272] */
    Local_Counter_MSB = Local_Counter & ~(lsbitmask);

    if (truncatedFreshnessValue <= Local_Counter_LSB) {
        SSC_WRITE_SECURE_RAM(Ssc_Rxc_TemporaryCounter[rx_message_index], Local_Counter_MSB + (lsbitmask + 1uLL) + truncatedFreshnessValue);
    } else {
        SSC_WRITE_SECURE_RAM(Ssc_Rxc_TemporaryCounter[rx_message_index], Local_Counter_MSB + truncatedFreshnessValue);
    }
     /* [$Satisfies $SDD_SSC 537] */
    return Ssc_Rxc_TemporaryCounter[rx_message_index];
}
#endif

/******************************************************************************/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* PRQA S 1532 3 */ //Here for modularity
/* PRQA S 1503 3*/ /* This function will be called by OS */
FUNC(uint64, SUM_SSC_CODE) Ssc_Rxc_create_fallback_counter(Ssc_message_index rx_message_index, uint64 truncatedFreshnessValue)
{
    /* [$Satisfies $SDD_SSC 542] */
    uint64 Local_Counter;
    uint32 Local_Counter_LSB;      /* [$GB_IVNA CYS-VMA3a102_252] */
    uint64 Local_Counter_MSB;      /* [$GB_IVNA CYS-VMA3a102_255] */
    Ssc_Rxc_MessageState_type const* state = &Ssc_Rxc_MessageState[rx_message_index];
    uint32 lsbitmask = (uint32) Ssc_LSB_BitMaskTable[state->FreshnessCounterLength];

    SSC_WRITE_SECURE_RAM(Ssc_Rxc_FallbackCounter[rx_message_index], 0ULL);

    /* Create counter based on ActiveCounter as fallback in case Tentative fails */
    if (state->Tentative_Valid != FALSE) {
        Local_Counter = Ssc_Rxc_ActiveCounter[rx_message_index];
        /* [$GB_IVNA CYS-VMA3a102_253] [$GB_IVNA CYS-VMA3a102_254] */
        Local_Counter_LSB = ((uint32)Local_Counter) & lsbitmask;
        /* [$GB_IVNA CYS-VMA3a102_271] [$GB_IVNA CYS-VMA3a102_272] */
        Local_Counter_MSB = Local_Counter & ~(uint64)(lsbitmask);

        if (truncatedFreshnessValue <= Local_Counter_LSB) {
            SSC_WRITE_SECURE_RAM(Ssc_Rxc_FallbackCounter[rx_message_index], Local_Counter_MSB + (lsbitmask + 1uLL) + truncatedFreshnessValue);
        } else {
            SSC_WRITE_SECURE_RAM(Ssc_Rxc_FallbackCounter[rx_message_index], Local_Counter_MSB + truncatedFreshnessValue);
        }
    }
    return Ssc_Rxc_FallbackCounter[rx_message_index];
}
#endif

/******************************************************************************
 * Function name : Ssc_Counter_CheckReceivedCounter
 * Description   : Checks if the received counter can be used as Temporary
 *                 Counter. The received counter is rejected if its value is
 *                 not greater than current Active Counter and the message has
 *                 been authenticated at least twice after startup.
 * Parameter in  : index - index of Rx Message data
 * Parameter in  : receivedCounter - counter value received
 * Parameter out : none
 * Return value  : TRUE if received counter is valid, FALSE otherwise
 *****************************************************************************/
/* PRQA S 1532 3 */ //Here for modularity
FUNC(boolean, SUM_SSC_CODE) Ssc_Counter_CheckReceivedCounter(Ssc_message_index index, uint64 receivedCounter)
{
    boolean valid = TRUE;
	/* Flag indicates the received counter valid after AW check */
	/* this flag when set to FALSE is to indicate ignore check for signal-based when both types of traffic existing */
	boolean AcceptanceWindowChk = FALSE;
    

	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_ENTER_CS_RXCOUNTERS();
    if (index < SSC_NUM_RX_SECURED_MESSAGES)
    {
		/* In case of receiving a RX service-based message, perform check whether having valid FV within Acceptance Window */
		if(Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
		{
			/* In case of receiving a RX service-based message, perform check whether having valid FV within Acceptance Window */
			if(Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->AcceptanceWindow_Support == TRUE)
			{
				if(E_OK == Ssc_isValidFV_WithinAcceptanceWindow(receivedCounter, index))
				{
					AcceptanceWindowChk = TRUE;
				}
				else
                {
                    Ssc_report_operational_failure(index, MAC_Active_Fail);
                }
			}
			else
			{
				AcceptanceWindowChk = TRUE;
			}
		}

		if (Ssc_Rxc_MessageState[index].MacVerifyPass >= SSC_MAC_VERIFY_PASS_THRESHOLD)
		{
			if(Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->AcceptanceWindow_Support == TRUE)
			{
				/*  For AW messages, only AcceptanceWindowChk matters */
				if(AcceptanceWindowChk == FALSE)
				{
					valid = FALSE;
				}
			}
			else
			{
				/*  For standard messages, only check counter value*/
				if(receivedCounter <= Ssc_Rxc_ActiveCounter[index])
				{
					valid = FALSE;
				}
			}
		}
    }
    /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_EXIT_CS_RXCOUNTERS();

    return valid;
}

/*******************************************************************************
  API
 *******************************************************************************/

/*
 * Must be called at initialization
 */
/******************************************************************************/
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(void, SUM_SSC_CODE) Ssc_Counter_Init(void)
{
    Ssc_message_index index;

    SSC_UNLOCK_RAM();
    /* [$Satisfies $SDD_SSC 539] */
    /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
    for (index = 0; index < SSC_NUM_RX_SECURED_MESSAGES; index++)
    {
        Ssc_Rxc_MessageState[index].MAC_Pass = 0u;
        Ssc_Rxc_MessageState[index].MAC_Fail = 0u;
        Ssc_Rxc_MessageState[index].HasSeenTentativeVerification = FALSE;
        Ssc_Rxc_MessageState[index].Tentative_Valid = FALSE;
        Ssc_Rxc_MessageState[index].PN_Resync = FALSE;
        Ssc_Rxc_MessageState[index].FreshnessCounterLength = Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->FcntLen;
        Ssc_Rxc_MessageState[index].MacVerifyPass = 0u;
        Ssc_Rxc_MessageState[index].authVerifyAttempts = DEFAULT_VALUE;
        /*[$Satisfies $SDD_SSC 552]*/
        Ssc_Rxc_TentativeCounter[index] = 0uLL;
    }
    SSC_LOCK_RAM();
}
#endif
/***********************************************************************************
 * Function name : Ssc_Counter_key_has_changed
 * Description   : Function called after a key has been successfully provisioned. It
 *                 resets all the Counters of the messages authenticated with the
 *                 updated Key Slot.
 * Parameter in  : keyslot - Number of the updated Key Slot.
 * Parameter out : none
 * Return value  : E_NOT_OK in case an NvM_WriteBlock request fails for any Counter,
 *                 E_OK otherwise
 ************************************************************************************/
/* PRQA S 3206 3*/  /* This function will be used in other functions */
/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Counter_key_has_changed(uint8 keyslot)
{
    Std_ReturnType ret = E_OK;

#if (SSC_NUM_RX_SECURED_MESSAGES > 0 || SSC_NUM_TX_SECURED_MESSAGES > 0)
    Ssc_message_index index;
	boolean anykeychanged = FALSE;
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
	boolean pduDisabled;
	Std_ReturnType retRTE_DisTxPdu;
#endif
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    uint8 i;
	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_ENTER_CS_RXCOUNTERS();
    /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
    for (index = 0; index < SSC_NUM_RX_SECURED_MESSAGES; index++)
    {
    	for(i=0; i<Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber; i++)
    	{
            /* Reset the Active Counter if the MACT entry is enabled AND the entry Key Slot has been updated. [$Satisfies $SDD_SSC 551] */
            if ((FALSE != Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[ i ].EntryEnabled())
                && (keyslot == Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[ i ].KeySlotNo))
            {
                SSC_UNLOCK_RAM();
                /* [$Satisfies $SDD_SSC 361] */
                Ssc_Rxc_ActiveCounter[index] = 0uLL;
				Ssc_Rxc_TentativeCounter[index] = 0uLL;
				Ssc_Rxc_TemporaryCounter[index] = 0uLL;

                /* Clear the flags related to the counters when a key is provisioned to ensure fresh status*/
                Ssc_Rxc_MessageState[index].MAC_Pass = 0u;
                Ssc_Rxc_MessageState[index].MAC_Fail = 0u;
                Ssc_Rxc_MessageState[index].HasSeenTentativeVerification = FALSE;
                Ssc_Rxc_MessageState[index].Tentative_Valid = FALSE;
                Ssc_Rxc_MessageState[index].MacVerifyPass = 0u;

                SSC_LOCK_RAM();

                /* Copy data to Ram Block. */
                Ssc_Main_RamWrite_ActiveCounter(index, Ssc_Rxc_ActiveCounter[index]);
                anykeychanged = TRUE;

                break;
            }
    	}
    }
	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_EXIT_CS_RXCOUNTERS();

#endif /* SSC_NUM_RX_SECURED_MESSAGES > 0 */

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    SSC_ENTER_CS_TXCOUNTERS();
    /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
    for (index = 0; index < SSC_NUM_TX_SECURED_MESSAGES; index++)
    {
        pduDisabled = TRUE;
        if(Ssc_TxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
        {
        	/* In case Service Protocol, disable Tx PDU is not applicable */
        	retRTE_DisTxPdu = RTE_E_OK;
        	pduDisabled = FALSE;
        }
        else
        {
        	retRTE_DisTxPdu = Ssc_TxMessage_Configuration[index].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
        }

        /* Reset the Authoritative Counter if the associated SSM_C_Disable_<PDU> is False
         * AND the entry Key Slot has been updated */
        if ((RTE_E_OK == retRTE_DisTxPdu)
            && (FALSE == pduDisabled)
            && (keyslot == Ssc_TxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[0].KeySlotNo))
        {
            SSC_UNLOCK_RAM();
            Ssc_Txc_AuthoritativeCounter[index] = 1uLL;
            SSC_LOCK_RAM();

            /* Copy data to Ram Block. */
            Ssc_Main_RamWrite_AuthoritativeCounter(index, Ssc_Txc_AuthoritativeCounter[index]);
            anykeychanged = TRUE;
        }
    }
    SSC_EXIT_CS_TXCOUNTERS(); /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
#endif /* SSC_NUM_TX_SECURED_MESSAGES > 0 */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0) || (SSC_NUM_TX_SECURED_MESSAGES > 0)
    if (anykeychanged)
    {
        if (E_PENDING != Ssc_Main_NvmWrite_Counters())
        {
            /* An NvM Write request failed. */
            ret = E_NOT_OK;
        }
    }
#endif

    return ret;
}
#if (SSC_PN_ACTIVE_COUNTER_RESYNC == STD_ON)
/*
 * Must be called when a PN becomes active and for every rx message associated with
 * that PN.
 */
/******************************************************************************/
FUNC(void, SUM_SSC_CODE) Ssc_Rxc_PN_active_counter_resync(Ssc_message_index rx_message_index)
{
# if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    if (rx_message_index < SSC_NUM_RX_SECURED_MESSAGES)
    {
        SSC_WRITE_SECURE_RAM(Ssc_Rxc_MessageState[rx_message_index].PN_Resync, TRUE);
    }
# endif
}
#endif

/*
 * Must be called when a CounterSync message arrives
 */
/******************************************************************************/

/* PRQA S 1532 3*/ /* This function will be called by the runnable that processes the received message */
/* PRQA S 1503 3*/ /* This function will be called by the runnable that processes the received message */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* [$Satisfies $SDD_SSC 018] */
FUNC(void, SUM_SSC_CODE) Ssc_Rxc_counter_sync(Ssc_message_index rx_message_index, uint64 value)
{
    Ssc_Rxc_MessageState_type *state = &Ssc_Rxc_MessageState[rx_message_index];
    SSC_ENTER_CS_RXCOUNTERS(); 	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
 #if (SSC_PN_ACTIVE_COUNTER_RESYNC == STD_OFF)
    if (FALSE == state->HasSeenTentativeVerification)
 #else
    if ((FALSE == state->HasSeenTentativeVerification)
        || (FALSE != state->PN_Resync))
 #endif
    {
        if ((value < Ssc_Rxc_ActiveCounter[rx_message_index])
            || (value >= (Ssc_Rxc_ActiveCounter[rx_message_index] + (1ULL << state->FreshnessCounterLength)))) /* [$Satisfies $SDD_SSC 543]*/
        {
            SSC_UNLOCK_RAM();
            Ssc_Rxc_TentativeCounter[rx_message_index] = value;
            /* [$Satisfies $SDD_SSC 540] */
            state->MAC_Pass = 0u;
            state->MAC_Fail = 0u;
            state->Tentative_Valid = TRUE;
            state->PN_Resync = FALSE;
            SSC_LOCK_RAM();
        }
        else
        {
            /* Discard the received counter value. Nothing to do here. */
        }
    }
    else if (FALSE != state->Tentative_Valid)
    {
        /* [$Satisfies $SDD_SSC 550] */
        if (value > Ssc_Rxc_TentativeCounter[rx_message_index])
        {
            SSC_UNLOCK_RAM();
            Ssc_Rxc_TentativeCounter[rx_message_index] = value;
            state->MAC_Pass = 0u;
            state->MAC_Fail = 0u;
            SSC_LOCK_RAM();
        }
        else
        {
            /*Counter Sync Message is not accepted by the receiver due to its value being less than or equal to the Active Counter */
            /* [$GB_IVNA CYS-VMA3a102_172] (inferred from table in 5.5) */
            Ssc_report_operational_failure(rx_message_index, Low_Counter_Sync);
        }
    }
    else
    {
        if (value >= (Ssc_Rxc_ActiveCounter[rx_message_index] + (1ULL << (state->FreshnessCounterLength - 1u) ))) /* [$Satisfies $SDD_SSC 543]*/
        {
            SSC_UNLOCK_RAM();
            Ssc_Rxc_TentativeCounter[rx_message_index] = value;
            /* [$Satisfies $SDD_SSC 540]*/
            state->MAC_Pass = 0u;
            state->MAC_Fail = 0u;
            state->Tentative_Valid = TRUE;
            SSC_LOCK_RAM();
        }
        else if (value <= Ssc_Rxc_ActiveCounter[rx_message_index])
        {
            /* Counter Sync Message is not accepted by the receiver due to its value being less than or equal to the Active Counter */
            /* [$GB_IVNA CYS-VMA3a102_172] */
            Ssc_report_operational_failure(rx_message_index, Low_Counter_Sync);
        }
        else
        {
            /* Discard the received counter value. Nothing to do here. */
        }
    }
    SSC_EXIT_CS_RXCOUNTERS(); 	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
}
#endif /* SSC_NUM_RX_SECURED_MESSAGES */


FUNC(uint64, SUM_SSC_CODE) Ssc_Counter_GetAuthCounter(Ssc_message_index tx_message_index)
{
    uint64 ret = 0;
	/* PRQA S 3469 5*/ /*Function-like macro defined by the RTE*/
    if (tx_message_index < SSC_NUM_TX_SECURED_MESSAGES)
    {
        SSC_ENTER_CS_TXCOUNTERS();
        ret = Ssc_Txc_AuthoritativeCounter[tx_message_index];
        SSC_EXIT_CS_TXCOUNTERS();
    }
    return (ret);
}

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(uint64, SUM_SSC_CODE) Ssc_Counter_increment_authoritative_counter(Ssc_message_index tx_message_index)
{
    uint64 counter = 0;
    SSC_ENTER_CS_TXCOUNTERS(); /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    if (tx_message_index < SSC_NUM_TX_SECURED_MESSAGES)
    {
        if (Ssc_Txc_AuthoritativeCounter[tx_message_index] < SSC_MAXIMUM_TX_COUNTER_VALUE)
        {
            SSC_UNLOCK_RAM();
            Ssc_Txc_AuthoritativeCounter[tx_message_index]++;
            SSC_LOCK_RAM();
            /* Send the incremented counter value back */
            counter = Ssc_Txc_AuthoritativeCounter[tx_message_index];
        }
        else
        {
            Ssc_Internal_ErrorHook(ERR_SSC_AUTHORITATIVE_COUNTER_MAX_REACHED, tx_message_index);
            counter = SSC_MAXIMUM_TX_COUNTER_VALUE;
        }
    }
    SSC_EXIT_CS_TXCOUNTERS(); /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    return (counter);
}
#endif

/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(boolean, SUM_SSC_CODE) Ssc_Counter_GetAuthCounter_Validity(Ssc_message_index tx_message_index)
{
    boolean valid = TRUE;

    SSC_ENTER_CS_TXCOUNTERS(); /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    if (tx_message_index < SSC_NUM_TX_SECURED_MESSAGES)
    {
        if (Ssc_Txc_AuthoritativeCounter[tx_message_index] >= SSC_MAXIMUM_TX_COUNTER_VALUE)
        {
            valid = FALSE;
        }
    }
    SSC_EXIT_CS_TXCOUNTERS(); /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    return (valid);
}

/* This must be called during init to set the Active counter */

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(void, SUM_SSC_CODE) Ssc_Counter_SetActiveCounterFromNVM(Ssc_message_index index, uint64 counter)
{
    /* Critical section is not required here, as this is only called during init. */
    if (index < SSC_NUM_RX_SECURED_MESSAGES)
    {
        SSC_WRITE_SECURE_RAM(Ssc_Rxc_ActiveCounter[index], counter);
    }
}
#endif

/* This must be called during init to set the Auth counter */

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(void, SUM_SSC_CODE) Ssc_Counter_SetAuthCounterFromNVM(Ssc_message_index index, uint64 counter)
{
    /* Critical section is not required here, as this is only called during init. */
    if (index < SSC_NUM_TX_SECURED_MESSAGES)
    {
        SSC_WRITE_SECURE_RAM(Ssc_Txc_AuthoritativeCounter[index], counter);
    }
}
#endif


/*************************************************************************************************
* Function:   Ssc_Initialize_acceptance_window_mask
* Desc:       Function to Initialize acceptance window mask based window size.
*************************************************************************************************/
/* PRQA S 1532 3 */ //Here for modularity
/* [$Satisfies $SDD_SSC 562] */
FUNC(void, SUM_SSC_CODE)Ssc_Initialize_acceptance_window_mask(void)
{
    Ssc_Initialize_RxFvid_windowMaskIndex(10,0);
}
/*************************************************************************************************
* Function:   Ssc_UpdateAcceptanceWindow
* Desc:       Function to updated accept window if new fresh value is gretaer than previous high val
*************************************************************************************************/
/* PRQA S 1532 3 */ //Here for modularity // will be called by mac verification runnable
/* [$Satisfies $SDD_SSC 570] [$Satisfies $SDD_SSC 571] [$Satisfies $SDD_SSC 573] */
FUNC(void, SUM_SSC_CODE) Ssc_UpdateAcceptanceWindow(uint32 Fvid_Index)
{
	boolean entry_found = FALSE;
	uint8 i;
    uint32 OldHighFVIdx;
	uint32 shift_amount;
	uint32 RecordHighestFV_index;
	uint32 MsgIdx;
	uint64 NewFreshVal;

	NewFreshVal = Ssc_Rxc_TemporaryCounter[Fvid_Index];

	/* Find valid FVID of received service-based message and its index in list of record Highest FV seen */
    /* PRQA S 2877 3 */ /* Depend on number of RX Secured service-based message configuration */
    for(i = 0; (i < SSC_NUM_RX_SECURED_MESSAGES_SERVICEBASED)&&(entry_found == FALSE) ; i++)
    {
        entry_found = (Ssc_RxServiceMsg_RecordHighestFVSeen_Config[i].SecOC_FreshnessValueId == \
					Ssc_RxMessage_Configuration[Fvid_Index].Ssc_MACTEntry->AuthenticationId) ? TRUE : FALSE;
    }

    if(entry_found)
    {
	    /* Extract the index of valid found FVID in list of record Highest FV seen */
        /* PRQA S 3387 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
        /* PRQA S 3440 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
        RecordHighestFV_index = --i;

        /* Handle first successful MAC verification after startup.
         * The received FV shall become the Active Counter (HighestFVSeen). */
        if(Ssc_Rxc_MessageState[Fvid_Index].MacVerifyPass == 0U)
        {
            /* The received message's FV becomes the Active Counter */
            Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen = NewFreshVal;
        }
		else if(NewFreshVal != Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen)
		{
			/* PRQA S 4391 10 *//* casted to wider type to have bit masking of acceptance window */
			/*  The received FV is greater than highest FV seen (Active Counter) */
			if( NewFreshVal > Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen)
			{
				shift_amount = (uint32)(NewFreshVal - Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen);
				/*update window mask(AcceptWindowList)*/
				Ssc_LeftShift_AcceptWindowList(shift_amount,RecordHighestFV_index);

				/* Determine the index of the previous highest FV within the acceptance window */
				OldHighFVIdx = (uint32)((NewFreshVal - Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen) - 1U);
				/* If previous highest FV is still inside acceptance window after shift, set corresponding bit to 1 */
				if (OldHighFVIdx < Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].SecOC_RxAcceptanceWindow)
				{
					Ssc_set_accept_window_mask(RecordHighestFV_index,OldHighFVIdx);
				}

				/*  Received FV is greater than HighestFVSeen, new HighestFVSeen assigned (becomes the Active Counter) */
				Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen = NewFreshVal;

				/* FV > HighestFV: HighestFVSeen is updated to match Temporary, so in Ssc_Rxc_VerifiedOnActive:
				 * Temporary == HighestFVSeen, thus Temporary counter SHALL become Active counter */
			}
			/* The received FV falls under Category (A) in the Acceptance Window */
			else if(NewFreshVal >= \
					(Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen - \
						Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].SecOC_RxAcceptanceWindow))
			{
				/*  MAC verification successful, mark FV in Acceptance Window as Category (B).
				 * Note: Active Counter (HighestFVSeen) shall NOT be changed for messages within acceptance window.
				 * In Ssc_Rxc_VerifiedOnActive: Temporary < HighestFVSeen, thus Temporary SHALL NOT become Active counter */
				MsgIdx = (uint32)((Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen - NewFreshVal) - 1U);
				Ssc_set_accept_window_mask(RecordHighestFV_index,MsgIdx);
			}
			else
			{
				/*do nothing*/
			}
		}
		else
		{
			 /*do nothing*/
		}

    }
}
/*
*************************************************************************************************
* Function:   Ssc_isValidFV_WithinAcceptanceWindow
* Desc:       Function to check whether a valid FV received during handling Acceptance Window
[$Satisfies $SDD_SSC 560] [$Satisfies $SDD_SSC 561] [$Satisfies $SDD_SSC 562]
[$Satisfies $SDD_SSC 570] [$Satisfies $SDD_SSC 571] [$Satisfies $SDD_SSC 573][$Satisfies $SDD_SSC 611]
*************************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_isValidFV_WithinAcceptanceWindow(uint64 freshnessValue64, Ssc_message_index RxMsg_index)
{
    uint32 i;
    uint32 RecordHighestFV_index;
    boolean entry_found = FALSE;

    Std_ReturnType result = E_NOT_OK;

    /* Find valid FVID of received service-based message and its index in list of record Highest FV seen */
    /* PRQA S 2877 3 */ /* Depend on number of RX Secured service-based message configuration */
    for(i = 0; (i < SSC_NUM_RX_SECURED_MESSAGES_SERVICEBASED)&&(entry_found == FALSE) ; i++)
    {
        entry_found = (Ssc_RxServiceMsg_RecordHighestFVSeen_Config[i].SecOC_FreshnessValueId == Ssc_RxMessage_Configuration[RxMsg_index].Ssc_MACTEntry->AuthenticationId) ? TRUE : FALSE;
    }

    if(entry_found)
    {
        /* Extract the index of valid found FVID in list of record Highest FV seen */
        /* PRQA S 3387 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
        /* PRQA S 3440 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
        RecordHighestFV_index = --i;

        /* When no successful MAC verifications have occurred following startup,
         * accept any FV for MAC verification regardless of its numerical value */
        if(Ssc_Rxc_MessageState[RxMsg_index].MacVerifyPass == 0U)
        {
            /* Accept the message for MAC verification - upon success, the received FV will become the Active Counter */
            result = E_OK;
        }
		else if(freshnessValue64 == Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen)
		{
			/* Skip processing if FV is equal to HighestFV */
			result = E_NOT_OK;
		}
		/* the recieved FV is greater than highest FV seen */
		else if(freshnessValue64 > Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen)
		{
			/*  Accept the msg and check for Mac Verification Status.
			 * If MAC passes, the received FV shall become the Active Counter */
			result = E_OK;

		}
		/* The received FV falls under AW */
		else if(freshnessValue64 >= \
				(Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].HighestFVSeen - \
				Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RecordHighestFV_index].SecOC_RxAcceptanceWindow))
		{
             /*  Check if this FV in the Acceptance Window has been accepted already.
             * If not (Category A), proceed with MAC verification. Upon success, it becomes Category B.
             * Note: Active Counter shall not be changed for messages within the acceptance window. */
			result = Ssc_check_IsMsgAcceptedAlready(freshnessValue64,RecordHighestFV_index);
		}
		else
		{
			/* Received FV is less than the lowest FV in the Acceptance Window,
			* data shall be marked as invalidated and send MAC_Active_Fail to ECU Operational Monitor */
			result = E_NOT_OK;
		}
    }
    return result;
}

/*************************************************************************************************
* Function:   Ssc_check_accept_window_mask
* Desc:       Function to Check if the bit at idx is 0
*************************************************************************************************/
/* [$Satisfies $SDD_SSC 572] *//* [$Satisfies $SDD_SSC 572] */
static FUNC(boolean, SUM_SSC_CODE) Ssc_check_accept_window_mask(uint32 RxMsgBitChk_index,uint32 RxMsg_index)
{
	boolean result = FALSE;
	uint8 array_idx;
	uint8 bit_idx;

	array_idx = (uint8)(RxMsgBitChk_index / 64U);
	bit_idx = (uint8)(RxMsgBitChk_index % 64U);
	/* PRQA S 1891 8 */ /* converted to wider type for bit masking of acceptance window*/
	if ((Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RxMsg_index].SecOC_RxAcceptanceWindowMaskVal[array_idx] & (1U << (uint64)bit_idx)) == 0U)
	{
		result = TRUE;
	}
	return result;
}

/*************************************************************************************************
* Function:   Ssc_set_accept_window_mask
* Desc:       Function to Set the bit at idx to 1
*************************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_set_accept_window_mask(uint32 RxMsg_index,uint32 AW_MsgBitset)
{
	/* PRQA S 1891 4 */ /* converted to wider type for bit masking of acceptance window*/
	Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RxMsg_index].SecOC_RxAcceptanceWindowMaskVal[AW_MsgBitset / 64U] |=
			(1U << (AW_MsgBitset % 64U));
}
/*************************************************************************************************
* Function:   Ssc_Initialize_RxFvid_windowMaskIndex
* Desc:       Function to Initialize acceptance window mask based window size.
*************************************************************************************************/
static FUNC(void, SUM_SSC_CODE)Ssc_Initialize_RxFvid_windowMaskIndex(uint8 WindowSize, uint8 Rx_Index)
{

	/* PRQA S 2995 6 */ //WindowSize value depends on configuration
	/* PRQA S 2991 5 */ //WindowSize value depends on configuration
	/* PRQA S 4491 6 */ //bit wise operation for acceptance window mask val
	/* PRQA S 2996 10 */ //WindowSize value depends on configuration
	/* PRQA S 2998 10 */ //WindowSize value depends on configuration
    if (WindowSize <= MAX_ACCEPTANCE_WINDOW_SIZE)
	{
		/* PRQA S 4499 15 */ //converted to init acceptance window mask val(bit wise operation )
		/* PRQA S 4491 6 */ //converted to init acceptance window mask val(bit wise operation )
        /* Set first window_size bits to 1*/
        Ssc_RxServiceMsg_RecordHighestFVSeen_Config[Rx_Index].SecOC_RxAcceptanceWindowMaskVal[0U] = \
				(WindowSize == MAX_ACCEPTANCE_WINDOW_SIZE) ? ~0U : ((1U << WindowSize) - 1U);
        Ssc_RxServiceMsg_RecordHighestFVSeen_Config[Rx_Index].SecOC_RxAcceptanceWindowMaskVal[1U] = 0U;
    }
	else
	{
        /* Set first 64 bits to 1*/
		/* PRQA S 4491 6 */ //converted to init acceptance window mask val(bit wise operation )
		/* PRQA S 2880 4 */ //window_size value depends on configuration
        Ssc_RxServiceMsg_RecordHighestFVSeen_Config[Rx_Index].SecOC_RxAcceptanceWindowMaskVal[0U] = ~0U;
        /* Set remaining bits in the second element*/
        Ssc_RxServiceMsg_RecordHighestFVSeen_Config[Rx_Index].SecOC_RxAcceptanceWindowMaskVal[1U] = \
											(1U << (WindowSize - MAX_ACCEPTANCE_WINDOW_SIZE)) - 1U;
    }
}
/*************************************************************************************************
* Function:   Ssc_LeftShift_AcceptWindowList
* Desc:       Function to update window mask(AcceptWindowList) based on mac verification.
*************************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_LeftShift_AcceptWindowList(uint32 shift_val,uint32 HighestFV_index)
{

	uint32 actual_shift;
	uint64 WindowMaskValmask;
	/*if shift value is out of range than window size then AcceptanceWindowMaskVal should be zero*/
	if (shift_val >= Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindow)
	{
		/* Reset the acceptance window mask to zero*/
		Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[0U] = 0U;
		Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[1U] = 0U;
	}
	else
	{
		/*update mask value zero'th index */
		if (shift_val < 64U)
		{
			Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[0U] <<= (uint64)shift_val;
		}
		else
		{
			/*update mask value zero'th and 1st index of AW mask array*/
			actual_shift = shift_val - 64U;

			Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[1U] = \
			Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[0U] >> (64U - actual_shift);

			Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[0U] = 0U;
		}
	}
	/* PRQA S 4491 12 */ //converted to have bit wise operation
	/* Mask to retain only the valid bits within the acceptance window size */
	if (Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindow <= 64U)
	{
		WindowMaskValmask = (1U << Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindow) - 1U;
		Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[0U] &= WindowMaskValmask;
	}
	else
	{
		WindowMaskValmask = (1U << (Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindow - 64U)) - 1U;
		Ssc_RxServiceMsg_RecordHighestFVSeen_Config[HighestFV_index].SecOC_RxAcceptanceWindowMaskVal[1U] &= WindowMaskValmask;
	}
}

/*************************************************************************************************
* Function:   Ssc_check_IsMsgAcceptedAlready
* Desc:       Function to check is message was already accepted or not.
*************************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_check_IsMsgAcceptedAlready(uint64 FreshnessVal,uint32 RxMsgIndx)
{
	uint32 MsgIdx;
	Std_ReturnType result;
	/* Calculate MsgIdx */
	MsgIdx = (uint32)((Ssc_RxServiceMsg_RecordHighestFVSeen_Config[RxMsgIndx].HighestFVSeen - FreshnessVal) - 1U);

	if(Ssc_check_accept_window_mask(MsgIdx,RxMsgIndx) == TRUE)
	{
		/* Accept the msg and check for Mac Verification Status*/
		result = E_OK;
	}
	else
	{
		/* FV falls under Category B (already received and accepted),
		 * data shall be marked as invalidated and send MAC_Active_Fail to ECU Operational Monitor */
		result = E_NOT_OK;
	}
	return result;
}


