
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
 * Description : File for handling anti-replay counters
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

/*
 ******************************************************************************
 * Includes
 ******************************************************************************
 */
#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Counters.h"
#include "Sum_Ssc_Utilities.h"


/*******************************************************************************
  Data
 *******************************************************************************/


/*******************************************************************************
  API
 *******************************************************************************/

/*
 ******************************************************************************
 * Functions
 ******************************************************************************
 */

/*
*************************************************************************************************
* Function:   Ssc_getTruncatedFreshnessValueLength
* Desc:       A getter function for Truncated Freshness Value Length's value
*************************************************************************************************/
static FUNC(uint8, SUM_SSC_CODE) Ssc_getTruncatedFreshnessValueLength(Ssc_message_index i);


static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_HandleTruncatedRxFreshness(Ssc_message_index i,
																		 const SecOC_FreshnessArrayType *truncatedFreshnessValue,
																		 uint32 truncatedFreshnessValueLength,
																		 uint16 authVerifyAttempts,
																		 SecOC_FreshnessArrayType *freshnessValue,
																		 uint32 *freshnessValueLength);

/* Ssc_alert_verified has a different implementation in async mode. in Ssc_BulkMacVerify.c */
/*
******************************************************************************
* Function:   Ssc_alert_verified
* Desc:       Callback when the related message has been verified.
******************************************************************************
*/
/* PRQA S 1503 3 */ /* This function only a wrapped function and is used by integrators */
/* PRQA S 1532 3 */ //Here for modularity
FUNC(void, SUM_SSC_CODE) Ssc_alert_verified(Ssc_message_index rx_message_index)
{
	uint32 i;

	if (rx_message_index < SSC_NUM_RX_SECURED_MESSAGES)
	{
		/* [$Satisfies $SDD_SSC 420]*/
#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
		if(Ssc_CheckPNsDTCAllowed(rx_message_index) == TRUE )
		{
			for(i=0u; i<Ssc_RxMessage_Configuration[rx_message_index].SubConfigCollection.numberOfSubConfigs; i++)
			{
				/* [$Satisfies $SDD_SSC 551] */
				if(TRUE == Ssc_RxMessage_Configuration[rx_message_index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[i].EntryEnabled())
				{
					Ssc_RxMessage_Configuration[rx_message_index].SubConfigCollection.subConfigs[i].Ssc_RteSendEKeySlotVerify_fp(FALSE);
					break;
				}
			}
		}
		else
		{
			/*Do Nothing*/
		}
#endif
	}
	else
	{
		/* There is a sequence error, we need to invoked internal error notification */
		Ssc_Internal_ErrorHook(ERR_SSC_INDEX_ERROR, 0);
	}
}

/*
******************************************************************************
* Function:   Ssc_alert_not_verified
* Desc:       Callback when the related message has not been verified.
******************************************************************************
*/
/* PRQA S 1532 3 */ //Here for modularity
FUNC(void, SUM_SSC_CODE) Ssc_alert_not_verified(Ssc_message_index rx_message_index)
{
	uint8 i;
    if (rx_message_index < SSC_NUM_RX_SECURED_MESSAGES)
    {
        /* [$Satisfies $SDD_SSC 420]*/
#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
        if(Ssc_CheckPNsDTCAllowed(rx_message_index) == TRUE )
        {
          /* [$Satisfies $SDD_SSC 551] */
        	for(i=0; i<Ssc_RxMessage_Configuration[rx_message_index].SubConfigCollection.numberOfSubConfigs; i++)
        	{
        		if(TRUE == Ssc_RxMessage_Configuration[rx_message_index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[i].EntryEnabled())
        		{
        			Ssc_RxMessage_Configuration[rx_message_index].SubConfigCollection.subConfigs[i].Ssc_RteSendEKeySlotVerify_fp(TRUE);
        			break;
        		}
			 }
        }
        else
        {
            /*Do Nothing*/
        }
#endif
    }
}

/*
******************************************************************************
* Function:   Ssc_report_operational_failure
* Desc:       Callback when the related message has a counter error.
******************************************************************************
*/
/* PRQA S 1532 15 */ //Here for modularity
FUNC(void, SUM_SSC_CODE) Ssc_report_operational_failure(Ssc_message_index rx_message_index, Ssc_Operational_Error err)
{

    if (rx_message_index < SSC_NUM_RX_SECURED_MESSAGES)
    {
    	/*Notification from SUM_SSC to SUM_SOH of MAC failures */
        /* The error codes defined in rxcore match the GM specification, so no additional translation is required. */
        /* [$Satisfies $SDD_SSC 445] */
        Ssc_RxMessage_Configuration[rx_message_index].Ssc_FPRteWriteESOH(err);
    }
}

/*
******************************************************************************
* Function:   Ssc_update_verification_status
* Desc:       Function for checking the verification status provided by SecOC
*             and propagated to ERRH and SOH accordingly.
******************************************************************************
*/
/* PRQA S 1532 80 */ //Here for modularity
FUNC(void, SUM_SSC_CODE) Ssc_update_verification_status(Ssc_message_index rx_message_index, SecOC_VerificationResultType verification_status)
{
  switch(verification_status)
  {
    /*Mac Verification Successfull*/
    case SECOC_VERIFICATIONSUCCESS:
    {
        if(Ssc_RxMessage_Configuration[rx_message_index].Ssc_MACTEntry->AcceptanceWindow_Support == TRUE)
        {
          /*after Successfull verification for UpdateAcceptanceWindow */
          Ssc_UpdateAcceptanceWindow(rx_message_index);
        }
        else
        {
            /*do nothing*/
            /* For signal-based messages: No additional processing needed */
        }
        if(Ssc_Rxc_GetMessageState(rx_message_index).authVerifyAttempts == SECOND_ATTEMPT){
          /*Successfull verification for authVerifyAttempts == 1. So, it was the second attempts for this instance of this PDU. */
          Ssc_Rxc_VerifiedOnFallback(rx_message_index);
        }else{
          /*Successfull verification for authVerifyAttempts == 0. So, it was the first attempts for this instance of this PDU */
          Ssc_Rxc_Verified(rx_message_index);
        }
        break;
    }
    /* Mac Verification Failed - verify attempt counter has reached the configuration value SecOCAuthenticationVerifyAttempts or
    the verification of the authenticator has returned a non-recoverable error */
    case SECOC_FRESHNESSFAILURE:                /* The return value of Runnable_SSC_SecOC_GetRxFreshness is E_NOT_OK */
    case SECOC_AUTHENTICATIONBUILDFAILURE:      /* Verification not successful because of wrong build authentication codes */
    case SECOC_VERIFICATIONFAILURE:             /* Verification failed */
    case SECOC_VERIFICATIONFAILURE_OVERWRITTEN: /* Verification failed, but the I-PDU was passed on to the upper layer due to the override status for this PDU */
    {
      if (FALSE != Ssc_Rxc_GetMessageState(rx_message_index).Tentative_Valid) /* [$GB_IVNA CYS-VMA3a102_88] */
	  {
        if(Ssc_Rxc_GetMessageState(rx_message_index).authVerifyAttempts == SECOND_ATTEMPT){
          Ssc_Rxc_FailedOnFallback(rx_message_index);
        }else{
          /*Failed on the first check of the Tentative. Do nothing. The flag (mac_fail) will be uploaded later.*/
        }
      }else{
        Ssc_Rxc_Failed(rx_message_index);
      }
      break;
    }

    case SECOC_NO_VERIFICATION:
    {
      /*Mac Verification bypassed*/
      break;
    }
    default:
    {
      /*All relevant cases covered in the switch statement. Not further actions needed*/
      break;
    }
  }

}


/*
******************************************************************************
* Function:   Ssc_GetRxFreshness
* Desc:       Function for getting the freshness counter to be provided to
*             SecOC for the MacVerification of the associated entry.
******************************************************************************
*/
/* PRQA S 1532 100 */ //Here for modularity
/* PRQA S 3673 10*//*Using prototypes defined by the RTE*/
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetRxFreshness(Ssc_message_index i,
                                               		  const SecOC_FreshnessArrayType *truncatedFreshnessValue,
                                               		  uint32 truncatedFreshnessValueLength,
                                               	 	  uint16 authVerifyAttempts,
                                               	      SecOC_FreshnessArrayType *freshnessValue,
                                               		  uint32 *freshnessValueLength)
{
  Std_ReturnType ret = E_OK;
  uint64 freshnessValue64;
  uint64 fullFV_value;
  uint8 j;

  /* Not-truncated freshness value. */
  if(truncatedFreshnessValueLength == *freshnessValueLength)
  {
	/* Create the counter: (*truncatedFreshnessValue)[] in big endian, so MSB is (*truncatedFreshnessValue)[0]. */
	fullFV_value  =   ((uint64) (*truncatedFreshnessValue)[7]);
	fullFV_value |=  (((uint64) (*truncatedFreshnessValue)[6]) << 8u);
	fullFV_value |=  (((uint64) (*truncatedFreshnessValue)[5]) << 16u);
	fullFV_value |=  (((uint64) (*truncatedFreshnessValue)[4]) << 24u);
	fullFV_value |=  (((uint64) (*truncatedFreshnessValue)[3]) << 32u);
	fullFV_value |=  (((uint64) (*truncatedFreshnessValue)[2]) << 40u);
	fullFV_value |=  (((uint64) (*truncatedFreshnessValue)[1]) << 48u);
	fullFV_value |=  (((uint64) (*truncatedFreshnessValue)[0]) << 56u);

    /* Check validity of received counter */
    if (FALSE == Ssc_Counter_CheckReceivedCounter(i, fullFV_value))
    {
        /* Received counter not valid. Discard received message and notify failure
         * By retorning E_NOT_OK, SecOC will discard the message and abort the MAC Verification with the SECOC_FRESHNESSFAILURE
         * that will be notified back to SSC through the VerificationStatusService port interface*/
        ret = E_NOT_OK;
    }
    else
    {
       /* [$Satisfies $SDD_SSC 537]  [$Satisfies $SDD_SSC 538]*/
      freshnessValue64 = Ssc_Rxc_create_temporary_counter(i, fullFV_value);
      for(j = 0; j < 8u; j++)
      {
        (*freshnessValue)[j] = ((uint8) ((freshnessValue64 >> (8u*(7u - j))) & 0xFFu));
      }
      *freshnessValueLength = 64u;
    }
  }
  else
  {
    ret = Ssc_HandleTruncatedRxFreshness(i, truncatedFreshnessValue, truncatedFreshnessValueLength,
                                          authVerifyAttempts, freshnessValue, freshnessValueLength);
  }
  return ret;
}

/*
******************************************************************************
* Function:   Ssc_HandleTruncatedRxFreshness
* Desc:       Helper function to process truncated freshness value for Rx.
*             This function handles the truncated freshness value case by
*             calculating the full counter value and managing authentication
*             verify attempts.
* @param[in]  i - Message index for the Rx message
* @param[in]  truncatedFreshnessValue - Pointer to truncated freshness value array
* @param[in]  truncatedFreshnessValueLength - Length of truncated freshness value in bits
* @param[in]  authVerifyAttempts - Authentication verification attempt counter (0: first, 1: second)
* @param[out] freshnessValue - Pointer to output freshness value array (8 bytes)
* @param[out] freshnessValueLength - Pointer to output freshness value length (always 64 bits)
* @retval     E_OK - Freshness value processed successfully
* @retval     E_NOT_OK - Invalid authVerifyAttempts value (>1)
******************************************************************************
*/
/* PRQA S 3673 10*//*Using prototypes defined by the RTE */
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_HandleTruncatedRxFreshness(Ssc_message_index i,
																		 const SecOC_FreshnessArrayType *truncatedFreshnessValue,
																		 uint32 truncatedFreshnessValueLength,
																		 uint16 authVerifyAttempts,
																		 SecOC_FreshnessArrayType *freshnessValue,
																		 uint32 *freshnessValueLength)
	{
	Std_ReturnType ret = E_NOT_OK;
	uint64 truncatedFV_value = 0;
	uint64 freshnessValue64;
	uint8 j;
	uint32 truncFVlen_inBytes;
	uint64 activeCounter = Ssc_Counter_GetActiveCounter(i);
	boolean hasSeenTentativeVerification;

	/* Calculate the number of full bytes of truncatedFreshnessValue */
	truncFVlen_inBytes = (truncatedFreshnessValueLength + 7u) / 8u;

	/* Copy the full bytes from truncatedFreshnessValue into truncatedFV_value, note that truncatedFV_value is initialized as 0, so no need padding*/
	for (j = 0; (j < truncFVlen_inBytes) && (j < 8u); j++)\
	{
		truncatedFV_value |= ((uint64)(*truncatedFreshnessValue)[j]) << ( 8u * (truncFVlen_inBytes - 1u - j) );
	}

	if( authVerifyAttempts > SECOND_ATTEMPT )
	{
		/*The configuration parameter regarding the SecOCAuthenticationVerifyAttempts is at maximum 2. So, 0 is first try, 1 is second try and other value must be discarded*/
		Ssc_Rxc_SetMessageStateauthVerifyAttempts(i, DEFAULT_VALUE);
	}
	else
	{
		/*store value of authVerifyAttempts in order to understand  which kind of verification we refer to in Ssc_update_verification_status*/
		Ssc_Rxc_SetMessageStateauthVerifyAttempts(i, (uint8)authVerifyAttempts);

		if(authVerifyAttempts == FIRST_ATTEMPT)
		{
			freshnessValue64 = Ssc_Rxc_create_temporary_counter(i, truncatedFV_value);
		}
		else
		{
			/* Output written in Ssc_Rxc_FallbackCounter[] instead of Ssc_Rxc_TemporaryCounter[].
			   This case occurs when the attempt before was a failure with the Tentative*/
			/* [$Satisfies $SDD_SSC 547] */
			freshnessValue64 = Ssc_Rxc_create_fallback_counter(i, truncatedFV_value);
		}

		/* FALSE until first successful MAC verification after startup;
		   while FALSE, accept any counter value regardless of active counter */
		hasSeenTentativeVerification = Ssc_Rxc_GetMessageState(i).HasSeenTentativeVerification;

		if((freshnessValue64 > activeCounter) || (FALSE == hasSeenTentativeVerification))
		{
			/* From uint64 to uint8[8] */
			for(j = 0; j < 8u; j++)
			{
				(*freshnessValue)[j] = ((uint8) ((freshnessValue64 >> (8u*(7u - j))) & 0xFFu));
			}

			*freshnessValueLength = 64u;
			ret = E_OK;
		}
	}

	return ret;
}

/*
******************************************************************************
* Function:   Ssc_GetTxFreshness
* Desc:       Function for getting the freshness counter to be provided to
*             SecOC for the MacGeneration of the associated entry.
* @retval     E_OK                Freshness value retrieved successfully, and counter is not maximum.
* @retval     E_NOT_OK            If counter is at maximum.
******************************************************************************
*/
/* PRQA S 1532 1 */ //Here for modularity
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetTxFreshness(Ssc_message_index i,
                                               SecOC_FreshnessArrayType *freshnessValue,
                                               uint32 *freshnessValueLength)
{
  uint8 j;
  uint64 counter;

   /*Get the authoritative counter. That means, the previous Tx was confirmed and the counter has been incremented */
   counter = Ssc_Counter_GetAuthCounter(i);

   /*Store counter in Big endian format */
   for (j = 0u; j < 8u ; j++)
   {
      (*freshnessValue)[j] = (uint8)((counter >> (8u*(7u-j))) & 0xFFu);
   }

   *freshnessValueLength = 64u;

  // Return E_NOT_OK if counter is maximum, otherwise return E_OK
  return (counter == SSC_MAXIMUM_TX_COUNTER_VALUE) ? E_NOT_OK:E_OK;
}

/*
******************************************************************************
* Function:   Ssc_SecOCSetDefaultAuthInfo
* Desc:       Function for Set the default values for all the 64-bit
              authoritative counters at startup.
******************************************************************************
*/
/* PRQA S 1532 1 */ //This function will be called from the SSC_Main_Init()
FUNC(void, SUM_SSC_CODE) Ssc_SecOCSetDefaultAuthInfo(void)
{
  uint8 msg_index ;
  uint8 FreshnessValue_ID[5];
  for(msg_index = 0 ; msg_index < SSC_NUM_TX_SECURED_MESSAGES; msg_index++)
  {
    if(Ssc_TxMessage_Configuration[msg_index].Ssc_MACTEntry->FcntLen == (uint8)64)
    {
        /* In case non-Service Protocol, the FreshnessValue_ID is using to pass into SecOC_SendDefaultAuthenticationInformation()  */
        if(Ssc_TxMessage_Configuration[msg_index].Ssc_MACTEntry->AuthenticationId < START_AUTH_ID_SERVICE_PROTOCOL)
        {
            Ssc_Parse_Uint64ToUint8(Ssc_TxMessage_Configuration[msg_index].SecOC_FreshnessValueId, FreshnessValue_ID);
        }
        /* In case Service Protocol, the Auth_ID is used since it includes the KSN instead of directly taking FVID
         * to pass into SecOC_SendDefaultAuthenticationInformation()*/
        else
        {
            Ssc_Parse_Uint64ToUint8(Ssc_TxMessage_Configuration[msg_index].Ssc_MACTEntry->AuthenticationId, FreshnessValue_ID);
        }
      (void)Rte_Call_RP_SSC_SecOC_SendDefaultAuthenticationInformation_SendDefaultAuthenticationInformation(FreshnessValue_ID, TRUE);
    }
  }
}
/*
*************************************************************************************************
* Function:   Ssc_getTruncatedFreshnessValueLength
* Desc:       A getter function for Truncated Freshness Value Length's value
*************************************************************************************************/
static FUNC(uint8, SUM_SSC_CODE) Ssc_getTruncatedFreshnessValueLength(Ssc_message_index i)
{
	uint8 ret = 0u;
	if (i < SSC_NUM_TX_SECURED_MESSAGES)
	{
		ret = Ssc_TxMessage_Configuration[i].Ssc_MACTEntry->FcntLen;
	}
	return ret;
}

/*
******************************************************************************
* Function:   Ssc_GetTxFreshnessTruncData
* Desc:       Function for getting the freshness counter to be provided to
*             SecOC for the MacGeneration of the associated entry.
******************************************************************************
*/
/* PRQA S 1532 1 */ //Here for modularity
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetTxFreshnessTruncData(Ssc_message_index i,
                                                               SecOC_FreshnessArrayType *FreshnessValue,
                                                               SecOC_FreshnessArrayType *truncatedFreshnessValue,
                                                               uint32 *truncatedFreshnessValueLength)
{
  Std_ReturnType ret;
  uint8 j;
  uint64 counter;
  uint32 fullFV_length = 64;
  uint64 fullFV_value = 0;
  uint32 shift;
  uint32 padd = 0;

#if (SSC_PCSM_NUMBER_PNS > 0u)
  Ssc_PCSM_SendCounter_Type PCSM_message_counter = Ssc_PCSM_Get_PCSM_message_counter(i);
#endif /* SSC_PCSM_NUMBER_PNS > 0u */

  /* Retrieve truncated freshness value length */
  *truncatedFreshnessValueLength = (uint32)Ssc_getTruncatedFreshnessValueLength(i);

#if (SSC_PCSM_NUMBER_PNS > 0u)
  /* CAN traffic (AuthID 0x01...): require PCSM counter > 0 before providing freshness value.
   * Non-CAN traffic (AuthID 0x04...): bypass PCSM counter check (no PN dependency). */
  if((Ssc_get_Ssc_TxMsg_Increment_Counter_State(i) < SSC_TXMSG_INCREMENT_STATE_PENDING) &&
     ((Ssc_TxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId < START_AUTH_ID_CAN) ||
      (Ssc_TxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId >= END_AUTH_ID_CAN) ||
      (PCSM_message_counter > 0x00u)))
#else /* SSC_PCSM_NUMBER_PNS == 0u */
  if(Ssc_get_Ssc_TxMsg_Increment_Counter_State(i) < SSC_TXMSG_INCREMENT_STATE_PENDING)
#endif /* SSC_PCSM_NUMBER_PNS > 0u */
  {
    Ssc_set_Ssc_TxMsg_Increment_Counter_State(i, SSC_TXMSG_INCREMENT_STATE_PENDING);

    /* Get the authoritative counter */
    counter = Ssc_Counter_GetAuthCounter(i);
    /* Store counter in Big endian format */
    for (j = 0u; j < 8u ; j++)
    {
      (*FreshnessValue)[j] = (uint8)((counter >> (8u*(7u-j))) & 0xFFu);
    }

    /* Combine *FreshnessValue calculated above, into a uint64 */
    for (j = 0u; j < 8u ; j++)
    {
      fullFV_value |= (uint64)(((uint64)(*FreshnessValue)[j]) << (8u * (7u - j)));
    }
    shift = fullFV_length - *truncatedFreshnessValueLength;

    /* Calculate padding if the desired length is not a multiple of 8 */
    if ( ((*truncatedFreshnessValueLength) % 8u) != 0u )
    {
        padd = 8u - ((*truncatedFreshnessValueLength) % 8u);
    }

    /* Perform left shifting to push bits out and right for padding */
    if (shift > 0u)
    {
        fullFV_value = (fullFV_value << shift) >> padd;
    }

    /* Store the truncated value in the array in big-endian format */
    for (j = 0u; j < ( ((*truncatedFreshnessValueLength) + 7u) / 8u ); j++)
    {
        (*truncatedFreshnessValue)[j] = (uint8)((fullFV_value >> (8u * (7u - j))) & 0xFFu);
    }

    ret = E_OK;
  }
  else
  {
    ret = E_BUSY;
  }

  return ret;
}

/*
******************************************************************************
* Function:   Ssc_FVM_Init
* Desc:       Init function for FVM.
******************************************************************************
*/
/* PRQA S 1532 10 */ //Here for modularity
FUNC(void, SUM_SSC_CODE) Ssc_FVM_Init(void)
{
}

/*
*************************************************************************************************
* Function:   Ssc_GetCsmJobId
* Desc:       Callout function provides the CsmJobId that corresponds to the Authentication ID
			  (either SecOCDataID or Key Serial Number) to SecOC for MacGenerate and MacVerify
*************************************************************************************************
*/
/*[$Satisfies $SDD_SSC 535]*/
/* PRQA S 1503 2 */ /* This function is called by SecOC */
/* PRQA S 3677 1 */ /* Authentication_Id has already declared a constant */
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetCsmJobId(const Ssc_AuthenticationIdType Authentication_Id, uint32 * CsmJobId)
{

  uint32 i;
  uint8 j;
  Std_ReturnType CsmJobIdFound = E_NOT_OK; // Flag to check whether the provided Authentication_Id is found in MACT or not.
  uint8 Ssc_OutBuff[5];

    for(i=0; i<SSC_NUM_OF_MACT_ENTRIES; i++)
    {
        if (Ssc_MACT_MessageConfiguration[i].MessageTx == TRUE)
        {
        	/* Converts the integer uint64 to 5-Byte Big Endian then store in Ssc_OutBuff array for internal processing */
            Ssc_Parse_Uint64ToUint8(Ssc_TxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].Ssc_MACTEntry->AuthenticationId, Ssc_OutBuff);

            /* Find into Tx message configuration whether there is an message entry that corresponds to the AuthenticationId that SecOC passed */
            if ((Authentication_Id[0] == Ssc_OutBuff[0])
                 && (Authentication_Id[1] == Ssc_OutBuff[1])
                 && (Authentication_Id[2] == Ssc_OutBuff[2])
                 && (Authentication_Id[3] == Ssc_OutBuff[3])
                 && (Authentication_Id[4] == Ssc_OutBuff[4]))
             {
              	*CsmJobId = Ssc_TxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].MacGenerate_CsmJobId;
                CsmJobIdFound = E_OK;
                break;
             }
        }
        else
        {
        	/* Converts the integer uint64 to 5-Byte Big Endian then store in Ssc_OutBuff array for internal processing */
            Ssc_Parse_Uint64ToUint8(Ssc_RxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].Ssc_MACTEntry->AuthenticationId, Ssc_OutBuff);

            /* Find into Rx message configuration whether there is an message entry that corresponds to the AuthenticationId that SecOC passed */
            if ((Authentication_Id[0] == Ssc_OutBuff[0])
                 && (Authentication_Id[1] == Ssc_OutBuff[1])
                 && (Authentication_Id[2] == Ssc_OutBuff[2])
                 && (Authentication_Id[3] == Ssc_OutBuff[3])
                 && (Authentication_Id[4] == Ssc_OutBuff[4]))
            {
              for(j=0; j<Ssc_RxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].SubConfigCollection.numberOfSubConfigs; j++)
              {
                /* Return the CsmJobId for the entry if the correspond MACT entry is enabled. */
                if(TRUE == Ssc_RxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[j].EntryEnabled())
                {
                    *CsmJobId = Ssc_RxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].SubConfigCollection.subConfigs[j].MacVerify_CsmJobId;
					CsmJobIdFound = E_OK;
                    break;
                }
              }
            }
        }
    }

    /*Raise DTC U19A3 57 if there is no CsmJobId is found*/
    if(CsmJobIdFound != E_OK)
    {
      (void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_57_Status_DTC_U19A3_57_Status(TRUE);
    }

    return CsmJobIdFound;
}

