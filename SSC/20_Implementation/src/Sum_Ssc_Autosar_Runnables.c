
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
 * Description : File including main module AUTOSAR Runnables
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Counters.h"
#include "Sum_Ssc_Utilities.h"


/*
 ******************************************************************************
 * Helper Macros
 ******************************************************************************
 */
 /* InitialReflashFlag TRUE or FALSE*/
#define InitialReflash_TRUE		(uint8)1u
#define InitialReflash_FALSE	(uint8)0u

/* [$Satisfies $SDD_SSC 302] */
#define SSC_INITIALIZED (0x5A4B3C2D)
/******************************************************************************
 * Function name : RE_SSC_Init
 * Description   : Runnable calling the SSC initialization function.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
 /* PRQA S 1503 3*/ /* This function will be called by OS */
FUNC(void, SUM_SSC_IVNA_CODE) RE_SSC_Init(void)
{
    /* Keeping as 32 bit variable for lower chance the value could be overwritten to exactly 0. */
    static uint32 Ssc_init_Status = 0;

    /* Just a plausibility check in case the user accidentally calls this function
     * more than once */
    if (Ssc_init_Status == 0u)
    {
        Ssc_Main_Init();
        Ssc_init_Status = SSC_INITIALIZED;
    }
}
/*
 ******************************************************************************
 * Function:   Runnable_Ssc_Main
 * Desc:       Periodic runnable to process the mode management state machine.
 ******************************************************************************/
/* PRQA S 1503 3*/ /* This function will be called by OS */
FUNC(void, SUM_SSC_IVNA_CODE) Runnable_Ssc_Main(void)
{
    Ssc_Main();
}



/****  F081 and F084 Server Runnables.
*****  Because these services have seperate Signals we have to have seperate runnables
****/

 /**
 * \defgroup Runnables
 * @{
 * \addtogroup OperationInvokedEvent
 * @{
 */
/*!
 * @def_sdd{444}
 * Read_F081_Data_<DidSignal> implementation.

 This runnable implements the ReadData service for the DID 0xF081 ECU Key Configuration Data.
 An instance of this runnable is generated for each separate signal <DidSignal> configured in the Dcm module.
 Each runnable instance provides the ReadData operation through a C/S port generated for each corresponding <DidSignal>.

 * @sat_srs{600}
 *
 *@param[in]  Dcm_OpStatusType
 *@param[out] CONSTP2VAR(uint8)
 *@return Std_ReturnType
 */
 /* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F081_Data_KeySlotProvisionStateFlags (VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                              P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    return Read_F081_Data(OpStatus, Data, 0);
}
 /**
 * @}
 * @}
 */
  /**
 * \defgroup Runnables
 * @{
 * \addtogroup OperationInvokedEvent
 * @{
 */
/*!
 * Read_F081_Data_CheckRead_<DidSignal> implementation.

 This runnable implements the ConditionCheckRead service for the DID 0xF081 ECU Key Configuration Data.
 An instance of this runnable is generated for each separate signal <DidSignal> configured in the Dcm module.
 Each runnable instance provides the ConditionCheckRead operation through a C/S port generated for each corresponding <DidSignal>.

 *
 *@param[in]  Dcm_OpStatusType
 *@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
 *@return Std_ReturnType
 */
  /* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F081_Data_CheckRead_KeySlotProvisionStateFlags (VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                        P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Read_F081_Data_CheckRead(OpStatus, ErrorCode, 0);
}
 /**
 * @}
 * @}
 */

 /**
 * \defgroup Runnables
 * @{
 * \addtogroup OperationInvokedEvent
 * @{
 */
/*!
 * KP_Read_F084_Data_NumEntries_Message1to254_14_0 implementation.
 *
 * This runnable implements the ReadData service for the DID 0xF084 Message Authentication Anti Replay Counters.
 * An instance of this runnable is generated for each separate signal <DidSignal> configured in the Dcm module.
 * Each runnable instance provides the ReadData operation through a C/S port generated for each corresponding <DidSignal>.
 *
 *@param[in]  Dcm_OpStatusType
 *@param[out] CONSTP2VAR(uint8)
 *@return Std_ReturnType
 */
  /* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) KP_Read_F084_Data_NumEntries_Message1to254_14_0 (VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                 P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    return KP_Read_F084_Data(OpStatus, Data);
}
 /**
 * @}
 * @}
 */



