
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
 * Description : File for managing SBAT Validation
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */
/*
 **********************************************************************************************************************
 * Includes
 **********************************************************************************************************************
 */
/* PRQA S 5087 EOF */ /* Required to map variables in hsm secure ram */
#include "Sum_Ssc_SBAT_Validation.h"
#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Utilities.h"
#include "Rte_SUM_SSC_IVNA.h"

/*************************************************************************************************************************
 * Global Variables
 ************************************************************************************************************************/
/* PRQA S 5087 30 */ /* Required to map variables in proper section */
/* PRQA S 3214 30 */ /* Required to map variables in proper section */
#define SUM_SSC_IVNA_START_SEC_VAR_CLEARED
#include "SUM_SSC_IVNA_MemMap.h"
/* PRQA S 3678 1*/ /* Required for now. */
static uint8 Ssc_SBAT_Image[Ssc_SBAT_Length];
#define SUM_SSC_IVNA_STOP_SEC_VAR_CLEARED
#include "SUM_SSC_IVNA_MemMap.h"
/* PRQA S 3218 10 */ /* This will be used in APSRKP or SBAT configurations*/

static Std_ReturnType Ssc_LastNvMRequestResult_SBAT_DID = E_OK;

/* Status for monitoring the Region Info and Sbat validation process */
static SSC_SBAT_Validation_StateType SSC_SBAT_Validation_State = SSC_PreSBATValidation_RegionInfo;
/* Flag to ensure Region Info validation runs only once per power-up */
static boolean Ssc_RegionInfoValidationDone = FALSE;
#define SUM_SSC_IVNA_START_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/* PRQA S 3218 1*/ /* This will be used in APSRKP or SBAT configurations*/
static boolean SBI_Unlock_Flag;
static boolean SBI_MAC_Flag;
/* PRQA S 3218 7 */ /* This variable behaviour will change in the future. */
static SSC_ALIGN uint16 SBI_Unlock_Levels;
static boolean SBI_Service_Unlock_Flag;
static boolean SBI_Plant_Unlock_Flag;
static boolean SBI_OTA_Unlock_Flag;
static boolean SBI_Eng_Unlock_Flag;
static boolean SBI_RemDiag_Unlock_Flag;
static boolean SBI_Supplier_Unlock_Flag;
/* PRQA S 3214 1*/ /* Required to map variables in proper section */
#define SUM_SSC_IVNA_STOP_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
static Std_ReturnType Ssc_LastNvMRequestResult_SBI_NewSBAT = E_OK;
static Std_ReturnType Ssc_LastNvMRequestResult_StoredCnt = E_OK;
static Std_ReturnType Ssc_LastNvMRequestResult_IgnitionCnt = E_OK;
/* write-once flags: set on new value trigger, cleared after successful write */
static boolean Ssc_WriteRequested_SBI_NewSBAT = FALSE;
static boolean Ssc_WriteRequested_StoredCnt = FALSE;
static boolean Ssc_WriteRequested_IgnitionCnt = FALSE;
static Ssc_SBAT_V2_StatusType Ssc_SBAT_V2_Status = SBAT_NO_ERROR;
/* PRQA S 3218 1*/ /* This variable usage is dependent on APSRKP or SBAT configuration. */
static Ssc_SBAT_V2_DataType Ssc_SBAT_V2_Data;
static boolean Ssc_isSBATValidationTriggered = FALSE;
/**
 * @brief SBAT write context structure initialization
 * @details Initializes the SBAT write context with default values
 */
static SSC_SBAT_WriteContext_t Ssc_Sbat_WriteContext = {
    SSC_SBAT_WRITE_SBAT_DID,    /* currentState */
    0u,                         /* sbatDIDWriteFailCount */
    FALSE,                      /* isSbatDIDWritesuccessful */
    0u,                         /* newSBATFlagWriteFailCount */
    FALSE                       /* isNewSbatFlagWriteSuccessful */
};

/*************************************************************************************************************************
 * Function Declarations
 ************************************************************************************************************************/
static Std_ReturnType SSC_ValidateSBATProcess(void);
static void SSC_SBAT_EraseSBATInRAM(void);
static void SSC_SBAT_WriteDIDNvM(void);
static boolean SSC_SBAT_ModIDSBAT(void);
static boolean SSC_SBAT_DataTypeDesired(void);
static Std_ReturnType Ssc_ValidateRegionInfo(void);
static Std_ReturnType SSC_GetSBATSignatureKey(void);
/*The getter functions for get SBAT Info*/

static const uint8* SSC_SBAT_GetSubjectNamefromBlock(const volatile Ssc_BootInfoBlock_StartAddress_Type* block);
static uint8 SSC_SBAT_GetDSAfromBlock(const volatile Ssc_BootInfoBlock_StartAddress_Type* block);
static void  SSC_SBAT_GetSubjectNamefromSignerInfo(uint8* SubjectName);
static uint8 SSC_SBAT_GetDSAfromSignerInfo(void);
static boolean SSC_SBAT_CompareEqual(const uint8* array1, const uint8* array2, uint8 length);
static boolean SSC_SBAT_CompareGreaterOrEqual(const uint8* array1, const uint8* array2, uint8 length);
static void SSC_SBAT_GetKeyNBIDfromSignerInfo(uint8* KeyNBID);
static boolean Ssc_SBAT_CheckDSAValid(uint8 dsaValue1, uint8 dsaValue2);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_ValidateSBATSignature(void);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_HandlerCSMReturnValue(CONST(Std_ReturnType, AUTOMATIC) retValPreviousOperation,
                                                                        P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) skipNextCall);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_ValidateSBATSignature_CsmHandler(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Ssc_Ptr_KeyValue,
                                                                                    CONST(uint16, AUTOMATIC) Ssc_StartingPositionPayloadToValidate,
                                                                                    CONST(uint16, AUTOMATIC) Ssc_PayloadToValidate_Length,
                                                                                    CONST(uint16, AUTOMATIC) Ssc_StartingPositionSignature);
static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_Retrieve_SignatureLength_KeyLength_from_SignatureInfo(P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) Ssc_SBAT_SignatureValidation_Length,
                                                                                               P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) Ssc_SBAT_PublicKey_Length);