/***********************************************************************************
 * Function name : Runnable_Ssc_GetActiveCounter
 * Description   : This function returns the current Active Counter value for a
 *                 given Rx authenticated message.
 * Parameter in  : AuthenticationId - array of 5 Bytes representing the
 *                 Authentication_ID of an Rx authenticated message.
 *                 NOTE: Byte order is equal to that used in MACT.
 * Parameter out : Data - 64-bit value representing the current Active
 *                 Counter value of the given Rx authenticated message.
 * Return value  : E_OK if the given Authentication_ID is present in the MACT,
 *                 E_NOT_OK otherwise
 ************************************************************************************/
  /* PRQA S 1503 3*/ /* This function will be called by the integrator */
  /* PRQA S 3206 3*/ /* This function will be used by the integrator */
FUNC(Std_ReturnType, SUM_SSC_CODE) Runnable_Ssc_GetActiveCounter(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) AuthenticationId,
                                                                 P2VAR(uint64, AUTOMATIC, RTE_APPL_DATA) Data)
{
    Std_ReturnType ret = E_NOT_OK;
    uint16 i;
	uint8 j;
	uint8 Ssc_OutBuff[5];

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
    for (i = 0u; (i<SSC_NUM_RX_SECURED_MESSAGES) && (ret==E_NOT_OK); i++)
    {
    	/* Converts the integer uint64 to 5-Byte Big Endian then store in Ssc_OutBuff array for internal processing */
        Ssc_Parse_Uint64ToUint8(Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId, Ssc_OutBuff);

        if ((AuthenticationId[0] == Ssc_OutBuff[0])
            && (AuthenticationId[1] == Ssc_OutBuff[1])
            && (AuthenticationId[2] == Ssc_OutBuff[2])
            && (AuthenticationId[3] == Ssc_OutBuff[3])
            && (AuthenticationId[4] == Ssc_OutBuff[4]))
        {
			for(j=0u; j<Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber; j++)
			{
				if(FALSE!=Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[j].EntryEnabled())
				{
					*Data = Ssc_Counter_GetActiveCounter(i);
					ret = E_OK;
					break;
				}
			}
        }
    }
#endif
    return ret;
}


/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
* Runnable_DIAG_SSC_InitialReflashFlag implementation.
*
* This runnable is called when the the value of the initialReflashFlag is set to TRUE by the SUM_DIAG, after a successful programming session.
*
*@param[in]  void
*@return void
*/
 /*PRQA S 1503 3*//*[$Satisfies $SDD_SSC 310] [$Satisfies $SDD_SSC 316] [$Satisfies $SDD_SSC 329]*/