static void Ssc_Update_UnlockLevelsOpened_Flags(void);
static void Ssc_CheckIVNMsgAuthBitValue(void);
static uint8 Ssc_Util_SBATv2_Verf_BIS_A( const Ssc_SBAT_V2_DataType *Ssc_SBAT_in );
static uint8 Ssc_Util_SBATv2_Verf_BIS_B( const Ssc_SBAT_V2_DataType *Ssc_SBAT_in );
static uint8 Ssc_Util_SBATv2_Verf_BIS_C( const Ssc_SBAT_V2_DataType *Ssc_SBAT_in );
static uint8 Ssc_Util_SBATv2_Verf_BIS_D( const Ssc_SBAT_V2_DataType *Ssc_SBAT_in );
static uint8 Ssc_Util_SBATv2_Verf_BIS_E( const Ssc_SBAT_V2_DataType *Ssc_SBAT_in );
static void Ssc_SBAT_V2_InitializeData(Ssc_SBAT_V2_DataType* sbatV2Data);
static void Ssc_SBAT_V2_ExecuteVerificationSteps(const Ssc_SBAT_V2_DataType *sbatV2Data, uint8* stepId);
static uint8 SSC_DID_E0B5_Get_Option_OneTime_VAL(const uint8 *SBATImage);
static uint8 SSC_DID_E0B5_Get_Option_EqMEC_VAL(const uint8 *SBATImage);
static uint8 SSC_DID_E0B5_Get_Option_LgrMEC_VAL(const uint8 *SBATImage);
static void SSC_WriteSBI_NewSBAT(void);
static void SSC_WriteSBI_IgnitionCnt(void);
static void SSC_WriteSBI_StoredCnt(void);
static void SSC_ProcessNewSBAT_Seq(void);
static void SSC_ProcessStoreSBAT_Var(void);
static void SSC_SBAT_SecurityControlVerification(void);
static void SSC_SBAT_Security_Control_Verification_PartB(void);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_CheckBIS_Status(void);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_SBAT_HandleInitialRequest(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data,
																			 P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_SBAT_WriteImageAtInit(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_SBAT_HandlePendingRequest(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_SBAT_ProcessSBATDIDWrite(void);
static boolean Ssc_SBAT_AnyOperationInProgress(void);
static boolean Ssc_SBAT_IsNvmInProgress(void);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_SBAT_ProcessNewSBATFlagWrite(void);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_SBAT_ProcessWriteCompletion(void);
static FUNC(void, SUM_SSC_IVNA_CODE) SSC_SBAT_ResetWriteContext(void);
static FUNC(void, SUM_SSC_IVNA_CODE) SSC_SBAT_SetWriteState(SSC_SBAT_WriteState_t newState);
static FUNC(SSC_SBAT_WriteState_t, SUM_SSC_IVNA_CODE) SSC_SBAT_GetWriteState(void);


/*************************************************************************************************************************
 * Function Definitions
 ************************************************************************************************************************/
#pragma PRQA_NO_SIDE_EFFECTS SSC_SBAT_DataTypeDesired
#pragma PRQA_NO_SIDE_EFFECTS SSC_SBAT_ModIDSBAT
#pragma PRQA_NO_SIDE_EFFECTS SSC_SBAT_ECUNameEqualToStored
#pragma PRQA_NO_SIDE_EFFECTS SSC_SBAT_ECUIDEqualToStored
#pragma PRQA_NO_SIDE_EFFECTS Ssc_SBAT_Get_SBI_Unlock_Flag
#pragma PRQA_NO_SIDE_EFFECTS Ssc_SBAT_Get_SBI_MAC_Flag

/******************************************************************************
* Function:   SSC_Populate_SBAT_Image_Buffer_at_Init
* Desc:       RAM Ssc_SBAT_Image updated with the SBAT Data already stored in the NvM.
* Inputs:     none.
* Return:     none.
******************************************************************************/
/* PRQA S 1532 1*/ /* Defined here for modularity reason. */
void SSC_Populate_SBAT_Image_Buffer_at_Init(void){
    uint16 i;

    /* Populate the RAM Ssc_SBAT_Image with the SBAT Data already stored in the NvM. */
    for(i = 0; i < Ssc_SBAT_Length; i++){
        Ssc_SBAT_Image[i] = SSC_NVM_SBAT_Block_FP.NvmRamBlock[i];
    }
}

/* PRQA S 3219 25*/ /* these get SBAT Info will be used in the future */

static const uint8* SSC_SBAT_GetSubjectNamefromBlock(const volatile Ssc_BootInfoBlock_StartAddress_Type* block) {
    return block->BootInfoBlock->SubjectName;
}

static uint8 SSC_SBAT_GetDSAfromBlock(const volatile Ssc_BootInfoBlock_StartAddress_Type* block) {
    return block->BootInfoBlock->DSA;
}

/*
******************************************************************************
* Function:   SSC_ValidationProcess
* Desc:       Perform Region Info validation, if available, before performing the validation process for SBA Ticket.
* Inputs:     none.
* Return:     none.
******************************************************************************
*/ /*[$Satisfies $SDD_SSC 579]*/
/* PRQA S 1532 1*/ /* Here for modularity reason. */
void SSC_ValidationProcess(void){
    Std_ReturnType validation_result;
	/* In case the Sbat validation fails, this flag will be set to True*/
    static boolean isSbatDeletionRequired = FALSE;

    /* Perform the region information validation only once and before performing the validation process for SBA Ticket. */
    if(SSC_SBAT_Validation_State == SSC_PreSBATValidation_RegionInfo) {
        Std_ReturnType ret_val;
        /* Update the SBAT validation status, as the process has been initiated.*/
        if (Ssc_GetSBATValidationTriggered() == FALSE)
        {
             Ssc_SetSBATValidationTriggered(TRUE);
        }
        ret_val = Ssc_ValidateRegionInfo();
        /* Continue with the next state even if the validation fails */
        if((ret_val == E_OK) || (ret_val == E_NOT_OK)) {
            Ssc_RegionInfoValidationDone = TRUE;
            SSC_SBAT_Validation_State = SSC_SBAT_Validation_Init;
        }
    }

    /* Init the Sbat Validation Process */
    if((SSC_SBAT_Validation_State != SSC_SBAT_Validation_Done)  && (SSC_SBAT_Validation_State != SSC_PreSBATValidation_RegionInfo)){
        /* [$Satisfies $SDD_SSC 580] [$Satisfies $SDD_SSC 581] [$Satisfies $SDD_SSC 582]*/
        validation_result = SSC_ValidateSBATProcess();

        if(validation_result == E_OK)
        {
            /* Sba ticket validation with success,so no need to update with default values. */
            isSbatDeletionRequired = FALSE;
            /* [$Satisfies $SDD_SSC 583] */
            Ssc_SBAT_Reset_SBI_Unlock_Flag(TRUE);
            Ssc_CheckIVNMsgAuthBitValue();
            SSC_UNLOCK_RAM();
            /* Connicated two 8-bits to construct bit-mapped parameter of 16-bits Unlock Levels */
        	SBI_Unlock_Levels = ((uint16)Ssc_SBAT_Image[Ssc_SBAT_UnlockLevel_StartByte] << 8u) | (uint16)Ssc_SBAT_Image[Ssc_SBAT_UnlockLevel_StartByte + 1u];
            SSC_LOCK_RAM();
            Ssc_Update_UnlockLevelsOpened_Flags();
            Ssc_Main_NotifyOverrideVerificationSts();
        }
        else if(validation_result == E_NOT_OK)
        {
        	/* In this case the SBI_Unlock_Flag should be 0, Sba ticket validation failed */
            isSbatDeletionRequired = TRUE;
            /* PRQA S 2987 1*/ /* The function updates the SBAT image, in RAM, with default values (zeros) */
            SSC_SBAT_EraseSBATInRAM(); // Should be called in "Determine Signature Bypass Flowchart" but moved here for better readability
            /* Nvm write operation with the default value */
            SSC_SBAT_WriteDIDNvM();
            Ssc_Internal_ErrorHook(ERR_SSC_SBAT_VALIDATION_ERROR, 0u);
            Ssc_Main_NotifyOverrideVerificationSts();
        }
        else
        {
            /* Do nothing. E_PENDING*/
        }
    }

    if((SSC_SBAT_Validation_State == SSC_SBAT_Validation_Done) &&
      ((Ssc_SBAT_Get_SBI_Unlock_Flag() == TRUE) || (isSbatDeletionRequired == TRUE)))
    {
        /* Case SBAT validation failed: check whether the write operation was completed, if so, update the flag.*/
        if(isSbatDeletionRequired == TRUE)
        {
            Ssc_NvmGetErrorStatus(&SSC_NVM_SBAT_Block_FP,ERR_SSC_NVM_SBAT_WRITE_FAIL,&Ssc_LastNvMRequestResult_SBAT_DID);

            if(Ssc_LastNvMRequestResult_SBAT_DID != E_PENDING)
            {
                isSbatDeletionRequired = FALSE;
            }
        }
        /* Process to write SBAT variables to NvM */
        SSC_ProcessStoreSBAT_Var();
    }
}
/*
******************************************************************************
* Function:   Ssc_CheckIVNMsgAuthBitValue
* Desc:       Get the IVN Message Authentication bit of the Security Controls
			  Adjusted parameter within the SBA Ticket.
* Inputs:     none.
* Return:     none.
******************************************************************************
*/
static void Ssc_CheckIVNMsgAuthBitValue(void){
	boolean locIVNMsgAuthBitValue;
	static boolean first_iteration = TRUE;

	if(first_iteration == TRUE){
		/*[$Satisfies $SDD_SSC 431] [$Satisfies $SDD_SSC 432]*/
		/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
		if(Rte_CData_MAC_OPS_CAL() == SSC_MAC_OPS_CAL_DEV_ONLY_CAL_ALLOWED){
			first_iteration = FALSE;
			/*[$Satisfies $SDD_SSC 420]*/
			/* Extract IVN Message Authentication value at bit position 4 from a bit-mapped parameter of 16 security controls */
			locIVNMsgAuthBitValue = ((Ssc_SBAT_Image[Ssc_SBAT_SecControl_StartByte + 1u] >> 4u) & 1u) != 0u;

			if(TRUE == locIVNMsgAuthBitValue){
				Ssc_SBAT_Reset_SBI_MAC_Flag(TRUE);
			}

			/* At least one message enabled */
			if(Ssc_Get_Ivmas()==TRUE){
				Ssc_Set_Ivmas(check_second_condition_Ivmas());
			}
		}
	}
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_Service_Unlock_Flag
* Desc:       Get the SBI Service Unlock Flag value.
* Inputs:     none.
* Return:     boolean - SBI_Service_Unlock_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_Service_Unlock_Flag(void){
	/*[$Satisfies $SDD_SSC 476]*/
	return SBI_Service_Unlock_Flag;
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_Plant_Unlock_Flag
* Desc:       Get the SBI Assemby Plant Unlock Flag value.
* Inputs:     none.
* Return:     boolean - SBI_Plant_Unlock_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_Plant_Unlock_Flag(void){
	/*[$Satisfies $SDD_SSC 476]*/
	return SBI_Plant_Unlock_Flag;
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_OTA_Unlock_Flag
* Desc:       Get the SBI OTA Unlock Flag value.
* Inputs:     none.
* Return:     boolean - SBI_OTA_Unlock_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_OTA_Unlock_Flag(void){
	/*[$Satisfies $SDD_SSC 476]*/
	return SBI_OTA_Unlock_Flag;
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_Eng_Unlock_Flag
* Desc:       Get the SBI Engineering Unlock Flag value.
* Inputs:     none.
* Return:     boolean - SBI_Eng_Unlock_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_Eng_Unlock_Flag(void){
	/*[$Satisfies $SDD_SSC 476]*/
	return SBI_Eng_Unlock_Flag;
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_RemDiag_Unlock_Flag
* Desc:       Get the SBI Remote Diagnostic Unlock Flag value.
* Inputs:     none.
* Return:     boolean - SBI_RemDiag_Unlock_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_RemDiag_Unlock_Flag(void){
	/*[$Satisfies $SDD_SSC 476]*/
	return SBI_RemDiag_Unlock_Flag;
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_Supplier_Unlock_Flag
* Desc:       Get the SBI Supplier Unlock Flag value.
* Inputs:     none.
* Return:     boolean - SBI_Supplier_Unlock_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_Supplier_Unlock_Flag(void){
	/*[$Satisfies $SDD_SSC 476]*/
	return SBI_Supplier_Unlock_Flag;
}

/* [$Satisfies $SDD_SSC 111] */
static Std_ReturnType SSC_ValidateSBATProcess(void){
    Std_ReturnType ret_val = E_OK;

    if(SSC_SBAT_Validation_State == SSC_SBAT_Validation_Init){
        /* Reset Unlock Flag */
        Ssc_SBAT_Reset_SBI_Unlock_Flag(FALSE);
        Ssc_SBAT_Reset_SBI_MAC_Flag(FALSE);
        /* Clean Unlock Levels Opened local variable and local flags before starting the new SBAT validation */
        SSC_WRITE_SECURE_RAM(SBI_Unlock_Levels, 0x0000);
        Ssc_Update_UnlockLevelsOpened_Flags();

    /* [$Satisfies $SDD_SSC 580] */
        ret_val = (
            (SSC_SBAT_ModIDSBAT() == TRUE) &&
            (SSC_SBAT_DataTypeDesired() == TRUE)
            ) ? E_OK : E_NOT_OK;
        if(ret_val == E_OK)
        {
        	/*Start SBAT Security Control Verification*/
        	SSC_SBAT_SecurityControlVerification();
        	/* Check BIS status */
        	ret_val = SSC_CheckBIS_Status();
        }
    }

    /* [$Satisfies $SDD_SSC 581] */
    if(SSC_SBAT_Validation_State == SSC_SBAT_Validation_GetSignerInfo){
        ret_val = SSC_GetSBATSignatureKey();
        if(ret_val == E_OK){
            SSC_SBAT_Validation_State = SSC_SBAT_Validation_ValidateSignature;
        }
    }
    /* [$Satisfies $SDD_SSC 582] */
    if(SSC_SBAT_Validation_State == SSC_SBAT_Validation_ValidateSignature){
        ret_val = Ssc_ValidateSBATSignature();
        if(ret_val == E_OK){
        	/* Process New SBAT sequence */
			SSC_ProcessNewSBAT_Seq();
            SSC_SBAT_Validation_State = SSC_SBAT_Validation_Done;
        }
    }

    if(ret_val == E_NOT_OK){
        SSC_SBAT_Validation_State = SSC_SBAT_Validation_Done;
    }

    return ret_val;
}

/* PRQA S 3219 1*/ /* The function call will change in future tickets */
static boolean SSC_SBAT_DataTypeDesired(void){
    return (Ssc_SBAT_Image[Ssc_SBAT_DataType_StartByte] == 0x03u) &&
            ((Ssc_SBAT_Image[Ssc_SBAT_DataType_StartByte + 1u] == 0x01u) || (Ssc_SBAT_Image[Ssc_SBAT_DataType_StartByte + 1u] == 0x04u));
}

/* PRQA S 3219 1*/ /* The function call will change in future tickets */
static boolean SSC_SBAT_ModIDSBAT(void){
    return (Ssc_SBAT_Image[Ssc_SBAT_ModuleID_StartByte + 1u] & 0x7Fu) == 0x5Bu; // ModID value spans over the lowest 7 bits
}



/**
 * @brief Setting the default values (0) in Ssc_SBAT_Image.
 *
 * @param void.
 */
static void SSC_SBAT_EraseSBATInRAM(void){
    uint16 i;
    for(i = 0u; i < Ssc_SBAT_Length; i++){
        Ssc_SBAT_Image[i] = 0u;
        SSC_NVM_SBAT_Block_FP.NvmRamBlock[i] = 0u;
    }
    /* Reset NewSBAT flag to ensure system state is consistent */
    Ssc_SBAT_V2_Data.SBI_NewSBAT_b = FALSE;

}

/**
 * @brief Get the subject name from signer info.
 *
 * @param SubjectName Pointer to the array where the subject name will be stored.
 */
static void SSC_SBAT_GetSubjectNamefromSignerInfo(uint8* SubjectName)
{
    uint8 i;
    // Get Subject name from Signer Info
    for (i = 0; i < Ssc_SBAT_SubjectName_Length; i++) {
        SubjectName[i] = Ssc_SBAT_Image[Ssc_SBAT_SignerInfo_StartByte + i];
    }
}
/**
 * @brief Get the DSA in the certificate ID from signer info.
 *
 * @return uint8 The DSA value in the certificate ID.
 */
static uint8 SSC_SBAT_GetDSAfromSignerInfo(void){

    // Get DSA in Certificate ID from Signer Info
    return  Ssc_SBAT_Image[Ssc_SBAT_SignerInfo_StartByte + Ssc_SBAT_DSA_StartByte]; /*plus 1 is byte 7 in Certificate ID*/
}

/**
 * @brief Compare two byte arrays.
 *
 * @param array1 Pointer to the first byte array.
 * @param array2 Pointer to the second byte array.
 * @param length Length of the byte arrays.
 * @return boolean Returns true if the two arrays are equal, false otherwise.
 */
static boolean SSC_SBAT_CompareEqual(const uint8* array1, const uint8* array2, uint8 length) {
    uint8 i;
    boolean ret = TRUE;
    for (i = 0; i < length; i++) {
        if (array1[i] != array2[i]) {
            ret = FALSE; // if have any item not equal, return FALSE
        }
    }

    return ret; //if all item is equal, return TRUE
}

/**
 * @brief Compare two byte arrays greater or equal.
 *
 * @param array1 Pointer to the first byte array.
 * @param array2 Pointer to the second byte array.
 * @param length Length of the byte arrays.
 * @return boolean Returns true if the array1 greater or equal array2
 */
static boolean SSC_SBAT_CompareGreaterOrEqual(const uint8* array1, const uint8* array2, uint8 length) {
    // Initialize result as true (assuming all elements are greater or equal)
    boolean result = TRUE;
    uint8 i ;
    // Iterate through the arrays
    for (i = 0; i < length; i++) {
        // Check if the current element in array1 is less than the corresponding element in array2
        if (array1[i] < array2[i]) {
            result = FALSE; // Found an element in array1 that is less than array2
            break; // Break from the loop
        }
    }

    // Return the result
    return result;
}

/**
 * @brief Get the Key NBID from signer info.
 *
 * @param KeyNBID Pointer to the array where the Key NBID will be stored.
 */
static void SSC_SBAT_GetKeyNBIDfromSignerInfo(uint8* KeyNBID) {
    uint8 i;
    for(i =0; i < Ssc_SBAT_KeyNBID_Length; i++)
    {
        KeyNBID[i]= Ssc_SBAT_Image[Ssc_SBAT_SignerInfo_StartByte + Ssc_SBAT_KeyNBID_StartByte + i];
    }
}


/**
 * @brief Check if the given DSA values are either 0 (SSC_SBAT_DSA_RSA2048_PKCS) or 3(SSC_SBAT_DSA_EDSA25519).
 *
 * This function checks the two provided DSA values to determine
 * if both are equal to 0 or 3, returning true if the condition
 * is met, and false otherwise.
 *
 * @param dsaValue1 The first DSA value to check.
 * @param dsaValue2 The second DSA value to check.
 * @return true if both values are 0 or 3, false otherwise.
 */
static boolean Ssc_SBAT_CheckDSAValid(uint8 dsaValue1, uint8 dsaValue2)
{
	return ((dsaValue1 == SSC_SBAT_DSA_RSA2048_PKCS) || (dsaValue1 == SSC_SBAT_DSA_EDSA25519)) && ((dsaValue2 == SSC_SBAT_DSA_RSA2048_PKCS) || (dsaValue2 == SSC_SBAT_DSA_EDSA25519));
}

/**
 * @brief Validate the RegionInfo block using HWIO SP interface.
 *
 * This function selects the valid CysInfoBlock (A or B based on Region_Info_Valid flag)
 * and calls the HWIO SP RegionInfo programming interface. It handles error reporting
 * and retry logic for RegionInfo validation in the APSRKP secure boot process.
 * If the region Info validation is not pending, no further calls to this function are necessary,
 * so there is no need to reset the Ssc_RegionInfo_RetryCnt counter.
 * @return Std_ReturnType
 *         - E_OK: Validation is successful
 *         - E_PENDING: Operation initiated successfully, waiting for completion
 *         - E_NOT_OK: Validation failed.
 */
static Std_ReturnType Ssc_ValidateRegionInfo(void)
{
    Std_ReturnType ret = E_NOT_OK; // Value indicating validation status
    uint32* regionInfo = NULL_PTR;
    ecy_hsm_GhsmCdd_PgrmgStatus HWIO_PgrmgStatus;
    static uint8 Ssc_RegionInfo_RetryCnt = 0u;

    /* Determine which CysInfoBlock to use based on validity */
    /* PRQA S 3305,0310 4 */ /* Cast Ssc_CysInfoBlock_Type* to uint32_t* to satisfy data type check */
    if(Ssc_APSRKP_StartMemoryAddress.CysInfoBlockA->CysRegionInfo.Region_Info_Valid == 0x55u) {
        regionInfo = (uint32*)Ssc_APSRKP_StartMemoryAddress.CysInfoBlockA;
    } else if(Ssc_APSRKP_StartMemoryAddress.CysInfoBlockB->CysRegionInfo.Region_Info_Valid == 0x55u) {
        regionInfo = (uint32*)Ssc_APSRKP_StartMemoryAddress.CysInfoBlockB;
    } else {
        /* No valid CysInfoBlock found - set the error */
        Ssc_Internal_ErrorHook(ERR_SSC_SBAT_REGION_INFO_NOT_VALID, 0u);
        ret = E_NOT_OK;
    }

    if(regionInfo != NULL_PTR) {
		/* [$Satisfies $SDD_SSC 602] *//* Requests the Security Peripheral to verify the provided Region Info */
        /* PRQA S 3305,0310 3 */ /* Cast uint8_t* to uint32_t* to satisfy data type check */
        (void)Rte_Call_RP_GHSM_SSC_SP_FSKA_GhsmCdd_OP_SetRegionInfo(
            regionInfo,
            (uint32*)Ssc_BootInfoBlock_StartMemoryAddress.BootInfoBlock->DefaultRegionalizedRootPublicKey0,
            &HWIO_PgrmgStatus);

        /* Check if the result indicates retry is needed */
		/* [$Satisfies $SDD_SSC 602] */
        if((HWIO_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_BUSY_OK) ||
           (HWIO_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_TIMEOUT) ||
           (HWIO_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_HOST_PROG_ACTIVE) ||
           (HWIO_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_FAIL) ||
           (HWIO_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_UNINITIALIZED))
        {
            /* [$Satisfies $SDD_SSC 603] */
            if(Ssc_RegionInfo_RetryCnt >= SSC_REGION_INFO_RETRY_CNT) {
                /* Exceeded retry count - set the error */
                Ssc_Internal_ErrorHook(ERR_SSC_SBAT_REGION_INFO_CNT_EXCEEDED, 0u);
                ret = E_NOT_OK;

            }
            else {
                /* Retry next time this function is called */
                Ssc_RegionInfo_RetryCnt++;
                ret = E_PENDING;
            }
        }
        else {
            /* Validation complete */
            ret = E_OK;


        }
    }

    return ret;
}

/**
 * @brief Retrieve the SBAT signature key.
 *
 * This function processes the signer information to retrieve the subject name,
 * DSA, Key NBID, and verifies the root signature using the public key.
 *
 * @return Std_ReturnType Returns E_OK if the retrieval and verification are successful,
 *                        or E_NOT_OK if there is an error.
 */
 /* [$Satisfies $SDD_SSC 584] [$Satisfies $SDD_SSC 112]*/
static Std_ReturnType SSC_GetSBATSignatureKey(void)
{
    uint8 SubjectName[16] = {0};// Array to hold the subject name
    uint8 KeyNBID[2] = {0};     // Array to hold the Key-NBID
    static const uint8 *Ssc_Root_Public_Key = NULL_PTR; // Pointer for the root public key
    Std_ReturnType ret = E_NOT_OK;  // Default return value indicating failure
	Std_ReturnType ret_readKeyNBDI; // Return value for KeyNBID read operation


    // Retrieve Subject Name from Boot Info and Signer Info blocks
    const uint8* blockSubjectName = SSC_SBAT_GetSubjectNamefromBlock(&Ssc_BootInfoBlock_StartMemoryAddress);
    SSC_SBAT_GetSubjectNamefromSignerInfo(SubjectName);

     /* Start processing the Signer Info */
    /* Verify if the retrieved Subject Name matches the stored Subject Name */
    if (TRUE == (SSC_SBAT_CompareEqual(SubjectName, blockSubjectName, Ssc_SBAT_SubjectName_Length)))
    {

        uint8 Ssc_SBAT_DSA_SignerInfo = SSC_SBAT_GetDSAfromSignerInfo();
        uint8 Ssc_SBAT_DSA_BootBlock = SSC_SBAT_GetDSAfromBlock(&Ssc_BootInfoBlock_StartMemoryAddress);
        /*Check DSA valid or not*/
        if (TRUE == Ssc_SBAT_CheckDSAValid(Ssc_SBAT_DSA_SignerInfo, Ssc_SBAT_DSA_BootBlock))
        {
            /* Ensure the DSA (Digital Signature Algorithm) matches between Signer Info and Block */
            if (SSC_SBAT_GetDSAfromSignerInfo() == SSC_SBAT_GetDSAfromBlock(&Ssc_BootInfoBlock_StartMemoryAddress))
            {
                /* Retrieve Key-NBID from Signer Info */
                SSC_SBAT_GetKeyNBIDfromSignerInfo(KeyNBID);

                /* Attempt to read KeyNBID from NvM Block */
                ret_readKeyNBDI = Rte_Call_RP_NvMService_KEY_NBID_ReadBlock(SSC_NVM_KEY_NBID_Block_FP.NvmRamBlock);

                /* Check if the KeyNBID block was read successfully */
                if (ret_readKeyNBDI == E_OK)
                {
                    /* Verify if the Key-NBID is greater than or equal to the stored value */
                    boolean comparationResult = SSC_SBAT_CompareGreaterOrEqual(KeyNBID, SSC_NVM_KEY_NBID_Block_FP.NvmRamBlock, Ssc_SBAT_KeyNBID_Length);

                    if (TRUE == comparationResult)
                    {
						/* Fetch the Root Public Key from the CysInfo Block */
            			Ssc_Root_Public_Key = Ssc_GetRootPublicKeyHash();

                        // Start verifying the Root Signature using the retrieved public key
                        ret = Ssc_ValidateSBATSignature_CsmHandler(Ssc_Root_Public_Key,
                                                                   Ssc_SBAT_SignerInfo_StartByte,
                                                                   Ssc_SBAT_SignerInfo_Validate_Length,
                                                                   Ssc_SBAT_RootSignature_StartByte);
                    }
                }
            }
        }
    }
    return ret;  // Return E_NOT_OK if any of the checks fail or if the signature validation fails
}

/******************************************************************************
* Function:   SSC_SBAT_WriteDIDNvM
* Desc:       Performs the Write operation into the Nvm of the Ssc_SBAT_Image.
* Inputs:     none
* Return:     none
******************************************************************************/
static void SSC_SBAT_WriteDIDNvM(void){
    /* [$Satisfies $SDD_SSC 585] */
    if (E_PENDING == Ssc_LastNvMRequestResult_SBAT_DID)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVM_SBAT_Block_FP,
                              ERR_SSC_NVM_SBAT_WRITE_FAIL,
                              &Ssc_LastNvMRequestResult_SBAT_DID);
    }

    if (E_PENDING != Ssc_LastNvMRequestResult_SBAT_DID)
    {
        Ssc_CopyRAMBuffer(Ssc_SBAT_Length , SSC_NVM_SBAT_Block_FP.NvmRamBlock, Ssc_SBAT_Image, FALSE);

        /* Request NvM_WriteBlock. */
        Ssc_NvmWriteBlock(&SSC_NVM_SBAT_Block_FP,
                          ERR_SSC_NVM_SBAT_WRITE_FAIL,
                          &Ssc_LastNvMRequestResult_SBAT_DID);
    }
}


/******************************************************************************
* Function:   Ssc_SBAT_Reset_SBI_MAC_Flag
* Desc:       Called from SscMain to reset the SBI MAC Flag.
* Inputs:     boolean-Init_SBI_MAC_Flag.
* Return:     none
******************************************************************************
[$Satisfies $SDD_SSC 432]
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
void Ssc_SBAT_Reset_SBI_MAC_Flag(boolean Init_SBI_MAC_Flag)
{
	SSC_WRITE_SECURE_RAM(SBI_MAC_Flag, Init_SBI_MAC_Flag);
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_MAC_Flag
* Desc:       Called from SscMain to check the SBI MAC Flag validity.
* Inputs:     none.
* Return:     boolean - SBI_MAC_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_MAC_Flag(void)
{
	/*[$Satisfies $SDD_SSC 116]*/
	return SBI_MAC_Flag;
}

/******************************************************************************
* Function:   Ssc_SBAT_Reset_SBI_Unlock_Flag
* Desc:       Called from SscMain to reset the SBI Unlock Flag.
* Inputs:     boolean-Init_SBI_Unlock_Flag.
* Return:     none
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
void Ssc_SBAT_Reset_SBI_Unlock_Flag(boolean Init_SBI_Unlock_Flag)
{
	SSC_WRITE_SECURE_RAM(SBI_Unlock_Flag, Init_SBI_Unlock_Flag);
}

/**
 * @brief Writes data for SSC DID F0F4 (if SBAT v1) or SSC DID E0B5 (if SBAT v2).
 *
 * This function is called by the RTE to start the SBAT validation.
 *
 * @param[in] Data Pointer to the data to write (const uint8).
 * @param[in,out] OpStatus Status of the operation (updated by function).
 * @param[out] ErrorCode Pointer to response code indicating success/failure.
 *
 * @return Std_ReturnType E_OK for success, E_NOT_OK for failure.
 */
/* PRQA S 1503 2*/ /* Called by the RTE */
/* PRQA S 3673 5*/ /* The Data is not set to const as the footprint is defined by RTE */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_DID_SBAT_WriteData(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data,
																		VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                        P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
/* [$Satisfies $SDD_SSC 569] */
    Std_ReturnType ret = E_NOT_OK;

    Rte_IrvWrite_RE_SSC_DID_SBAT_WriteData_EIRV_SSC_WriteValidationCondition((TRUE));
    switch (OpStatus)
    {
        case DCM_INITIAL:
        	ret = SSC_SBAT_HandleInitialRequest(Data, ErrorCode);
    		break;
        case DCM_PENDING:
        	ret = SSC_SBAT_HandlePendingRequest(ErrorCode);
        	break;
        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
        default:
            /* Nothing to do */
            break;
    }
    return ret;
}

/**
 * @brief Check if SBAT validation/ Region Info validation or NvM write operations are still in progress
 * @details This includes both validation state and pending NvM write operations.
 * @param none
 * @return boolean TRUE if any SBAT operation is in progress, FALSE otherwise
 */
static boolean Ssc_SBAT_AnyOperationInProgress(void){

    return (Ssc_SBAT_IsNvmInProgress() || Ssc_SBAT_Get_Validation_InProgress());
}

/**
 * @brief Check if NvM write operations are still in progress
 * @details This check any NvM block is under pending NvM write operations.
 * @param none
 * @return boolean TRUE if any NvM writing is in progress, FALSE otherwise
 */
static boolean Ssc_SBAT_IsNvmInProgress(void){
    /* Check if any NvM write operations are still pending */
    return ((Ssc_LastNvMRequestResult_SBI_NewSBAT == E_PENDING) ||
            (Ssc_LastNvMRequestResult_StoredCnt == E_PENDING) ||
            (Ssc_LastNvMRequestResult_IgnitionCnt == E_PENDING) ||
            (Ssc_LastNvMRequestResult_SBAT_DID == E_PENDING));
}

/**
 * @brief Handle initial SBAT write request
 * @details This function processes the initial DCM_INITIAL operation status for SBAT write.
 *          It first checks if any SBAT operations are in progress and rejects concurrent requests.
 *          If no operations are active, it copies the received data to RAM buffer and initiates NvM write operation.
 * @param[in] Data Pointer to the SBAT data received from diagnostic request
 * @param[out] ErrorCode Pointer to store the negative response code in case of error
 * @return Std_ReturnType
 *         - E_PENDING: Operation initiated successfully, waiting for completion
 *         - E_NOT_OK: Operation rejected due to concurrent operations in progress
 * @pre Data pointer must be valid and point to valid SBAT data
 * @post If E_PENDING: Ssc_SBAT_Image is populated with received data and NvM write operation is initiated
 * @post If E_NOT_OK: ErrorCode is set to DCM_E_CONDITIONSNOTCORRECT
 * @note This function implements concurrent operation protection to prevent race conditions
 */
 /* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Function used to protect against concurrent SBAT operations */
static Std_ReturnType SSC_SBAT_HandleInitialRequest(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data,
													P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    /*PRQA S 2981 1*//* The initialization in this case is useful in order to avoid undesired returned values */
    Std_ReturnType ret = E_NOT_OK;

	/* Check whether any operations are in progress */
	if (Ssc_SBAT_AnyOperationInProgress() == TRUE)
	{
		/* Another operation is in progress. Skip this request */
		ret = E_NOT_OK;
		*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
	}
	else
	{
		/* If the GHSM has been successfully completed, then start SBAT process */
		if ((boolean)SSC_GHSM_SP_INIT_RESULT_OK == Ssc_GetGHSMStatus())
		{
			if ((boolean)SSC_GHSM_SP_PROCESS_COMPLETION  == Ssc_GetGHSMCheckFinish())
		    {
				ret = SSC_SBAT_WriteImageAtInit(Data);
		    }
		}
		else
		{
			/* Skip SBAT Validation */
		    *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
		    ret = E_NOT_OK;
		}
		
    }

    return ret;
}

/**
 * @brief Handle SBAT write at DCM initial request
 * @details This function processes the initial DCM_INITIAL operation status for SBAT write.
 *          It copies the received data to RAM buffer and initiates NvM write operation.
 * @param[in] Data Pointer to the SBAT data received from diagnostic request
 * @return Std_ReturnType
 *         - E_PENDING: Operation initiated successfully, waiting for completion
 *         - E_NOT_OK: Operation failed (not returned in current implementation)
 * @pre Data pointer must be valid and point to valid SBAT data
 * @post Ssc_SBAT_Image is populated with received data
 * @post NvM write operation is initiated for SBAT block
 * @note This function always returns E_PENDING as it initiates asynchronous operations
 */
static Std_ReturnType SSC_SBAT_WriteImageAtInit(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    uint16 i;
    Std_ReturnType ret = E_PENDING;

    /* Populate the RAM Ssc_SBAT_Image with the Data received. */
    for (i = 0u; i < Ssc_SBAT_Length; i++)
    {
        Ssc_SBAT_Image[i] = Data[i];
    }

    Ssc_CopyRAMBuffer(Ssc_SBAT_Length, SSC_NVM_SBAT_Block_FP.NvmRamBlock, Ssc_SBAT_Image, FALSE);
    /* Request NvM_WriteBlock. */
    Ssc_NvmWriteBlock(&SSC_NVM_SBAT_Block_FP,
                      ERR_SSC_NVM_SBAT_WRITE_FAIL,
                      &Ssc_LastNvMRequestResult_SBAT_DID);

    return ret;
}

/**
 * @brief Handle pending SBAT write operations
 * @details This function manages the state machine for SBAT write operations during DCM_PENDING status.
 *          It coordinates between SBAT DID write, NewSBAT flag write, and completion phases.
 * @param[out] ErrorCode Pointer to DCM error code for negative responses
 * @return Std_ReturnType
 *         - E_OK: Operation completed successfully
 *         - E_PENDING: Operation still in progress
 *         - E_NOT_OK: Operation failed
 * @pre ErrorCode pointer must be valid
 * @post Write state is updated based on operation progress
 * @post ErrorCode is set appropriately for DCM response
 * @note Uses static state machine to track write progress
 */
static Std_ReturnType SSC_SBAT_HandlePendingRequest(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	/* [$Satisfies $SDD_SSC 569] */
	Std_ReturnType ret;

    switch (SSC_SBAT_GetWriteState()) {
        case SSC_SBAT_WRITE_SBAT_DID:
            ret = SSC_SBAT_ProcessSBATDIDWrite();
            break;
        case SSC_SBAT_WRITE_NEW_SBAT_FLAG:
            ret = SSC_SBAT_ProcessNewSBATFlagWrite();
            break;
        case SSC_SBAT_WRITE_COMPLETED:
            ret = SSC_SBAT_ProcessWriteCompletion();
            SSC_SBAT_ResetWriteContext();
            Rte_IrvWrite_RE_SSC_DID_SBAT_WriteData_EIRV_SSC_WriteValidationCondition((FALSE));
            *ErrorCode = 0u;
            break;
        case SSC_SBAT_WRITE_ERROR:
            /*Reach max retries or NvM not accepted the Write job*/
        default:
            SSC_SBAT_ResetWriteContext();
            ret = E_NOT_OK;
            *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
            break;
    }

    return ret;
}

/**
 * @brief Process SBAT DID write operation with retry mechanism
 * @details This function handles the writing of SBAT data to NvM with automatic retry logic.
 *          It manages NvM write status checking and implements retry mechanism for failed operations.
 * @return Std_ReturnType
 *         - E_OK: Write operation completed successfully (not returned in current implementation)
 *         - E_PENDING: Write operation in progress or retry initiated
 *         - E_NOT_OK: Write operation failed after maximum retries
 * @pre writeState and ErrorCode pointers must be valid
 * @post writeState transitions to SBAT_WRITE_NEW_SBAT_FLAG on success
 * @post ErrorCode set to DCM_E_CONDITIONSNOTCORRECT on maximum retry failure
 * @note Implements retry mechanism with maximum 3 attempts
 * @note Updates SBI_NewSBAT flag to TRUE on successful SBAT DID write
 */
static Std_ReturnType SSC_SBAT_ProcessSBATDIDWrite(void)
{
	/* [$Satisfies $SDD_SSC 569] */
    Std_ReturnType ret;

    if (Ssc_LastNvMRequestResult_SBAT_DID != E_PENDING)
    {
        /* If NvM_WriteBlock request is not accepted, move to SSC_SBAT_WRITE_ERROR state */
		SSC_SBAT_SetWriteState(SSC_SBAT_WRITE_ERROR);
    }
    else
    {
        /*If NvM_WriteBlock request is accepted , get the result of the Write Block function*/
        Ssc_NvmGetErrorStatus(&SSC_NVM_SBAT_Block_FP,
                              ERR_SSC_NVM_SBAT_WRITE_FAIL,
                              &Ssc_LastNvMRequestResult_SBAT_DID);

        /*if the writeBlock is successful*/
        if (Ssc_LastNvMRequestResult_SBAT_DID == E_OK)
        {
            Ssc_Sbat_WriteContext.isSbatDIDWritesuccessful = TRUE;
			/*Set SBI_NewSBAT flag to TRUE , start write into NvM*/
            Ssc_SBAT_V2_Data.SBI_NewSBAT_b = TRUE;

            Ssc_CopyRAMBuffer(sizeof(Ssc_SBAT_V2_Data.SBI_NewSBAT_b), SSC_NVM_SBINewSBAT_Block_FP.NvmRamBlock, (uint8 *)&Ssc_SBAT_V2_Data.SBI_NewSBAT_b, FALSE);

            /* Request NvM_WriteBlock of SBI_NewSBAT */
            Ssc_NvmWriteBlock(&SSC_NVM_SBINewSBAT_Block_FP,
                              ERR_SSC_NVM_SBI_NEWSBAT_WRITE_FAIL,
                              &Ssc_LastNvMRequestResult_SBI_NewSBAT);

            SSC_SBAT_SetWriteState(SSC_SBAT_WRITE_NEW_SBAT_FLAG);
        }
        /*if the writeBlock is still pending*/
        else if (Ssc_LastNvMRequestResult_SBAT_DID == E_NOT_OK)
        {
            /* If NvM_WriteBlock request is Failed,try to retry 3 times */
            if (Ssc_Sbat_WriteContext.sbatDIDWriteFailCount >= SSC_SBAT_MAX_WRITE_RETRIES)
            {
                SSC_SBAT_SetWriteState(SSC_SBAT_WRITE_ERROR);
            }
            else
            {
                /* If NvM_WriteBlock request is Failed,try to retry 3 times */
                Ssc_NvmWriteBlock(&SSC_NVM_SBAT_Block_FP,
                                  ERR_SSC_NVM_SBAT_WRITE_FAIL,
                                  &Ssc_LastNvMRequestResult_SBAT_DID);

                Ssc_Sbat_WriteContext.sbatDIDWriteFailCount++;
            }
        }
        else
        {
            /*Still pending write operation*/
        }

    }
	ret = E_PENDING;
    return ret;
}
/**
 * @brief Process NewSBAT flag write operation with retry mechanism
 * @details This function handles the writing of SBI_NewSBAT flag to NvM with automatic retry logic.
 *          It manages the second phase of SBAT write operation sequence.
 * @return Std_ReturnType
 *         - E_OK: Write operation completed successfully (not returned in current implementation)
 *         - E_PENDING: Write operation in progress or retry initiated
 *         - E_NOT_OK: Write operation failed after maximum retries
 * @pre writeState and ErrorCode pointers must be valid
 * @post writeState transitions to SBAT_WRITE_COMPLETED on success
 * @post ErrorCode set to DCM_E_CONDITIONSNOTCORRECT on maximum retry failure
 * @note Implements retry mechanism with maximum 3 attempts
 * @note Manages SBI_NewSBAT flag persistence in NvM
 */
static Std_ReturnType SSC_SBAT_ProcessNewSBATFlagWrite(void)
{
    /* [$Satisfies $SDD_SSC 569] */
    Std_ReturnType ret;

    if (Ssc_LastNvMRequestResult_SBI_NewSBAT != E_PENDING)
    {
        /* If NvM_WriteBlock request is not accepted, move to SSC_SBAT_WRITE_ERROR state */
		SSC_SBAT_SetWriteState(SSC_SBAT_WRITE_ERROR);
    }
    else
    {
        /*If NvM_WriteBlock request is accepted , get the result of the Write Block function*/
        Ssc_NvmGetErrorStatus(&SSC_NVM_SBINewSBAT_Block_FP,
                              ERR_SSC_NVM_SBI_NEWSBAT_WRITE_FAIL,
                              &Ssc_LastNvMRequestResult_SBI_NewSBAT);

        if (Ssc_LastNvMRequestResult_SBI_NewSBAT == E_OK)
        {
        	Ssc_Sbat_WriteContext.isNewSbatFlagWriteSuccessful = TRUE;
            /* NewSBAT flag write successful, move to completion state */
            SSC_SBAT_SetWriteState(SSC_SBAT_WRITE_COMPLETED);
        }
        /*if the writeBlock is still pending*/
        else if (Ssc_LastNvMRequestResult_SBI_NewSBAT == E_NOT_OK)
        {
            /* If NvM_WriteBlock request is Failed,try to retry 3 times */

            if (Ssc_Sbat_WriteContext.newSBATFlagWriteFailCount >= SSC_SBAT_MAX_WRITE_RETRIES)
            {
                SSC_SBAT_SetWriteState(SSC_SBAT_WRITE_ERROR);
            }
            else
            {
                /* If NvM_WriteBlock request is Failed,try to retry 3 times */
                Ssc_NvmWriteBlock(&SSC_NVM_SBINewSBAT_Block_FP,
                                  ERR_SSC_NVM_SBI_NEWSBAT_WRITE_FAIL,
                                  &Ssc_LastNvMRequestResult_SBI_NewSBAT);

                Ssc_Sbat_WriteContext.newSBATFlagWriteFailCount++;
            }
        }
        else
        {
            /*Still pending write operation*/
        }

    }
    ret = E_PENDING;
    return ret;
}
/**
 * @brief Process write completion and initiate SBAT validation
 * @details This function handles the final phase of SBAT write operation.
 *          It initiates the SBAT validation process after successful write completion.
 * @return Std_ReturnType
 *         - E_OK: Completion processing successful and validation initiated
 * @pre SBAT write operations must be completed successfully
 * @post SSC_SBAT_Validation_State set to the first validation state
 * @post SBAT validation process initiated via SSC_ValidationProcess()
 * @note This function always returns E_OK as it only initiates validation
 * @note Validation process runs asynchronously after this function returns
 */
static Std_ReturnType SSC_SBAT_ProcessWriteCompletion(void)
{
	Std_ReturnType ret = E_OK;

    /* Start SBAT validation process */
    /* Ensure Region Info runs before SBAT validation when APSRKP + SecureBoot enabled,
     * but only once per power-up. */
    if(Ssc_RegionInfoValidationDone == FALSE) {
        SSC_SBAT_Validation_State = SSC_PreSBATValidation_RegionInfo;
    } else {
        SSC_SBAT_Validation_State = SSC_SBAT_Validation_Init;
    }
    SSC_ValidationProcess();

    return ret;
}

/**
 * @brief Reads data for SSC DID F0F4 (if SBAT v1) or SSC DID E0B5 (if SBAT v2).
 *
 * This function is called by the RTE to read SBAT from NvM update the Data.
 *
 * @param[in] Data Pointer to the data to fill (uint8*).
 * @param[in,out] OpStatus Status of the operation (updated by function).
 * @return Std_ReturnType E_OK for success, E_NOT_OK for failure.
 */
/* PRQA S 1503 2*/ /* Called by the RTE */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_DID_SBAT_ReadData(
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data){
    /* [$Satisfies $SDD_SSC 601] */
    uint16 i;
    Std_ReturnType ret = E_NOT_OK;

    switch (OpStatus){
        case DCM_INITIAL:
        case DCM_PENDING:
            /* Populate the Data with the SBAT NvM image. */
            for(i = 0u; i < Ssc_SBAT_Length; i++){
                Data[i] = SSC_NVM_SBAT_Block_FP.NvmRamBlock[i];
            }
            ret = E_OK;
            break;
        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
        default:
            /* Nothing to do */
            break;
    }
    return ret;
}

/**
 * @brief Implementation of the ConditionCheckRead operation for DID 0xE0B5 and 0xF0F4.
 *
 * This function checks the conditions for reading SBAT data identifiers.
 *
 * @param[in] OpStatus Status of current diagnostic operation.
 * @param[out] ErrorCode Parameter for sending NRCs.
 * @return Std_ReturnType E_OK for success.
 */
/* PRQA S 1503 2 */ /* Called by the RTE */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_DID_SBAT_ConditionCheckRead(
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	SUM_PARAM_UNUSED(OpStatus);
    /* No specific condition to be checked. */
	*ErrorCode = 0;
	return E_OK;
}

/***********************************************************************************
 * Function name    : Ssc_HandlerCSMReturnValue
 * Description      : This function handles the return type of the CSM call.
 * Parameter in     : retValPreviousOperation: return value of the previous CSM operation
 * Parameter in\out : skipNextCall: ptr that indicate if the next operation shall be skipped
 * Return value  : none
 ************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_HandlerCSMReturnValue(CONST(Std_ReturnType, AUTOMATIC) retValPreviousOperation,
                                                                        P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) skipNextCall){

    Std_ReturnType ret = E_OK;

    if(retValPreviousOperation != E_OK){

        *skipNextCall = TRUE;

        if(retValPreviousOperation == SSC_CRYPTO_E_BUSY){
            ret = E_PENDING;
        }else{
            ret = E_NOT_OK;
        }
    }

    return ret;
}

/***********************************************************************************
 * Function name : Ssc_Retrieve_SignatureLength_KeyLength_from_SignatureInfo
 * Description   : This function populate the value of Key and Signature Length w.r.t.
 *                 the DSA (in CerticateID Info) value receieved in the Signature Info block.
 *
 *                 Please, take into account that this function assume that the DSA is valid
 *                 since this occours after the DSA validation.
 *
 * Parameter in/out : Ssc_SBAT_SignatureValidation_Length: Signature Validation Length
 * Parameter in/out : Ssc_SBAT_PublicKey_Length: Public Key Length
 * Return value  : none
 ************************************************************************************/
static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_Retrieve_SignatureLength_KeyLength_from_SignatureInfo(P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) Ssc_SBAT_SignatureValidation_Length,
                                                                                               P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) Ssc_SBAT_PublicKey_Length){
    /* [$Satisfies $SDD_SSC 576] */
    /* Check if the DSA tell us to use RSA2048 PKCS v1.5 or EDSA25519. */
    if(Ssc_SBAT_Image[Ssc_SBAT_SignerInfo_StartByte + Ssc_SBAT_SubjectName_Length + 1u] == SSC_SBAT_DSA_RSA2048_PKCS){
        *Ssc_SBAT_SignatureValidation_Length = 256u;
        *Ssc_SBAT_PublicKey_Length = 256u;
    } else if(Ssc_SBAT_Image[Ssc_SBAT_SignerInfo_StartByte + Ssc_SBAT_SubjectName_Length + 1u] == SSC_SBAT_DSA_EDSA25519){
        *Ssc_SBAT_SignatureValidation_Length = 64u;
        *Ssc_SBAT_PublicKey_Length = 32u;
    }else{
        /* Empty statement. */
    }
}

/***********************************************************************************
 * Function name : Ssc_ValidateSBATSignature
 * Description   : This function is called during SBAT Validation process in order to
 *                 validate its signature.
 * Parameter in  : none
 * Parameter out : value's of the overall process.
 * Return value  : E_OK: the process is executed properly
 *                 E_PENDING: the Csm is busy in some operation.
 *                 E_NOT_OK: the Csm fails some operation.
 ************************************************************************************/
/* PRQA S 3219 1 # This function will be called in the future during the SBAT Validation process. */
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_ValidateSBATSignature(void){

    return Ssc_ValidateSBATSignature_CsmHandler((uint8 *)&Ssc_SBAT_Image[Ssc_SBAT_PublicKey_StartByte], Ssc_SBAT_PayloadToCheck_StartByte, Ssc_SBAT_PayloadToCheck_Length, Ssc_SBAT_Signature_StartByte);

}

/***********************************************************************************
 * Function name : Ssc_ValidateSBATSignature_CsmHandler
 * Description   : This function handles directly the request to the Csm.
 * Parameter in  : Ssc_Ptr_KeyValue: pointer to the KeyValue
 * Parameter in  : Ssc_StartingPositionPayloadToValidate: index in the Ssc_SBAT_Image
 *                 buffer of the payload to validate.
 * Parameter in  : Ssc_PayloadToValidate_Length: length of the payload to validate
 * Parameter in  : Ssc_StartingPositionSignature: index in the Ssc_SBAT_Image buffer
 *                 of the signature.
 * Parameter out : none
 * Return value  : E_OK: the process is executed properly
 *                 E_PENDING: the Csm is busy in some operation.
 *                 E_NOT_OK: the Csm fails some operation.
 ************************************************************************************/
/* [$Satisfies $SDD_SSC 575] */
/* PRQA S 3219 1 # This function will be called in the future during the SBAT Validation process. */
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_ValidateSBATSignature_CsmHandler(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Ssc_Ptr_KeyValue,
                                                                                    CONST(uint16, AUTOMATIC) Ssc_StartingPositionPayloadToValidate,
                                                                                    CONST(uint16, AUTOMATIC) Ssc_PayloadToValidate_Length,
                                                                                    CONST(uint16, AUTOMATIC) Ssc_StartingPositionSignature){

    Std_ReturnType ret;
    Crypto_VerifyResultType validationResult;
    boolean skipCall = FALSE;

    uint32 Ssc_SBAT_SignatureValidation_Length = 0u;
    uint32 Ssc_SBAT_PublicKey_Length = 0u;

    /* Retrieve the key's and signature's length w.r.t. DSA present in the Signature Info Block.*/
    Ssc_Retrieve_SignatureLength_KeyLength_from_SignatureInfo(&Ssc_SBAT_SignatureValidation_Length, &Ssc_SBAT_PublicKey_Length);

    /* Set the value of the Key handled by CSM. */
    ret = Rte_Call_RP_SSC_Csm_KeyElement_SBAT_SignatureValidation_KeyElementSet( Ssc_SBAT_KeyElementId,
        Ssc_Ptr_KeyValue,
        Ssc_SBAT_PublicKey_Length);
    /* Check return value of the previous operation. */
    ret = Ssc_HandlerCSMReturnValue(ret, &skipCall);

    if(skipCall == FALSE){

        /* Set validity of the Key to the CSM. */
        ret = Rte_Call_RP_SSC_Csm_KeyElement_SBAT_SignatureValidation_KeySetValid();

        /* Check return value of the previous operation. */
        ret = Ssc_HandlerCSMReturnValue(ret, &skipCall);
    }

    if(skipCall == FALSE){
        /* [$Satisfies $SDD_SSC 574] */
        /* Call to CSM to understand if the signature is valid. */
        ret = Rte_Call_RP_SSC_CsmSignatureValidation_SignatureVerify((uint8 *)&Ssc_SBAT_Image[Ssc_StartingPositionPayloadToValidate],
                                                                    Ssc_PayloadToValidate_Length,
                                                                    (uint8 *)&Ssc_SBAT_Image[Ssc_StartingPositionSignature],
                                                                    Ssc_SBAT_SignatureValidation_Length,
                                                                    &validationResult);

        /* Check return value of the previous operation. */
        ret = Ssc_HandlerCSMReturnValue(ret, &skipCall);

        if(validationResult == CRYPTO_E_VER_NOT_OK){
            ret = E_NOT_OK;
        }
    }

    return ret;

}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_Validation_InProgress
* Desc:       Checks if the validation is in progress.
* Inputs:     none.
* Return:     boolean.
******************************************************************************
[$Satisfies $SDD_SSC 114]
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_Validation_InProgress(void)
{
	return ((SSC_SBAT_Validation_State != SSC_SBAT_Validation_Done) && (SSC_SBAT_Validation_State != SSC_SBAT_Validation_Init)
	 && (SSC_SBAT_Validation_State != SSC_PreSBATValidation_RegionInfo)
     );
}

/*
******************************************************************************
* Function:   Ssc_SBAT_Get_SBI_Unlock_Flag
* Desc:       Called from SscMain to check the SBI Unlock Flag validity.
* Inputs:     none.
* Return:     boolean - SBI_Unlock_Flag.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
boolean Ssc_SBAT_Get_SBI_Unlock_Flag(void)
{
	/*[$Satisfies $SDD_SSC 116]*/
	return SBI_Unlock_Flag;
}

/******************************************************************************
 * Function name   : Ssc_SBAT_Is_Status_Valid
 * Description     : Returns TRUE if the SBAT validation status is SBAT_VALID.
 * Return value    : TRUE  - SBAT validation passed
 *                   FALSE - SBAT not validated or validation failed
 *****************************************************************************/
/* PRQA S 1532 1*/ /*This function is called in Sum_Ssc_XcpHandling file */
boolean Ssc_SBAT_Is_Status_Valid(void)
{
    return (Ssc_SBAT_V2_Status == SBAT_VALID) ? TRUE : FALSE;
}
/*******************************************************************************
* Function:   Ssc_Update_UnlockLevelsOpened_Flags
* Desc:       Update the related flags to UnlockLevelsOpened Table when SBAT Validation is completed
* Inputs:     void.
* Return:     void.
*******************************************************************************/
/* PRQA S 3219 3*/ /* This function is used in other configuration. */
/*[$Satisfies $SDD_SSC 476]*/
#pragma PRQA_MESSAGES_OFF 4340, 4394 // GB4001 GUID: CYS-SecAcc186fa60_650 / CR 3165172 for each flags
static void Ssc_Update_UnlockLevelsOpened_Flags(void)
{
	/* Mapping each bit of SBI_Unlock_Levels for each flag when SBA ticket is valid
	 * otherwise, the value of the flags will be FALSE because SBI_Unlock_Levels is set to 0x0000
	 * */
	SSC_UNLOCK_RAM();
	SBI_Service_Unlock_Flag = (boolean)((SBI_Unlock_Levels & (uint16)1u));/*bit 0*/
	SBI_Plant_Unlock_Flag = (boolean)((SBI_Unlock_Levels & (uint16)2u) >> 1u);/*bit 1*/
	SBI_OTA_Unlock_Flag = (boolean)((SBI_Unlock_Levels & (uint16)4u) >> 2u);/*bit 2*/
	SBI_Eng_Unlock_Flag = (boolean)((SBI_Unlock_Levels & (uint16)8u) >> 3u);/*bit 3*/
	SBI_RemDiag_Unlock_Flag = (boolean)((SBI_Unlock_Levels & (uint16)16u) >> 4u);/*bit 4*/
	SBI_Supplier_Unlock_Flag = (boolean)((SBI_Unlock_Levels & (uint16)32u) >> 5u);/*bit 5*/
	SSC_LOCK_RAM();
}
/***********************************************************************************
 * Function name    : Ssc_Util_SBATv2_Verf_BIS_A
 * Description      : This function verifies the SBAT version for condition A.
 * Parameter in     : Ssc_SBAT_in : A structure containing SBAT data to be verified.
 * Return value     : A uint8 value indicating the verification status for condition A.
 ************************************************************************************/
static uint8 Ssc_Util_SBATv2_Verf_BIS_A(const Ssc_SBAT_V2_DataType *Ssc_SBAT_in)
{
    uint8 rtn_u8;

    if (
        (Ssc_SBAT_in->SBI_NewSBAT_b == FALSE) ||
        (Ssc_SBAT_in->Option_OneTime_u8 == SSC_SBAT_V2_VERIF_BOOL_FALSE) ||
        (Ssc_SBAT_in->SBAT_CreateCount_u32 > Ssc_SBAT_in->SBI_StoreCount_u32))
    {

        if (Ssc_SBAT_in->SBAT_ExpirationCount_u32 == 0UL)
        {
            rtn_u8 = SSC_SBAT_V2_SECVER_BIS_000C;
        }
        else
        {
            rtn_u8 = SSC_SBAT_V2_SECVER_BIS_000B;
        } /* endif */
    }
    else
    {
        // BIS is 0x000A
        rtn_u8 = SSC_SBAT_V2_VERIF_COMPLETED;
        Ssc_SBAT_V2_Status = SBAT_CONDITION_CHECK_FAILED;
    } /* endif */

    return rtn_u8;
}

/***********************************************************************************
 * Function name    : Ssc_Util_SBATv2_Verf_BIS_B
 * Description      : This function verifies the SBAT version for condition B.
 * Parameter in     : Ssc_SBAT_in : A structure containing SBAT data to be verified.
 * Return value     : A uint8 value indicating the verification status for condition B.
 ************************************************************************************/
static uint8 Ssc_Util_SBATv2_Verf_BIS_B(const Ssc_SBAT_V2_DataType *Ssc_SBAT_in)
{
    uint8 rtn_u8;

    if (
        (Ssc_SBAT_in->SBAT_ExpirationCount_u32 < Ssc_SBAT_in->SBI_BoCount_u32) ||
        (Ssc_SBAT_in->BOSecCounterValidFlag_b == FALSE))
    {
        // BIS is 0x000B
        rtn_u8 = SSC_SBAT_V2_VERIF_COMPLETED;
        Ssc_SBAT_V2_Status = SBAT_CONDITION_CHECK_FAILED;
    }
    else
    {
        rtn_u8 = SSC_SBAT_V2_SECVER_BIS_000C;
    } /* endif */

    return rtn_u8;
}

/***********************************************************************************
 * Function name    : Ssc_Util_SBATv2_Verf_BIS_C
 * Description      : This function verifies the SBAT version for condition C.
 * Parameter in     : Ssc_SBAT_in : A structure containing SBAT data to be verified.
 * Return value     : A uint8 value indicating the verification status for condition C.
 ************************************************************************************/
static uint8 Ssc_Util_SBATv2_Verf_BIS_C(const Ssc_SBAT_V2_DataType *Ssc_SBAT_in)
{
    uint8 rtn_u8;

    if (
        ((Ssc_SBAT_in->rtn_mec_en == E_OK) &&
         (Ssc_SBAT_in->MEC_u8 == 0U)) &&
        (Ssc_SBAT_in->Option_EqMEC_u8 == SSC_SBAT_V2_VERIF_BOOL_TRUE))
    {
        /* BIS is 0x000C */
        rtn_u8 = SSC_SBAT_V2_VERIF_COMPLETED;
        Ssc_SBAT_V2_Status = SBAT_CONDITION_CHECK_FAILED;
    }
    else
    {
        rtn_u8 = SSC_SBAT_V2_SECVER_BIS_000D;
    } /* endif */

    return rtn_u8;
}

/***********************************************************************************
 * Function name    : Ssc_Util_SBATv2_Verf_BIS_D
 * Description      : This function verifies the SBAT version for condition D.
 * Parameter in     : Ssc_SBAT_in : A structure containing SBAT data to be verified.
 * Return value     : A uint8 value indicating the verification status for condition D.
 ************************************************************************************/
static uint8 Ssc_Util_SBATv2_Verf_BIS_D(const Ssc_SBAT_V2_DataType *Ssc_SBAT_in)
{
    uint8 rtn_u8;

    if (
        ((Ssc_SBAT_in->rtn_mec_en == E_OK) &&
         (Ssc_SBAT_in->MEC_u8 > 0U)) &&
        (Ssc_SBAT_in->Option_LgrMEC_u8 == SSC_SBAT_V2_VERIF_BOOL_TRUE))
    {
        /* BIS is 0x000D */
        rtn_u8 = SSC_SBAT_V2_VERIF_COMPLETED;
        Ssc_SBAT_V2_Status = SBAT_CONDITION_CHECK_FAILED;
    }
    else
    {
        rtn_u8 = SSC_SBAT_V2_SECVER_BIS_000E;
    } /* endif */

    return rtn_u8;
}

/***********************************************************************************
 * Function name    : Ssc_Util_SBATv2_Verf_BIS_E
 * Description      : This function verifies the SBAT version for condition E.
 * Parameter in     : Ssc_SBAT_in : A structure containing SBAT data to be verified.
 * Return value     : A uint8 value indicating the verification status for condition E.
 ************************************************************************************/
static uint8 Ssc_Util_SBATv2_Verf_BIS_E(const Ssc_SBAT_V2_DataType *Ssc_SBAT_in)
{
    uint8 rtn_u8;

    if (
        (Ssc_SBAT_in->SBAT_Erase_IgnitionCount_u16 > 0U) &&
        (Ssc_SBAT_in->SBI_Ignition_Count_u16 == 0U) &&
        (Ssc_SBAT_in->SBI_NewSBAT_b == FALSE))
    {
        /* BIS is 0x000E */
        rtn_u8 = SSC_SBAT_V2_VERIF_COMPLETED;
        Ssc_SBAT_V2_Status = SBAT_CONDITION_CHECK_FAILED;
    }
    else
    {
        rtn_u8 = SSC_SBAT_V2_BOOTLOADER_PART_AB;
    } /* endif */

    return rtn_u8;
}
/***********************************************************************************
 * Function name    : SSC_SBAT_SecurityControlVerification
 * Description      : This function controls and verifies SBAT security by
 *                    executing initialization of SBAT data and performing security
 *                    verification steps.
 * Parameter in     : none
 * Return value     : none
 ************************************************************************************/
 /* [$Satisfies $SDD_SSC 595] */
static void SSC_SBAT_SecurityControlVerification(void)
{
	// Start with the first verification step
    uint8 Ssc_SBATv2_verif_stp_id_u8 = SSC_SBAT_V2_SECVER_BIS_000A;

    // the function call to initialize all data
    Ssc_SBAT_V2_InitializeData(&Ssc_SBAT_V2_Data);

    // Execute the verification steps
    Ssc_SBAT_V2_ExecuteVerificationSteps(&Ssc_SBAT_V2_Data, &Ssc_SBATv2_verif_stp_id_u8);

}

/**
 * @brief Initialize SBAT V2 data from both NvM and SBAT Image
 * @param sbatV2Data Pointer to SBAT V2 data structure to initialize
 */
static void Ssc_SBAT_V2_InitializeData(Ssc_SBAT_V2_DataType *sbatV2Data)
{

    /*Initialize from NvM*/
    sbatV2Data->SBI_BoCount_u32 = Ssc_sbat_get_32bit_ramblock(ssc_NVM_SBIBO_Counter_Block_FP.NvmRamBlock, TRUE);
    sbatV2Data->SBI_StoreCount_u32 = Ssc_sbat_get_32bit_ramblock(SSC_NVM_SBIStoreCount_Block_FP.NvmRamBlock, TRUE);
    sbatV2Data->SBI_Ignition_Count_u16 = Ssc_sbat_get_16bit_ramblock(SSC_NVM_SBIIgnitionCount_Block_FP.NvmRamBlock, TRUE);

    sbatV2Data->SBI_NewSBAT_b = (SSC_NVM_SBINewSBAT_Block_FP.NvmRamBlock[0U] == 1U);
    SSC_WRITE_SECURE_RAM(sbatV2Data->BOSecCounterValidFlag_b, (SSC_NVM_SBIBOSecCounterValid_Block_FP.NvmRamBlock[0U] == 1U));

    /*Initialize from SBAT Image */
    sbatV2Data->SBAT_CreateCount_u32 = Ssc_sbat_get_32bit_ramblock(&Ssc_SBAT_Image[Ssc_SBAT_CreationCount_StartByte], TRUE);
    sbatV2Data->SBAT_ExpirationCount_u32 = Ssc_sbat_get_32bit_ramblock(&Ssc_SBAT_Image[Ssc_SBAT_ExpirationCount_StartByte], TRUE);

    sbatV2Data->Option_OneTime_u8 = SSC_DID_E0B5_Get_Option_OneTime_VAL(Ssc_SBAT_Image);
    sbatV2Data->Option_EqMEC_u8 = SSC_DID_E0B5_Get_Option_EqMEC_VAL(Ssc_SBAT_Image);
    sbatV2Data->Option_LgrMEC_u8 = SSC_DID_E0B5_Get_Option_LgrMEC_VAL(Ssc_SBAT_Image);
    sbatV2Data->SBAT_Erase_IgnitionCount_u16 = Ssc_sbat_get_16bit_ramblock(&Ssc_SBAT_Image[Ssc_SBAT_EraseIgnitionCount_StartByte], TRUE);

    // Read MEC from RTE
    sbatV2Data->rtn_mec_en = Rte_Read_SUM_SSC_IVNA_RP_MECData_GetMec(&(sbatV2Data->MEC_u8));
}

/***********************************************************************************
 * Function name    : Ssc_SBAT_V2_ExecuteVerificationSteps
 * Description      : This function executes verification steps for SBAT V2.
 * Parameter in     : sbatV2Data : The SBAT V2 data to be used for verification steps.
 * Parameter in\out : stepId     : Pointer to the current verification step ID,
 *                          which will be updated based on the results.
 * Return value     : none
 ************************************************************************************/
static void Ssc_SBAT_V2_ExecuteVerificationSteps(const Ssc_SBAT_V2_DataType *sbatV2Data, uint8 *stepId)
{
    // Array of function pointers for each verification step in SBAT
    const Ssc_SBATv2_ver_stp Ssc_SBATv2_stps[] = {
        &(Ssc_Util_SBATv2_Verf_BIS_A),
        &(Ssc_Util_SBATv2_Verf_BIS_B),
        &(Ssc_Util_SBATv2_Verf_BIS_C),
        &(Ssc_Util_SBATv2_Verf_BIS_D),
        &(Ssc_Util_SBATv2_Verf_BIS_E)};
    // Loop through the verification steps until completion or a special condition is met
    while (*stepId != SSC_SBAT_V2_VERIF_COMPLETED)
    {
        // If the current step indicates a special bootloader condition, exit the loop
        if (*stepId == SSC_SBAT_V2_BOOTLOADER_PART_AB)
        {
			/*Secureboot supported*/
            SSC_SBAT_Security_Control_Verification_PartB();
        	break;
        }

        /*Execute the current verification step function and
        Update the verification step ID based on the result of the function*/
        *stepId = Ssc_SBATv2_stps[*stepId](sbatV2Data);
    }
}

/***********************************************************************************
 * Function name    : SSC_SBAT_Security_Control_Verification_PartB
 * Description      : This function performs part B of the SBAT Security Control
 *                    Verification by checking the conditions and setting the status
 *                    accordingly.
 * Parameter in     : none
 * Return value     : none
 ************************************************************************************/
 /* [$Satisfies $SDD_SSC 596] */
 /* PRQA S 3219 1*/ /* This function is used or not depends on SBAT configuration */
static void SSC_SBAT_Security_Control_Verification_PartB(void)
{
    // Declare a variable to hold programming status for SBAT
    ecy_hsm_GhsmCdd_PgrmgStatus Ssc_SP_SBAT_PgrmgStatus;

    // Declare a variable to hold the SBAT status
    ecy_hsm_GhsmCdd_SbatStatus Ssc_SP_SBAT_SBATStatus;

    // Initialize the validity flag to FALSE
    boolean isValid = FALSE;

    // Call the verification function and pass the start address data and programming status
    /* PRQA S 3305,0310 1*/ /* Cast uint8_t* to uint32_t* to satisfy data type check */
    (void)Rte_Call_RP_GHSM_SSC_SP_SBAT_GhsmCdd_OP_VerifySbat((uint32 *)&Ssc_SBAT_Image[Ssc_SBAT_ModuleID_StartByte], &Ssc_SP_SBAT_PgrmgStatus);

    // Check if the command state indicates either an incomplete or complete command
    if ((Ssc_SP_SBAT_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_BUSY_OK) ||
        (Ssc_SP_SBAT_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_COMPLETE))
    {
        // Loop until the command is either not pending or complete
        do
        {
            // Call to get the current programming status
            (void)Rte_Call_RP_GHSM_SSC_HWIO_SP_GhsmCdd_OP_GetPgrmgStatus(&Ssc_SP_SBAT_PgrmgStatus);
        } while ((Ssc_SP_SBAT_PgrmgStatus.cmdState == (uint8)SSC_GHSM_SP_CMD_STATE_BUSY_OK) &&
                 (Ssc_SP_SBAT_PgrmgStatus.pgrmgStatus != (uint16)SSC_GHSM_SP_ERR_HSM_TIMEOUT));

        // Check the final command state after exiting the loop
        if ((Ssc_SP_SBAT_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_FREE) ||
            (Ssc_SP_SBAT_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_COMPLETE))
        {
            // Call to get the hardware verification status
            (void)Rte_Call_RP_GHSM_SSC_SP_SBAT_GhsmCdd_OP_GetSbatVerifyStatus(&Ssc_SP_SBAT_SBATStatus);
            // Determine validity based on the SBAT status
            isValid = (Ssc_SP_SBAT_SBATStatus.sbatStatus == (uint16)SSC_GHSM_SP_VALID_STATUS);
        }
    }

    // Set the global status based on the result of validity check
    Ssc_SBAT_V2_Status = (isValid) ? SBAT_VALID : SBAT_INVALID;
}
/***********************************************************************************
 * Function name    : SSC_DID_E0B5_Get_Option_OneTime_VAL
 * Description      : This function retrieves the One-Time option value from the
 *                    provided byte array.
 * Parameter in     : const uint8_t *x - pointer to the byte array.
 * Return value     : uint8_t - One-Time option value (0 or 1).
 ************************************************************************************/
static uint8 SSC_DID_E0B5_Get_Option_OneTime_VAL(const uint8 *SBATImage) {
    return (uint8)((SBATImage[69U] & 1U));
}

/***********************************************************************************
 * Function name    : SSC_DID_E0B5_Get_Option_EqMEC_VAL
 * Description      : This function retrieves the EqMEC option value from the
 *                    provided byte array.
 * Parameter in     : const uint8_t *x - pointer to the byte array.
 * Return value     : uint8_t - EqMEC option value (0 or 1).
 ************************************************************************************/
static uint8 SSC_DID_E0B5_Get_Option_EqMEC_VAL(const uint8 *SBATImage) {
    return (uint8)(((SBATImage[69U] >> 1U) & 1U));
}

/***********************************************************************************
 * Function name    : SSC_DID_E0B5_Get_Option_LgrMEC_VAL
 * Description      : This function retrieves the LgrMEC option value from the
 *                    provided byte array.
 * Parameter in     : const uint8_t *x - pointer to the byte array.
 * Return value     : uint8_t - LgrMEC option value (0 or 1).
 ************************************************************************************/
static uint8 SSC_DID_E0B5_Get_Option_LgrMEC_VAL(const uint8 *SBATImage) {
    return (uint8)(((SBATImage[69U] >> 2U) & 1U));
}
/**
 * @brief Check the BIS and execute appropriate actions.
 *
 * This function checks the BIS (Battery Identification Status) value and performs the following:
 * 1. If the BIS status equals `SSC_NO_SBAT` (0x0000), it updates the `SSC_SBAT_Validation_State` to
 *    trigger the execution of `SSC_GetSBATSignatureKey`.
 * 2. If the BIS status equals `SSC_VALID` (0x0080):
 *    - For SBAT version 2 support, it processes the `SBI_NewSBAT` flag using the function `SSC_ProcessNewSBAT_Seq`.
 *    - Otherwise, it does nothing.
 * 3. If the BIS status is not valid (any other value), it returns `E_NOT_OK` to indicate failure.
 *
 * @return Std_ReturnType
 *         - `E_OK` if BIS status handling is successful.
 *         - `E_NOT_OK` if an invalid BIS status is encountered.
 */
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_CheckBIS_Status(void)
{
	/* [$Satisfies $SDD_SSC 586] */
    Std_ReturnType ret = E_OK;
	/* Check if BIS = 0x0000 */
	if (Ssc_SBAT_V2_Status == SBAT_CONDITION_CHECK_FAILED)
	{
		/* Set the SSC_SBAT_Validation_State to execute the SSC_GetSBATSignatureKey */
        SSC_SBAT_Validation_State = SSC_SBAT_Validation_GetSignerInfo;

	}
	/* Check if BIS = 0x0080 */
	else if (Ssc_SBAT_V2_Status == SBAT_VALID)
	{
		/* Process the check SBI_NewSBAT flag status */
		SSC_ProcessNewSBAT_Seq();
		SSC_SBAT_Validation_State = SSC_SBAT_Validation_Done;
	}
	else
	{
		/* Return to erase SBAT in RAM */
		ret = E_NOT_OK;


	}
	return ret;
}


/**
 * @brief Handle the writing of the SBI_NewSBAT parameter to NvM.
 *
 * This function manages the writing of the `SBI_NewSBAT` parameter to the Non-volatile Memory (NvM).
 * It ensures that the ignition count is updated and safely stored in the NvM. The function performs the following steps:
 *
 * 1. If the last NvM request result (`Ssc_LastNvMRequestResult_IgnitionCnt`) is still `E_PENDING`:
 *    - Calls `Ssc_NvmGetErrorStatus` to check the error status of the NvM operation for the `SSC_NVM_SBINewSBAT_Block_FP`.
 *    - The error status is also reported through the parameter `Ssc_LastNvMRequestResult_SBI_NewSBAT`.
 *
 * 2. If the last NvM request result (`Ssc_LastNvMRequestResult_IgnitionCnt`) is no longer `E_PENDING`:
 *    - Copies the current `SBAT_Erase_IgnitionCount_u16` value into the RAM buffer of the `SSC_NVM_SBINewSBAT_Block_FP`
 *      using `Ssc_CopyRAMBuffer`.
 *    - Initiates an NvM write operation by calling `Ssc_NvmWriteBlock` to store the updated ignition count value in non-volatile memory.
 *
 * This function ensures that the `SBI_NewSBAT` is correctly synchronized and stored in NvM for reliable operation.
 */
static void SSC_WriteSBI_NewSBAT(void)
{
	/* [$Satisfies $SDD_SSC 588] */
    if (E_PENDING == Ssc_LastNvMRequestResult_SBI_NewSBAT)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVM_SBINewSBAT_Block_FP,
                                ERR_SSC_NVM_SBI_NEWSBAT_WRITE_FAIL,
                                &Ssc_LastNvMRequestResult_SBI_NewSBAT);
        if (E_OK == Ssc_LastNvMRequestResult_SBI_NewSBAT)
        {
            /* write done, no need to write again */
            Ssc_WriteRequested_SBI_NewSBAT = FALSE;
        }
    }

    if ((E_PENDING != Ssc_LastNvMRequestResult_SBI_NewSBAT) && (TRUE == Ssc_WriteRequested_SBI_NewSBAT))
    {
        Ssc_CopyRAMBuffer(sizeof(Ssc_SBAT_V2_Data.SBI_NewSBAT_b) , SSC_NVM_SBINewSBAT_Block_FP.NvmRamBlock, (uint8*)&Ssc_SBAT_V2_Data.SBI_NewSBAT_b, FALSE);

        /* Request NvM_WriteBlock. */
        Ssc_NvmWriteBlock(&SSC_NVM_SBINewSBAT_Block_FP,
                            ERR_SSC_NVM_SBI_NEWSBAT_WRITE_FAIL,
                            &Ssc_LastNvMRequestResult_SBI_NewSBAT);
    }
}

/**
 * @brief Handle the writing of the SBI_IgnitionCount parameter to NvM.
 *
 * This function manages the writing of the `SBI_IgnitionCount` parameter to the Non-volatile Memory (NvM).
 * It ensures that the ignition count is updated and safely stored in the NvM. The function performs the following steps:
 *
 * 1. If the last NvM request result (`Ssc_LastNvMRequestResult_IgnitionCnt`) is still `E_PENDING`:
 *    - Calls `Ssc_NvmGetErrorStatus` to check the error status of the NvM operation for the `SSC_NVM_SBIIgnitionCount_Block_FP`.
 *    - The error status is also reported through the parameter `Ssc_LastNvMRequestResult_IgnitionCnt`.
 *
 * 2. If the last NvM request result (`Ssc_LastNvMRequestResult_IgnitionCnt`) is no longer `E_PENDING`:
 *    - Copies the current `SBAT_Erase_IgnitionCount_u16` value into the RAM buffer of the `SSC_NVM_SBIIgnitionCount_Block_FP`
 *      using `Ssc_CopyRAMBuffer`.
 *    - Initiates an NvM write operation by calling `Ssc_NvmWriteBlock` to store the updated ignition count value in non-volatile memory.
 *
 * This function ensures that the `SBI_IgnitionCount` is correctly synchronized and stored in NvM for reliable operation.
 */
static void SSC_WriteSBI_IgnitionCnt(void)
{
	/* [$Satisfies $SDD_SSC 588] */
    if (E_PENDING == Ssc_LastNvMRequestResult_IgnitionCnt)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVM_SBIIgnitionCount_Block_FP,
                                ERR_SSC_NVM_SBI_IGNITION_CNT_FAIL,
                                &Ssc_LastNvMRequestResult_IgnitionCnt);
        if (E_OK == Ssc_LastNvMRequestResult_IgnitionCnt)
        {
            /* write done, no need to write again */
            Ssc_WriteRequested_IgnitionCnt = FALSE;
        }
    }

    if ((E_PENDING != Ssc_LastNvMRequestResult_IgnitionCnt) && (TRUE == Ssc_WriteRequested_IgnitionCnt))
    {
		Ssc_sbat_set_16bit_ramblock(SSC_NVM_SBIIgnitionCount_Block_FP.NvmRamBlock, Ssc_SBAT_V2_Data.SBAT_Erase_IgnitionCount_u16, TRUE);

        /* Request NvM_WriteBlock. */
        Ssc_NvmWriteBlock(&SSC_NVM_SBIIgnitionCount_Block_FP,
                            ERR_SSC_NVM_SBI_IGNITION_CNT_FAIL,
                            &Ssc_LastNvMRequestResult_IgnitionCnt);
    }
}

/**
 * @brief Handle the writing of the SBI_StoreCount parameter to NvM.
 *
 * This function manages the writing of the `SBI_StoreCount` parameter to the NvM (Non-volatile Memory).
 * It performs the following actions:
 *
 * 1. If the last NvM request result (`Ssc_LastNvMRequestResult_StoredCnt`) is still `E_PENDING`:
 *    - Calls `Ssc_NvmGetErrorStatus` to check the error status of the NvM operation for the `SSC_NVM_SBIStoreCount_Block_FP`.
 *    - The error status is also reported through the parameter `Ssc_LastNvMRequestResult_StoredCnt`.
 *
 * 2. If the last NvM request result (`Ssc_LastNvMRequestResult_StoredCnt`) is no longer `E_PENDING`:
 *    - Copies the current value of `SBI_StoreCount_u32` into the associated RAM buffer of the `SSC_NVM_SBIStoreCount_Block_FP`
 *      using `Ssc_CopyRAMBuffer`.
 *    - Initiates an NvM write operation by calling `Ssc_NvmWriteBlock` to store the updated value in non-volatile memory.
 *
 * This ensures that the `SBI_StoreCount` parameter is consistently updated and saved into NvM.
 */
static void SSC_WriteSBI_StoredCnt(void)
{
	/* [$Satisfies $SDD_SSC 588] */
    if (E_PENDING == Ssc_LastNvMRequestResult_StoredCnt)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVM_SBIStoreCount_Block_FP,
                                ERR_SSC_NVM_SBI_STORED_CNT_WRITE_FAIL,
                                &Ssc_LastNvMRequestResult_StoredCnt);
        if (E_OK == Ssc_LastNvMRequestResult_StoredCnt)
        {
            /* write done, no need to write again */
            Ssc_WriteRequested_StoredCnt = FALSE;
        }
    }

    if ((E_PENDING != Ssc_LastNvMRequestResult_StoredCnt) && (TRUE == Ssc_WriteRequested_StoredCnt))
    {
         Ssc_sbat_set_32bit_ramblock(SSC_NVM_SBIStoreCount_Block_FP.NvmRamBlock, Ssc_SBAT_V2_Data.SBI_StoreCount_u32, TRUE);

        /* Request NvM_WriteBlock. */
        Ssc_NvmWriteBlock(&SSC_NVM_SBIStoreCount_Block_FP,
                            ERR_SSC_NVM_SBI_STORED_CNT_WRITE_FAIL,
                            &Ssc_LastNvMRequestResult_StoredCnt);
    }
}