FUNC(void, SUM_SSC_IVNA_CODE) Runnable_DIAG_SSC_InitialReflashFlag(void)
{
	boolean InitialReflashFlag ;
	(void)Rte_Read_SUM_SSC_IVNA_RP_DIAG_SSC_InitialReflashFlag_DE_InitialReflashFlag(&InitialReflashFlag);
    Ssc_main_set_nvm_InitialReflashFlag(InitialReflashFlag ? InitialReflash_TRUE : InitialReflash_FALSE);
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DIAG_SSC_GetInitialReflashFlagErrorStatus
 *
 * This function is used to provide the InitialReflashFlag writing status to SUM_DIAG.
 *
*@param[inout]  result - Status of writing InitialReflashFlag.
*@return void
*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(void, SUM_SSC_IVNA_CODE) RE_DIAG_SSC_GetInitialReflashFlagErrorStatus(P2VAR(Std_ReturnType, AUTOMATIC, RTE_APPL_DATA) result)
{
	Ssc_Main_GetInitialReflashFlagErrorStatus(result);
}
/**
 * @}
 * @}
 */
 /**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_CheckRead_APSRegionalKeyProvisioningSupported
 *
 * Implementation of the ConditionCheckRead operation for DID 0xE0B4
 *
*@param[in]   OpStatus
*@param[out]  ErrorCode
*@return void
*/
/* [$Satisfies $SDD_SSC 472] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_CheckRead_APSRegionalKeyProvisioningSupported(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	return Read_0xE0B4_Data_CheckRead(OpStatus, ErrorCode);
}
/**
 * @}
 * @}
 */
 /**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_ReadData_APSRegionalKeyProvisioningSupported
 *
 * Implementation of the ReadData operation for DID 0xE0B4
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return void
*/
/* [$Satisfies $SDD_SSC 472] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_ReadData_APSRegionalKeyProvisioningSupported(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                     P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
	return Read_0xE0B4_Data(OpStatus, Data,0);
}
/**
 * @}
 * @}
 */
 /**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_CheckRead_APSRegionalKeyProvisioningComplete
 *
 * Implementation of the ConditionCheckRead operation for DID 0xE0B4
 *
*@param[in]   OpStatus
*@param[out]  ErrorCode
*@return void
*/
/* [$Satisfies $SDD_SSC 472] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_CheckRead_APSRegionalKeyProvisioningComplete(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	return Read_0xE0B4_Data_CheckRead(OpStatus, ErrorCode);
}
/**
 * @}
 * @}
 */
 /**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_ReadData_APSRegionalKeyProvisioningComplete
 *
 * Implementation of the ReadData operation for DID 0xE0B4
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return void
*/
/* [$Satisfies $SDD_SSC 472] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_ReadData_APSRegionalKeyProvisioningComplete(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                     P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
	return Read_0xE0B4_Data(OpStatus, Data,1);
}
/**
 * @}
 * @}
 */
 /**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_CheckRead_APSRKPRegion
 *
 * Implementation of the ConditionCheckRead operation for DID 0xE0B4
 *
*@param[in]   OpStatus
*@param[out]  ErrorCode
*@return void
*/
/* [$Satisfies $SDD_SSC 472] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_CheckRead_APSRKPRegion(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	return Read_0xE0B4_Data_CheckRead(OpStatus, ErrorCode);
}
/**
 * @}
 * @}
 */
 /**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_ReadData_APSRKPRegion
 *
 * Implementation of the ReadData operation for DID 0xE0B4
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return void
*/
/* [$Satisfies $SDD_SSC 472] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B4_ASPRegionalKeyProvisioningStatus_ReadData_APSRKPRegion(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                     P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
	return Read_0xE0B4_Data(OpStatus, Data,2);
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B1_KeyProvisioningUniqueIdentifier_CheckRead
 *
 * Implementation of the ConditionCheckRead operation for DID 0xE0B1
 *
*@param[in]   OpStatus
*@param[out]  ErrorCode
*@return void
*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B1_KeyProvisioningUniqueIdentifier_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                       P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	return Read_0xE0B1_Data_CheckRead(OpStatus, ErrorCode);
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B1_KeyProvisioningUniqueIdentifier_ReadData
 *
 * Implementation of the ReadData operation for DID 0xE0B1
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return void
*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B1_KeyProvisioningUniqueIdentifier_ReadData(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                     P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
	return Read_0xE0B1_Data(OpStatus, Data);
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B2_ECUIDExtension_CheckRead
 *
 * Implementation of the ReadData operation for DID 0xE0B2
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return void
*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B2_ECUIDExtension_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	return Read_0xE0B2_Data_CheckRead(OpStatus, ErrorCode);
}
/**
 * @}
 * @}
 */



/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0B2_ECUIDExtension_ReadData
 *
 * Implementation of the ReadData operation for DID 0xE0B2
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return void
*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0B2_ECUIDExtension_ReadData(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                              P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
	return Read_0xE0B2_Data(OpStatus, Data);
}

/**
 * @}
 * @}
 */



/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0C6_SecureBootStatus_CheckRead
 *
 * Implementation of the ConditionCheckRead operation for DID 0xE0C6
 *
*@param[in]   OpStatus
*@param[out]  ErrorCode
*@return Std_ReturnType
*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0C6_SecureBootStatus_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                       P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	return Read_0xE0C6_Data_CheckRead(OpStatus, ErrorCode);
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_DID_0xE0C6_SecureBootStatus_ReadData
 *
 * Implementation of the ReadData operation for DID 0xE0C6
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return Std_ReturnType
*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_DID_0xE0C6_SecureBootStatus_ReadData(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                              P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
	return Read_0xE0C6_Data(OpStatus, Data);
}

/**
 * @}
 * @}
 */


/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_SSC_DID_E0B3_CheckRead
 *
 * Implementation of the ConditionCheckRead operation for DID 0xE0B3
 *
*@param[in]   OpStatus
*@param[out]  ErrorCode
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 477] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_SSC_DID_0xE0B3_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                       P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
   return Read_0xE0B3_Data_CheckRead(OpStatus, ErrorCode);
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_SSC_DID_0xE0B3_RootPublicKeyHash_ReadData
 *
 * Implementation of the Root Public Key Hash ReadData operation for DID 0xE0B3_RootPublicKeyHash
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 477] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_SSC_DID_0xE0B3_RootPublicKeyHash_ReadData(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                     P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
   return APSRKP_Read_E0B3_HashRootPublicKey_Data(OpStatus, Data);
}