/**
 * @brief Process the SBI_NewSBAT flag and update related SBAT parameters.
 *
 * This function checks the `SBI_NewSBAT` flag status (`TRUE` or `FALSE`) and performs the following actions:
 * 1. If the `SBI_NewSBAT` flag is set (`TRUE`):
 *    - It compares the `SBAT_CreateCount_u32` with the `SBI_StoreCount_u32`.
 *      If the `SBAT_CreateCount_u32` is greater, it updates the `SBI_StoreCount_u32` to match the `SBAT_CreateCount_u32`.
 *    - It then resets the `SBI_NewSBAT` flag to `FALSE`.
 *    - Updates the `SBI_Ignition_Count_u16` to the value of `SBAT_Erase_IgnitionCount_u16`.
 * 2. If the `SBI_NewSBAT` flag is not set (`FALSE`), no action is performed.
 *
 * This ensures that the SBAT parameters are correctly synchronized when a new SBAT is created.
 */
static void SSC_ProcessNewSBAT_Seq(void)
{
	/* [$Satisfies $SDD_SSC 587] [$Satisfies $SDD_SSC 588] */
    /* Check the SBI_NewSBAT flag status */
    if (Ssc_SBAT_V2_Data.SBI_NewSBAT_b == TRUE)
    {
        if (Ssc_SBAT_V2_Data.SBAT_CreateCount_u32 > Ssc_SBAT_V2_Data.SBI_StoreCount_u32)
        {
            Ssc_SBAT_V2_Data.SBI_StoreCount_u32 = Ssc_SBAT_V2_Data.SBAT_CreateCount_u32;
        }

        /* Reset SBI_NewSBAT flag and update Ignition Count */
        Ssc_SBAT_V2_Data.SBI_NewSBAT_b = FALSE;
        Ssc_SBAT_V2_Data.SBI_Ignition_Count_u16 = Ssc_SBAT_V2_Data.SBAT_Erase_IgnitionCount_u16;
        /* Set NvM request results to E_NOT_OK to trigger write operations */
        Ssc_LastNvMRequestResult_SBI_NewSBAT = E_NOT_OK;
        Ssc_LastNvMRequestResult_StoredCnt = E_NOT_OK;
        Ssc_LastNvMRequestResult_IgnitionCnt = E_NOT_OK;
        /* allow write for new values */
        Ssc_WriteRequested_SBI_NewSBAT = TRUE;
        Ssc_WriteRequested_StoredCnt = TRUE;
        Ssc_WriteRequested_IgnitionCnt = TRUE;
    }
}

/**
 * @brief Process and execute NVM write operations for SBAT-related variables.
 *
 * This function iterates through an array of NVM write operations (`actions`) and performs the following actions:
 * 1. Checks if the result of the previous NVM request (`requestResult`) is not equal to `E_OK`.
 * 2. If the result is not `E_OK`, it invokes the corresponding function pointer (`writeBlock`) to write the data
 *    to the respective NVM block.
 *
 * This ensures that all SBAT-related parameters are updated in the NVM storage when the previous write operation
 * has not been successfully completed.
 */
static void SSC_ProcessStoreSBAT_Var(void)
{
    /* [$Satisfies $SDD_SSC 588] */
    const SSC_SBAT_WriteNvm actions[] = {
    {&Ssc_LastNvMRequestResult_SBI_NewSBAT, SSC_WriteSBI_NewSBAT},
    {&Ssc_LastNvMRequestResult_StoredCnt, SSC_WriteSBI_StoredCnt},
    {&Ssc_LastNvMRequestResult_IgnitionCnt, SSC_WriteSBI_IgnitionCnt},
	};
    uint8 i;

    /* Loop through each action and execute if the result is not E_OK */
    for (i = 0u; i < SSC_SBAT_V2_STORED_VAR; i++) {
        if (*(actions[i].requestResult) != E_OK) {
            /* Function pointer to write data to Nvm block */
            actions[i].writeBlock();
        }
    }
}