/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * RE_SSC_DID_0xE0B3_MessageAuthenticationCode_ReadData
 *
 * Implementation of the Root Public Key Hash MAC ReadData operation for DID 0xE0B3_RootPublicKeyHash
 *
*@param[in]   OpStatus
*@param[out]  Data
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 477] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_SSC_DID_0xE0B3_MessageAuthenticationCode_ReadData(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                     P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{

	return APSRKP_Read_E0B3_MessageAuthenticationCode_Data(OpStatus, Data);
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * Runnable_SSC_SecOC_GetTxFreshness
 *
 * Implementation of the GetTxFreshness Operation
 *
*@param[in]     freshnessValueId: Identifier of the freshness value
*@param[inout]  freshnessValueLength:Length of the provided freshness in bits
*@param[out]    freshnessValue: Current freshness value
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 530] [$Satisfies $SDD_SSC 531] */
/* PRQA S 1503 5 *//* It's scheduled in the OS*/
/* PRQA S 3673 5*//* Using prototypes defined by the RTE*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_SecOC_GetTxFreshness(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) freshnessValueId,
                                                                          P2VAR(SecOC_FreshnessArrayType, AUTOMATIC, RTE_APPL_DATA) freshnessValue,
                                                                          P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) freshnessValueLength)
{
  Std_ReturnType ret = E_NOT_OK;
  Std_ReturnType retRte = RTE_E_INVALID;
  Ssc_ExecutionStateType state;
  uint32 Tx_index;
  boolean entry_found;
  boolean KeyProvisioning_IsActive, AtLeastOneActivePn;
  boolean pduDisabled = TRUE;


  /*Find the MACT entry that corresponds to the received freshnessValueId in the struct Ssc_TxMessage_Configuration.*/
  entry_found = Ssc_Find_SecOC_FVId(freshnessValueId, FALSE, &Tx_index);

    /*Entry corresponding to the given freshnessValueId found*/
  if(entry_found != FALSE)
  {
  	/* This check to support for SOME/IP traffic since the SUM_SSFM is not generating currently this port for single signals */
  	if(freshnessValueId[0] != 0x06u)
  	{
  	    /*Verify if the entry is enabled and the corresponding PN(s) enabled. If not, the message should not be transmitted*/
    	AtLeastOneActivePn = Ssc_TxMessage_Configuration[Tx_index].Ssc_AtLeastOneActivePn_fp();

		/* [$Satisfies $SDD_SSC 564] */
    	retRte = Ssc_TxMessage_Configuration[Tx_index].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
    }
    else
    {
    	/* In case Service Protocol, disable Tx PDU and checks related to active PNs are not applicable */
    	retRte = RTE_E_OK;
    	pduDisabled = FALSE;
    	AtLeastOneActivePn = TRUE;
    }
  }

  if((RTE_E_OK == retRte) &&
     (FALSE == pduDisabled))
  {
    /*Verify if key provisioning is ongoing*/
    KeyProvisioning_IsActive = Ssc_KeyProvisioning_IsActive();

    /* PRQA S 3469 3 *//* Function-like macro created by the RTE*/
	  state = Rte_IrvRead_Runnable_SSC_SecOC_GetTxFreshness_EIRV_ExecutionState();

    /* First check the execution state of the SSC Module. */
    /* Second, check if Any Diagnostics operation is in progress. */
    /* Third, check if the PNx is active. */
    if ((SSC_RUN_MODE == state)
        && (FALSE == KeyProvisioning_IsActive)
        && (FALSE != AtLeastOneActivePn))
    {
      ret = Ssc_GetTxFreshness(Tx_index,freshnessValue,freshnessValueLength);

	  /* Check whether the fv and its length have been successfully obtained and FvID is Service Based traffic */
      if ((ret == E_OK) && (freshnessValueId[0] == 0x06u))
      {
        /* Increase the authoritative counter of the entry found */
        (void)Ssc_Counter_increment_authoritative_counter(Tx_index);
      }
    }
  }

  return ret;
}
/**
 * @}
 * @}
 */
/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * Runnable_SSC_SecOC_GetTxFreshnessTruncData
 *
 * Implementation of the GetTxFreshnesstruncData Operation
 *
*@param[in]     freshnessValueId: Identifier of the freshness value
*@param[inout]  freshnessValueLength:Length of the provided freshness in bits
*@param[out]    freshnessValue: Current freshness value
*@param[inout]  truncatedFreshnessValueLength:Length of the provided truncated freshness in bits
*@param[out]    truncatedFreshnessValue: Current truncated freshness value
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 530] [$Satisfies $SDD_SSC 531] */
/* PRQA S 1503 6 *//* It's scheduled in the OS*/
/* PRQA S 3673 6*//* Using prototypes defined by the RTE*/
/* PRQA S 3206 3*//* freshnessValueLength is not necessary */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_SecOC_GetTxFreshnessTruncData(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) freshnessValueId,
                                                                                    P2VAR(SecOC_FreshnessArrayType, AUTOMATIC, RTE_APPL_DATA) freshnessValue,
                                                                                    P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) freshnessValueLength,
                                                                                    P2VAR(SecOC_FreshnessArrayType, AUTOMATIC, RTE_APPL_DATA) truncatedFreshnessValue,
                                                                                    P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) truncatedFreshnessValueLength)
{
  Std_ReturnType ret = E_NOT_OK;
  Std_ReturnType retRte = RTE_E_INVALID;
  Ssc_ExecutionStateType state;
  uint32 Tx_index;
  boolean entry_found;
  boolean KeyProvisioning_IsActive, AtLeastOneActivePn;
  boolean pduDisabled = TRUE;

  /*Find the MACT entry that corresponds to the received freshnessValueId in the struct Ssc_TxMessage_Configuration.*/
  entry_found = Ssc_Find_SecOC_FVId(freshnessValueId, FALSE, &Tx_index);

    /*Entry corresponding to the given freshnessValueId found*/
  if(entry_found != FALSE)
  {
    /* This check to support for SOME/IP traffic since the SUM_SSFM is not generating currently this port for single signals */
  	if(freshnessValueId[0] != 0x06u)
  	{
  	    /*Verify if the entry is enabled and the corresponding PN(s) enabled. If not, the message should not be transmitted*/
    	AtLeastOneActivePn = Ssc_TxMessage_Configuration[Tx_index].Ssc_AtLeastOneActivePn_fp();

		/* [$Satisfies $SDD_SSC 564] */
    	retRte = Ssc_TxMessage_Configuration[Tx_index].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
    }
    else
    {
    	/* In case Service Protocol, disable Tx PDU and checks related to active PNs are not applicable */
    	retRte = RTE_E_OK;
    	pduDisabled = FALSE;
    	AtLeastOneActivePn = TRUE;
    }
  }

  if((RTE_E_OK == retRte) &&
     (FALSE == pduDisabled))
  {
    /*Verify if key provisioning is ongoing*/
    KeyProvisioning_IsActive = Ssc_KeyProvisioning_IsActive();

    /* PRQA S 3469 3 *//* Function-like macro created by the RTE*/
	  state = Rte_IrvRead_Runnable_SSC_SecOC_GetTxFreshnessTruncData_EIRV_ExecutionState();

    /* First check the execution state of the SSC Module. */
    /* Second, check if Any Diagnostics operation is in progress. */
    /* Third, check if the PNx is active. */
    if ((SSC_RUN_MODE == state)
        && (FALSE == KeyProvisioning_IsActive)
        && (FALSE != AtLeastOneActivePn))
    {
      ret = Ssc_GetTxFreshnessTruncData(Tx_index, freshnessValue, truncatedFreshnessValue, truncatedFreshnessValueLength);

      /* Check whether the fv and its length have been successfully obtained and FvID is Service Based traffic */
      if ((ret == E_OK) && (freshnessValueId[0] == 0x06u))
      {
      	/* Increase the authoritative counter of the entry found */
        (void)Ssc_Counter_increment_authoritative_counter(Tx_index);
      }
    }
  }

  return ret;
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * Runnable_SSC_SecOC_SPduTxConfirmation
 *
 * Implementation of the SPduTxConfirmation Operation
 *
*@param[in]     freshnessValueId: Identifier of the freshness value
*@return void
*/
/* [$Satisfies $SDD_SSC 530] [$Satisfies $SDD_SSC 532]*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
/* PRQA S 3673 2 *//* Using prototypes defined by the RTE*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_SecOC_SPduTxConfirmation(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) freshnessValueId)
{
    uint32 Tx_index;
    boolean isEntry_found;
    uint8 FCntLength;

    /* Find the MACT entry that corresponds to the received freshnessValueId */
	  isEntry_found = Ssc_Find_SecOC_FVId(freshnessValueId, FALSE, &Tx_index);

    /* Full authoritative counter included in the payload */
    if(isEntry_found != FALSE)
    {
      /* If the freshnessValueId isn't Service Protocol (no SOME/IP), so Signal Based */
      if (freshnessValueId[0] != 0x06u)
      {
        /* Increase the authoritative counter of the entry found */
        (void)Ssc_Counter_increment_authoritative_counter(Tx_index);
      }

      FCntLength = Ssc_TxMessage_Configuration[Tx_index].Ssc_MACTEntry->FcntLen;
      if(FCntLength < 64u){
        Ssc_PCSM_Protected_Message_Processed(Tx_index);
        Ssc_set_Ssc_TxMsg_Increment_Counter_State(Tx_index, SSC_TXMSG_INCREMENT_STATE_COMPLETE);
      }

    }

    return E_OK;
}