/***********************************************************************************
 * Function name    : Ssc_GetSBATValidationTriggered
 * Description      : This function retrieves the status of SBATValidation started flag.
 * Parameter in     : void
 * Return value     : boolean - status of the SBATValidation started flag.
 ************************************************************************************/
/* PRQA S 1503 1*//* PRQA S 1532 1*/ /*This function  can be called in another unit */
boolean Ssc_GetSBATValidationTriggered(void) {
    return Ssc_isSBATValidationTriggered;
}

/***********************************************************************************
 * Function name    : Ssc_SetSBATValidationTriggered
 * Description      : This function sets the status of SBATValidation started flag.
 * Parameter in     : boolean status - the new status to set for the flag.
 * Return value     : void
 ************************************************************************************/
/* PRQA S 1532 1*//* PRQA S 1503 1*//*This function called in another unit */
void Ssc_SetSBATValidationTriggered(boolean status) {
    Ssc_isSBATValidationTriggered = status;
}

/**
 * @brief Set the current write state in the SBAT write context
 * @details This function updates the current state of the SBAT write operation state machine.
 *          Used to transition between different phases of SBAT write operations.
 * @param[in] newState The new write state to set
 *                     - SSC_SBAT_WRITE_SBAT_DID: Writing SBAT DID data
 *                     - SSC_SBAT_WRITE_NEW_SBAT_FLAG: Writing new SBAT flag
 *                     - SSC_SBAT_WRITE_COMPLETED: Write operation completed
 * @return void
 */
static void SSC_SBAT_SetWriteState(SSC_SBAT_WriteState_t newState)
{
  Ssc_Sbat_WriteContext.currentState = newState;
}

/**
 * @brief Get the current write state from the SBAT write context
 * @details This function retrieves the current state of the SBAT write operation state machine.
 *          Used to determine which phase of the write operation is currently active.
 * @param[in] void No input parameters required
 * @return SSC_SBAT_WriteState_t Current write state
 *         - SSC_SBAT_WRITE_SBAT_DID: Currently writing SBAT DID data
 *         - SSC_SBAT_WRITE_NEW_SBAT_FLAG: Currently writing new SBAT flag
 *         - SSC_SBAT_WRITE_COMPLETED: Write operation completed
 */
static SSC_SBAT_WriteState_t SSC_SBAT_GetWriteState(void)
{
  return Ssc_Sbat_WriteContext.currentState;
}

/**
 * @brief Reset the SBAT write context to initial state
 * @details This function resets all fields of the SBAT write context structure to their
 *          initial/default values. Used to prepare for a new write operation or to
 *          clean up after a completed/failed operation.
 * @param[in] void No input parameters required
 * @return void
 */
static void SSC_SBAT_ResetWriteContext(void)
{
    /* [$Satisfies $SDD_SSC 569] */
    /*Reset context for next write*/
    Ssc_Sbat_WriteContext.currentState = SSC_SBAT_WRITE_SBAT_DID;
    Ssc_Sbat_WriteContext.sbatDIDWriteFailCount = 0u;
    Ssc_Sbat_WriteContext.newSBATFlagWriteFailCount = 0u;

    /* Clear SBAT DID on RAM mirror */
    if (Ssc_Sbat_WriteContext.isSbatDIDWritesuccessful == FALSE)
    {
        SSC_SBAT_EraseSBATInRAM();
    }
    else
    {
        Ssc_Sbat_WriteContext.isSbatDIDWritesuccessful = FALSE;
    }
    /* Reset SBI_NewSBAT and clear data in RAM mirror */
    if (Ssc_Sbat_WriteContext.isNewSbatFlagWriteSuccessful == FALSE)
    {
        Ssc_SBAT_V2_Data.SBI_NewSBAT_b = FALSE;
        Ssc_CopyRAMBuffer(sizeof(Ssc_SBAT_V2_Data.SBI_NewSBAT_b), SSC_NVM_SBINewSBAT_Block_FP.NvmRamBlock, (uint8 *)&Ssc_SBAT_V2_Data.SBI_NewSBAT_b, FALSE);
    }
    else
    {
        Ssc_Sbat_WriteContext.isNewSbatFlagWriteSuccessful = FALSE;
    }

}