/**
 * @}
 * @}
 */
/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 * Runnable_SSC_SecOC_GetRxFreshness
 *
 * Implementation of the GetRxFreshness Operation
 *
*@param[in]     freshnessValueId: Identifier of the freshness value
*@param[inout]  freshnessValueLength: Length of the provided freshness in bits
*@param[out]    freshnessValue: Current freshness value
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 533] */
/* PRQA S 1503 5 *//* It's scheduled in the OS*/
/* PRQA S 3673 10*//* Using prototypes defined by the RTE*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_SecOC_GetRxFreshness(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) freshnessValueId,
                                                                          P2CONST(SecOC_FreshnessArrayType, AUTOMATIC, RTE_APPL_DATA) truncatedFreshnessValue,
                                                                          VAR(uint32, AUTOMATIC) truncatedFreshnessValueLength,
                                                                          VAR(uint16, AUTOMATIC) authVerifyAttempts,
                                                                          P2VAR(SecOC_FreshnessArrayType, AUTOMATIC, RTE_APPL_DATA) freshnessValue,
                                                                          P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) freshnessValueLength)
{
  Std_ReturnType ret = E_NOT_OK;
  uint32 msg_index;
  uint8 j;
  Ssc_ExecutionStateType state;
  boolean KeyProvisioning_IsActive;


  if(FALSE != Ssc_Find_SecOC_FVId(freshnessValueId, TRUE, &msg_index))
  {
    /* Process the request if the MACT entry is enabled. */
    for(j=0; j<Ssc_RxMessage_Configuration[msg_index].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber; j++)
    {
      if (FALSE != Ssc_RxMessage_Configuration[msg_index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[j].EntryEnabled())
      {

        /* PRQA S 3469 3*/ //Function-like macro defined by the RTE
        state = Rte_IrvRead_Runnable_SSC_SecOC_GetRxFreshness_EIRV_ExecutionState();

        KeyProvisioning_IsActive = Ssc_KeyProvisioning_IsActive();

        /* First check the execution state of the SSC Module. */
        /* Second, check if Any Diagnostics operation is in progress. */
        if ((SSC_RUN_MODE == state)
          && (FALSE == KeyProvisioning_IsActive))
        {
          ret = Ssc_GetRxFreshness(msg_index,truncatedFreshnessValue,truncatedFreshnessValueLength,authVerifyAttempts,freshnessValue,freshnessValueLength);
          break;
        }
      }
    }
  }

  return ret;
}
/**
 * @}
 * @}
 */


/**
* \defgroup Runnables
* @{
* \addtogroup DataReceivedEvent
* @{
*/
/*!
 * Runnable_SecOC_SSC_VerificationStatusService
 *
 * Implementation of the VerificationStatus Service
 *
*@param[in] Void
*@return    Void
*/
/* [$Satisfies $SDD_SSC 556] [$Satisfies $SDD_SSC 420]*/
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(void, SUM_SSC_IVNA_CODE) Runnable_SecOC_SSC_VerificationStatusService(void)
{
  SecOC_VerificationStatusType verificationResult;
  uint32 MsgIndex;
  static boolean entry_found;
  uint16 MsgServiceID, i;

  /*local variables initialization*/
  entry_found = FALSE;

  if (RTE_E_OK == Rte_Read_SUM_SSC_IVNA_RP_SecOC_SSC_VerificationStatusService_verificationStatus(&verificationResult))
  {
	entry_found = Ssc_Find_SecOC_FVId(verificationResult.freshnessValueID, TRUE, &MsgIndex);

    /*Entry corresponding to the given freshnessValueId found*/
    if(entry_found != FALSE)
    {
      /*Service-based*/
      if(verificationResult.freshnessValueID[0] == 0x06u)
      {
        /*Non-SD message */
        if(verificationResult.secOCDataId[0] != 0xFFu)
        {
            MsgServiceID =  (((uint16) verificationResult.secOCDataId[1]) << 8u);
	        MsgServiceID |= ((uint16) verificationResult.secOCDataId[2]);

	        for(i=0;i<SSC_NUM_SD_SERVICES;i++)
	        {
	          if(Ssc_SDService_Configuration[i].ServiceId == MsgServiceID)
	          {
	            Ssc_PN_DTC_Enabled_Flags[MsgIndex] = Ssc_SDService_Configuration[i].SPM_DTC_allowed;
	            break;
	          }
            }
        }
        else  /* SD message*/
        {
	        /*SSFM-ERRH will be notified about the MACVerification result*/
	        /*ToDo: Check that at least one serviceID associated to this message is activated from SPM (DTC_allowed set to True)*/
	        /*For SD messages, the serviceIds shall be extracted from the payload.*/
	        Ssc_PN_DTC_Enabled_Flags[MsgIndex] = TRUE;
        }

      }
      /*Non service-based traffic*/
      else
      {
        /*Nothing to be done here.*/
      }

      Ssc_update_verification_status(MsgIndex, verificationResult.verificationStatus);
    }
  }
}
/**
 * @}
 * @}
 */

/**
* \defgroup Runnables
* @{
* \addtogroup DataReceivedEvent
* @{
*/
/*!
 * Runnable_SSC_ServiceActivationStatusReceived
 *
 * Implementation of the SPM_ServiceActivationStatusNotification reception
 *
*@param[in] Void
*@return    Void
*/
/* [$Satisfies $SDD_SSC 557] */
/* PRQA S 1503 3 *//* It's scheduled in the OS*/
FUNC(void, SUM_SSC_IVNA_CODE) Runnable_SSC_ServiceActivationStatusReceived(void)
{
  SPM_ServiceActivationStatusNotifType ServiceStatus;
  uint16 i,j;

  (void)Rte_Read_RP_SPM_SSC_ServiceActivationStsNotification_StatusNotification(&ServiceStatus);

  for(i=0;i<ServiceStatus.ListLength;i++)
  {
    for(j=0;j<SSC_NUM_SD_SERVICES;j++)
    {
      if(Ssc_SDService_Configuration[j].ServiceId == ServiceStatus.ServiceIDList[i])
      {
        Ssc_SDService_Configuration[j].SPM_DTC_allowed = ServiceStatus.DTCAllowedList[i];
        break;
      }
    }
  }

}
/**
 * @}
 * @}
 */

