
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
 * Description : File for managing ECU Unlock functionality
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */
#include "Sum_Ssc_SBAT_Validation.h"
#include "Sum_Ssc_Private.h"

/*******************************************************************************
 Data
 *******************************************************************************/
/* Lengths defines here [$Satisfies $SDD_SSC 127] */
#define SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH  (15u)
#define SSC_ECUID_LENGTH  (16u)
#define SSC_SECURITYACCESS_SEED_LENGTH (SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH + SSC_ECUID_LENGTH + 1u)

#define SSC_NUMBER_SECURITY_LEVELS (9u)
/* Security Levels Supported. */
#define SSC_SEC_LEVEL_01   (0u)
#define SSC_SEC_LEVEL_03   (1u)
#define SSC_SEC_LEVEL_05   (2u)
#define SSC_SEC_LEVEL_09   (3u)
#define SSC_SEC_LEVEL_0B   (4u)
#define SSC_SEC_LEVEL_0D   (5u)
#define SSC_SEC_LEVEL_11   (6u)
#define SSC_SEC_LEVEL_13   (7u)
#define SSC_SEC_LEVEL_15   (8u)

#define SSC_DCM_SLEVEL_01   (1u)
#define SSC_DCM_SLEVEL_03   (2u)
#define SSC_DCM_SLEVEL_05   (3u)
#define SSC_DCM_SLEVEL_09   (5u)
#define SSC_DCM_SLEVEL_0B   (6u)


/* Init Vector Size. */
/* The size of this vector for CBC is assumed to be 16 bytes. */
/* PRQA S 3214 3*/ /* This macro will be used in other functions */
#define SSC_INIT_VEC_SIZE (16u)

#define SSC_DERIVED_KEY_LENGTH 16u

/* Length of MacVerify input data used by CompareKey (0xFF[16]/0xFE[16]) */
#define SSC_ECUUNLOCK_VERIFYBUFF_LENGTH (16u)
/* Length of MAC to be verified by CompareKey */
#define SSC_ECUNLOCK_MACLEN_TO_VERIFY (12u)

/* Length of MAC generation in byte */
/* PRQA S 3214 5*/ /* This macro will be used in other functions */
#define SSC_RID04DB_04DC_MACRESULT_LEN (16u)

#define MSB_CHALLENGE_SET	(uint8)0x80u
/*************************************************************************************************************************
 * UNSEC CSM HSM
 ************************************************************************************************************************/
/* PRQA S 3214 1*//* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_START_SEC_UNSEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/* [$Satisfies $SDD_SSC 134] */
static SSC_ALIGN uint8 Ssc_SecuritySeeds[SSC_NUMBER_SECURITY_LEVELS][SSC_SECURITYACCESS_SEED_LENGTH];
/* Just to save some cycles and trying not to blow the stack when comparekey is called. */
/* [$Satisfies $SDD_SSC 175] [$Satisfies $SDD_SSC 176] */
static SSC_ALIGN uint8 Ssc_EcuUnlock_VerifyData[SSC_ECUUNLOCK_VERIFYBUFF_LENGTH];
/* Buffer for passing the MAC to be verified when CompareKey is called */
static SSC_ALIGN uint8 Ssc_EcuUnlock_MacToVerify[SSC_ECUNLOCK_MACLEN_TO_VERIFY];

#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON)
/* PRQA S 3218 1*/ /* This variable is a secure one, therefore it shall be declared here */
static SSC_ALIGN uint8 const SSC_RID_4DB_4DC_InitVector[SSC_INIT_VEC_SIZE] = {0U};
static SSC_ALIGN uint8 SSC_RID_4DB_4DC_InputData[] = {0x01u, 0x52u, 0x45u, 0x41u, 0x44u, 0x5Fu, 0x45u, 0x4Eu, 0x43u, 0x00u,
								0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, /* Placeholder for ECU ID */
								0x49u, 0x45u, 0x43u, 0x53u, 0x00u, 0x80u};
static SSC_ALIGN uint8 SSC_RID_4DB_4DC_PlainTextBuffer[Ssc_MAX_RESP_BUFFER_LEN_4DB_4DC];
#endif

/* PRQA S 3214 1*//* PRQA S 5087 2*/ /* Memory section */
#define SUM_SSC_IVNA_STOP_SEC_UNSEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/****************************************************************************************************************************/
/* [$Satisfies $SDD_SSC 152] [$Satisfies $SDD_SSC 153] */
#define SSC_SESSION_KEY_LENGTH (16u)
#define SSC_CSM_ENCRYPTED_SESSION_KEY_LENGTH (64u)

/* Length include M1M2M3M4M5 buffer after exporting RAM KEY */
#define SSC_CSM_EXPORTRAMKEY_BUFFER_LENGTH (112u)

/*************************************************************************************************************************
 * SEC CSM HSM
 ************************************************************************************************************************/
/* Global Static variable definitions grouped into single SEC_CSM_HSM_VAR memory mapping section */
/* PRQA S 3214 1*//* PRQA S 5087 2*/ /* Memory section */
#define SUM_SSC_IVNA_START_SEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"

/* In the case of CSM, the encrypted key is M1M2M3M4M5 */
static SSC_ALIGN uint8 Ssc_encrypted_session_key[SSC_CSM_EXPORTRAMKEY_BUFFER_LENGTH];
/* The buffer only used for Ssc_Csm_RbSheLoadKeySlotRamKey KeyLoad  */
/* PRQA S 3218 1  */ /* This variable which is only access in one function and should be in the secure RAM area, plus one byte for KeySlot Id */
static SSC_ALIGN uint8 Ssc_encrypted_session_keyload_buffer[SSC_CSM_ENCRYPTED_SESSION_KEY_LENGTH + 1u];
/* Buffer for storing random numbers */
static SSC_ALIGN uint8 randomBuff[SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH];
/* Buffer for the symmetric key loaded by CompareKey */
/* PRQA S 3678 2 */ /* PRQA S 3218 6*/ /* This is secure variables, therefore it shall be declared here */
static uint32 Ssc_EcuUnlock_M4M5BufferLength;
/* Buffer for storing the session key generated by MacGenerate*/
static SSC_ALIGN uint8 localsessionkey[SSC_SESSION_KEY_LENGTH];
/* PRQA S 3678 2 */ /* PRQA S 3218 6*/ /* This is secure variables, therefore it shall be declared here */
/* Length of the encrypted session key passed to SheExportRamKey - not written by CycurCSM on Host side */
static uint32 wrapped_encryptedSessionKey_length;
/* PRQA S 3218 1*/ /* This is a secure variable, therefore it shall be declared here */
static uint32 resultLength;

/* PRQA S 3214 1*//* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_STOP_SEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"

/****************************************************************************************************************************/

/*************************************************************************************************************************
 * SEC RAM
 ************************************************************************************************************************/
/* Global Static variable definitions grouped into single SEC_RAM_VAR memory mapping section */
/* PRQA S 3214 1*//* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_START_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"

/* [$Satisfies $SDD_SSC 110] */
/* [$Satisfies $SDD_SSC 116] - Defined as static var only for EcuUnlock functions. */
static boolean Ivmas;

/* Key is stored in Secure RAM */
/* [$Satisfies $SDD_SSC 119] [$Satisfies $SDD_SSC 120] - static member, no other access. */
static SSC_ALIGN uint8 Ssc_Session_Key[SSC_SESSION_KEY_LENGTH];
/*[$Satisfies $SDD_SSC 468]*/
static boolean SBI_Unlock_Session_Flag;


/* PRQA S 3214 1*//* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_STOP_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/*****************************************************************************************************************************/
#if (Ssc_RID_04DB_Support == STD_ON || Ssc_RID_04DC_Support == STD_ON)
/* State of the encryption for current RID */
static SSC_RID_4DB_4DC_RidStep SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
#endif

/* Flag for verifying if the seed for Extended Reflash level has been randomly generated */
static boolean ssc_ExtendedReflash_RandomSeed;

static const uint8 Ssc_SecurityLevelLookup[SSC_NUMBER_SECURITY_LEVELS] =
{ 0x01u, 0x03u, 0x05u, 0x09u, 0x0Bu, 0x0Du, 0x11u, 0x13u, 0x15u};

/* Stored EcuId */
static uint8 Ssc_EcuId[SSC_ECUID_LENGTH];
static boolean Ssc_EcuId_Valid;


static boolean Ssc_Session_Key_Valid;
static uint8 Ssc_prev_PowerMode;
static Std_ReturnType Ssc_LastRequestResult_EncryptedSessionKey;

static boolean KeyLoaded_Failed = FALSE;

static uint8 Ssc_LastRequestWriteResult_AddlAuth;
static uint8 Ssc_LastRequestWriteResult_BOCValid;
static uint8 Ssc_LastRequestWriteResult_RMEC;
#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON)
/* Length of the generated CipherText buffer for RID 04DB, 04DC */
static uint32 Ssc_RID04DB_04DC_Buff_length;
/* PRQA S 3218 1*/ /* This is a secure variable, therefore it shall be declared here */
static uint32 Ssc_RID04DB_04DC_KeyLen;
static SSC_ALIGN uint8 SSC_RID_4DB_4DC_CipherTextBuff[Ssc_MAX_RESP_BUFFER_LEN_4DB_4DC];
static SSC_ALIGN uint8 SSC_RID_4DB_4DC_MacBuffer[16U];
/* Key is stored in Secure RAM */
/* PRQA S 3218 1*/ /* This is a secure variable, therefore it shall be declared here */
static SSC_ALIGN uint8 SSC_RID_4DB_4DC_Session_Key[SSC_SESSION_KEY_LENGTH];
#endif
/*******************************************************************************
 Const
 *******************************************************************************/

/*******************************************************************************
 Internal
 *******************************************************************************/


static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																	 P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
																	 P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                                                     VAR(uint8, AUTOMATIC) SecurityLevel);

static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
																		VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																		P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                                                        VAR(uint8, AUTOMATIC) SecurityLevel);

static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
																						VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																						P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																						VAR(uint8, AUTOMATIC) SecurityLevel);

static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																					 P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
																					 P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																					 VAR(uint8, AUTOMATIC) SecurityLevel);

static FUNC(boolean, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_Check_For_Random(const uint8* databuff);

static FUNC (boolean, SUM_SSC_CODE) Ssc_EcuUnlockGetEcuID(void);

static FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_SecuritySessionEnd(uint8 level);

static Std_ReturnType Ssc_EcuUnlock_Clear_SessionKey_and_Flag(void);

static FUNC(void, SUM_SSC_CODE) Ssc_Soh_Notify_SecurityAccess_CompareKey_Failures(boolean failure_occurred);
static FUNC(void, SUM_SSC_CODE) Ssc_Decrement_RMEC_And_Write(void);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Set_RMEC_Value (P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data,VAR(uint8, AUTOMATIC)bufferLen);

/* Functions to read/store encrypted session key in Secure NVM */
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_write_encrypted_session_key(const uint8* session_key);
static FUNC(uint8, SUM_SSC_CODE) Ssc_is_encrypted_session_key_written(void);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EncryptedSessionKey_GetErrorStatus(void);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_Clear_SessionKey_Step(uint8 ret_val, boolean* compKey, uint8 level);
static FUNC(void, SUM_SSC_CODE) Ssc_read_encrypted_session_key(uint8* session_key, uint32* length);
static FUNC(void, SUM_SSC_CODE) Ssc_NvmWrite_IsEncryptedSessionKeyWritten(uint8 isKeyWritten_u8);
static FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_Set_EncryptedSessionKey_ramblock(const uint8* session_key);
static Std_ReturnType InitiateExtendedReflash_021E_Job_Request(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_InitiateExtendedReflash_WriteStatus(P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_HandlePending_ErrorStatus(
                                                                        P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                                                        const Dcm_NegativeResponseCodeType* err,
																		const Std_ReturnType* compKeyRet);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_HandlePending_RandomSeed(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
																		VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																		P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																		VAR(uint8, AUTOMATIC) SecurityLevel,
																		boolean* cKfirstTime,
																		boolean* secALLcheck,
																		Std_ReturnType* compKeyRet);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_InitiateExtendedReflash_HandleWritingStatus(P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EncryptedSessionKey_UpdateWriteStatus(Std_ReturnType compareKeyRet);

#if (Ssc_RID_04DB_Support == STD_ON || Ssc_RID_04DC_Support == STD_ON)

static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_RID_04DB_04DC_EncryptionSteps(uint8 *ecuid_out,
		uint8 *dataout,
		uint32 *encr_data_len_out,
		uint16 *currentDataLen,
		Std_ReturnType *retVal,
        uint8 * const errorCode);
#endif

static FUNC(void, SUM_SSC_CODE) Ssc_ServiceNvmWrite_AddlAuthBlock(void);
static FUNC(void, SUM_SSC_CODE) Ssc_ServiceNvmWrite_BOCValidBlock(void);

static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_GenerateAndCompareKey_ChallengeMSB(const uint8_a4* Seedbuff,
																					  const uint8_a4* Keybuff,
																					  boolean* isSSC_SACompareKeyFailure);
static FUNC(boolean, SUM_SSC_CODE) Ssc_SecurityAcces_GenerateSessionKey(const uint8_a4* DataBuff);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_SecurityAccess_ExtractKey(uint8 retrytimes, uint32 Keybuff_length, const uint8_a4 * Keybuff);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_SecurityAccess_CompareKey(const uint8_a4 * Keybuff);

/* Helper function of Ssc_EcuUnlock_GetSeed */
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_GenerateAndSetSeed(
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) SeedBuff,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode
);

/* Helper function of Ssc_EcuUnlock_CompareKey, to handle the DCM_PENDING state */
static Std_ReturnType Ssc_EcuUnlock_CompareKey_HandleDcmPending(
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) CompareKeyStep,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) isSSC_SecurityAccessCompareKeyFailure,
    CONSTP2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) keyBuff
);

/* Helper function for SecurityAccess_InitiateExtendedReflash_21E */
static FUNC(boolean, SUM_SSC_CODE) SecurityAccess_InitiateExtendedReflash_21E_HandleDcmPending(P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0);

/* Helper function for Ssc_EcuUnlock_ExtendedReflash_GetSeed */
static Std_ReturnType Ssc_EcuUnlock_ExtendedReflash_GenerateSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) SeedBuff,
                                    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                    VAR(uint8, AUTOMATIC) SecurityLevel);

/* Helper functions for Ssc_EcuUnlock_ExtendedReflash_CompareKey */
static Std_ReturnType Ssc_EcuUnlock_ExtendedReflash_CompareKey_HandleDcmInitial(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) keyBuff,
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) CorrectSecurityLevelPassed,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) SSC_SecurityAccessLowerLevelChecked,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) isSSC_SecurityAccessCompareKeyFailure,
    P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) macLength,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) retMacVerify
);
static Std_ReturnType Ssc_EcuUnlock_ExtendedReflash_CompareKey_NoBypass(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) keyBuff,
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) CorrectSecurityLevelPassed,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) SSC_SecurityAccessLowerLevelChecked,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) isSSC_SecurityAccessCompareKeyFailure,
    P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) macLength,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) retMacVerify
);
static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_Update_Unlock_SessionFlag(VAR(uint8, AUTOMATIC) SecurityLevel);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_Handle_ZeroMECData(
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) SeedBuff,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);

static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_HandleSecurityCheck(
    P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) CompareKeyStep,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    VAR(uint8, AUTOMATIC) SecurityLevel);
#pragma PRQA_NO_SIDE_EFFECTS Ssc_GetGHSMStatus
#pragma PRQA_NO_SIDE_EFFECTS Ssc_GetGHSMCheckFinish
/*******************************************************************************
 Functions
 *******************************************************************************/
/*
******************************************************************************
* Function:   Ssc_EcuUnlock_Init
* Desc:       Initialize any Ecu Unlock data.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_Init(void)
{
    uint32 i,j; /* loop counters */

    /* [$Satisfies $SDD_SSC 598] */
    Ssc_Decrement_RMEC_And_Write();

	/* [$Satisfies $SDD_SSC 113] */
	Ssc_GetInitializeHWIO_SP_Status();
	/* Start SBAT Process [$Satisfies $SDD_SSC 578] [$Satisfies $SDD_SSC 431] [$Satisfies $SDD_SSC 113]
	 * CYS-SecAccb4f3a2_599 / CR 1636055 GB4001 check on initialization*/
    if (((boolean)SSC_GHSM_SP_INIT_RESULT_OK == Ssc_GetGHSMStatus()) &&
        ((boolean)SSC_GHSM_SP_PROCESS_COMPLETION  == Ssc_GetGHSMCheckFinish()))
    {
        /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
        if (Rte_CData_MAC_OPS_CAL() == SSC_MAC_OPS_CAL_DEV_ONLY_CAL_ALLOWED)
        {
            SSC_Populate_SBAT_Image_Buffer_at_Init();
            SSC_ValidationProcess();
        }
    }
    else
    {
        /* The SBAT validation process has not been started */
        Ssc_SetSBATValidationTriggered(FALSE);

    }
    ssc_ExtendedReflash_RandomSeed = FALSE;

    for (i = 0; i < SSC_NUMBER_SECURITY_LEVELS; i++)
    {
        for (j = 0; j < SSC_SECURITYACCESS_SEED_LENGTH; j++ )
        {
            Ssc_SecuritySeeds[i][j] = 0u;
        }
    }
    /* [$Satisfies $SDD_SSC 121] */
    SSC_UNLOCK_RAM();
    for (i = 0; i <  SSC_SESSION_KEY_LENGTH; i++)
    {
        Ssc_Session_Key[i] = 0;
    }
    SSC_LOCK_RAM();


    Ssc_Session_Key_Valid = FALSE;
    (void)Ssc_EcuUnlockGetEcuID(); /* don't need the return value until we get a request. */

    /* Not calling Csm_RandomGenerate because random seed refresh is already done by HSM [$Satisfies $SDD_SSC 136] */
    SSC_UNLOCK_RAM();
    for (i = 0; i < SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH; i++)
    {
        randomBuff[i] = 0u;
    }
    SSC_LOCK_RAM();

    Ssc_prev_PowerMode = OFF;

    Ssc_LastRequestWriteResult_AddlAuth = E_OK;
	Ssc_LastRequestWriteResult_BOCValid = E_OK;
    Ssc_LastRequestWriteResult_RMEC = E_OK;
    Ssc_LastRequestResult_EncryptedSessionKey = E_OK;
}

static FUNC (boolean, SUM_SSC_CODE) Ssc_EcuUnlockGetEcuID(void)
{
#if (SSC_ECUID_FROM_NVM != STD_OFF)
    const uint8* EcuIdPtr;
    uint8 i;

    /* Get EcuID from NVM [$Satisfies $SDD_SSC 316] */
    EcuIdPtr = Ssc_Main_GetNvm_ECUID();
    if (EcuIdPtr == NULL_PTR)
    {
        /* Set EcuId to invalid, the GetSeed will retry if required. */
        Ssc_EcuId_Valid = FALSE;
    }
    else
    {
        for (i = 0; i < SSC_ECUID_LENGTH; i++)
        {
            Ssc_EcuId[i] = EcuIdPtr[i];
        }
        Ssc_EcuId_Valid = TRUE;
    }

#else
    if (RTE_E_OK != Rte_Read_RP_SSC_GetEcuID_EcuID(Ssc_EcuId))
    {
        /* Set EcuId to invalid, the GetSeed will retry if required. */
        Ssc_EcuId_Valid = FALSE;
    }
    else
    {
        Ssc_EcuId_Valid = TRUE;
    }
#endif
    return Ssc_EcuId_Valid;
}

/*
******************************************************************************
* Function:   Ssc_EcuUnlock_DiagSession_Status
* Desc:       Process EcuUnlock status based on diag session.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* Actually it is used only once, in future it can be used more than once */
FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_DiagSession_Status(uint8 diagsession)
{
    uint8 i;

	/* Going to default session, clear all ecuunlock data. */
	if (diagsession == RTE_MODE_MDG_BswM_DiagSession_DEFAULT_SESSION)
	{
		/* [$Satisfies $SDD_SSC 106] */
		for (i = 0; i < SSC_NUMBER_SECURITY_LEVELS; i++ )
		{
			Ssc_EcuUnlock_SecuritySessionEnd(i);
		}
	}
}

/*
******************************************************************************
* Function:   Ssc_EcuUnlock_PowerMode_Status
* Desc:       Process powermode status
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_PowerMode_Status(void)
{
    uint8 currentPowerMode = Rte_DRead_RP_PowerMode_VehiclePowerMode();
    if (currentPowerMode != Ssc_prev_PowerMode)
    {
        if (OFF == Ssc_prev_PowerMode)
        {
            /* [$Satisfies $SDD_SSC 150] [$Satisfies $SDD_SSC 154] [$Satisfies $SDD_SSC 159] */
            (void)Ssc_EcuUnlock_Clear_SessionKey_and_Flag();
        }
        Ssc_prev_PowerMode = currentPowerMode;
    }
}

/*
******************************************************************************
* Function:   Ssc_EcuUnlock_SecuritySessionEnd
* Desc:       Set EcuUnlock flags back to locked state.
******************************************************************************
*/
static FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_SecuritySessionEnd(uint8 level)
{
    uint8 i;

    if (level < SSC_NUMBER_SECURITY_LEVELS)
    {
        for (i = 0; i < SSC_SECURITYACCESS_SEED_LENGTH; i++)
        {
            Ssc_SecuritySeeds[level][i] = 0u;
        }
    }
    /* [$Satisfies $SDD_SSC 122] */
    SSC_UNLOCK_RAM();
    for (i = 0; i <  SSC_SESSION_KEY_LENGTH; i++)
    {
        Ssc_Session_Key[i] = 0;
    }
    SSC_LOCK_RAM();
    Ssc_Session_Key_Valid = FALSE;
}


/******************************************************************************
* Function    : Ssc_EcuUnlock_GetSeed
* Description : Internal GetSeed function.
* Arguments   : OpStatus - status of current Dcm request
                Seed - Output buffer for the seed value
                     ErrorCode - Output buffer for error code
                     SecurityLevel - Internal index of security levels data structures
* Return      : E_OK, E_NOT_OK, or E_PENDING
* Remarks     : [$Satisfies $SDD_SSC 123]
******************************************************************************/
/* Making the parameter 'Seed' as 'pointer to constant' here is not possible because */
/* the memory cells referenced by the pointer can be modified inside the function.    */
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																	 P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
																	 P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																	 VAR(uint8, AUTOMATIC) SecurityLevel)
{
	Std_ReturnType ret;
	uint8 MECData;
	uint8 j;
	uint8 * const SeedBuff = Seed;

	ret = E_NOT_OK;
	switch (OpStatus)
    {
        case DCM_INITIAL:
        case DCM_PENDING:
			if ( FALSE != Ssc_SBAT_Get_Validation_InProgress())
			{
				ret = E_PENDING;
			}
			else
			{
				/*[$Satisfies $SDD_SSC 468]*/
				SSC_WRITE_SECURE_RAM(SBI_Unlock_Session_Flag, Ssc_SBAT_Get_SBI_Unlock_Flag());
                Ssc_Update_Unlock_SessionFlag(SecurityLevel);

			    /* [$Satisfies $SDD_SSC 118] */
                if (RTE_E_OK != Rte_Read_RP_MECData_GetMec(&MECData))
                {
                    /* [$Satisfies $SDD_SSC 135] */
                    *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
                }
                else if (
                (SBI_Unlock_Session_Flag == FALSE) &&
                (MECData == 0u)
                )
                {

                    ret = Ssc_Handle_ZeroMECData(SecurityLevel, SeedBuff, ErrorCode);
                }
                else
                {
                    /* Bypass [$Satisfies $SDD_SSC 124] [$Satisfies $SDD_SSC 125] */
                    Ssc_SecuritySeeds[SecurityLevel][0] = Ssc_SecurityLevelLookup[SecurityLevel];
                    for (j = 0; j < SSC_ECUID_LENGTH; j++)
                    {
                        Ssc_SecuritySeeds[SecurityLevel][j + 1u] = 0xFFu;
                        SeedBuff[j] = 0xFFu;
                    }
                    for (j = 0; j < SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH; j++ )
                    {
                        Ssc_SecuritySeeds[SecurityLevel][j + SSC_ECUID_LENGTH + 1u] = 0xFFu;
                        SeedBuff[j + SSC_ECUID_LENGTH] = 0xFFu;
                    }
                    ret = E_OK;
                }
            }
            break;

        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
            Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
            ret = E_OK;
            break;
        default:
            /* Nothing to do */
            break;
    }

    /* by default, ret is E_NOT_OK, unless set to pending or ok above.
    ** if it's E_NOT_OK, then there was an error, in which case, the flags related to this
    ** level should be reset to default. */
    if (ret == E_NOT_OK)
    {
        /* [$Satisfies $SDD_SSC 133] [$Satisfies $SDD_SSC 135] */
        Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
    }

    return ret;
}

/******************************************************************************
* Function    : Ssc_EcuUnlock_GenerateAndSetSeed
* Description : This is a helper function for Ssc_EcuUnlock_GetSeed, it handles seed generation
******************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_GenerateAndSetSeed(
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) SeedBuff,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode
)
{
	Std_ReturnType ret = E_NOT_OK;
	boolean csmcalreturn;
	uint8 j;
	uint32 randomBuffLength;
	SSC_UNLOCK_RAM();
	for (j = 0; j < SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH; j++)
	{
		randomBuff[j] = 0u;
	}
	SSC_LOCK_RAM();
	/* No bypass. Generate Seed [$Satisfies $SDD_SSC 126] */
	/* [$Satisfies $SDD_SSC 128] [$Satisfies $SDD_SSC 132] */
	randomBuffLength = SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH;
	csmcalreturn = Ssc_Csm_RandomGenerate(randomBuff, &randomBuffLength, SSC_C_EcuUnlock_RetryCount);


	if (csmcalreturn != FALSE)
	{
		/* Ensure non 0xFFu random number. [$Satisfies $SDD_SSC 131] */
		if (Ssc_EcuUnlock_Check_For_Random(randomBuff) == FALSE)
		{
			ret = E_PENDING; /* This will cause the Dcm to request again. */
		}
		else
		{
			if (Ssc_EcuId_Valid == FALSE)
			{
				/* Try again to Get EcuID from NVM */
				if (Ssc_EcuUnlockGetEcuID() == FALSE)
				{
					/* [$Satisfies $SDD_SSC 135] */
					*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
				}
			}

			/* The Ssc_EcuUnlockGetEcuId() will set EcuId_Valid to TRUE if it succeeds. */
			if (Ssc_EcuId_Valid != FALSE)
			{
				Ssc_SecuritySeeds[SecurityLevel][0] = Ssc_SecurityLevelLookup[SecurityLevel];

				/* Build Seed. The stored seed has 1 byte for the Security Level [$Satisfies $SDD_SSC 127] */
				for (j = 0; j < SSC_ECUID_LENGTH; j++)
				{
					Ssc_SecuritySeeds[SecurityLevel][j + 1u] = Ssc_EcuId[j];
					SeedBuff[j] = Ssc_EcuId[j];
				}

				for (j = 0; j < SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH; j++ )
				{
					/* Save Seed. The stored seed has 1 byte for the Security Level */
					Ssc_SecuritySeeds[SecurityLevel][j + SSC_ECUID_LENGTH + 1u] = randomBuff[j];
					SeedBuff[j + SSC_ECUID_LENGTH] = randomBuff[j];
				}
				ret = E_OK;
			}
		}
	}
	else
	{
		/* Random Generation Failed, respond with CNC [$Satisfies $SDD_SSC 133] */
		*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
	}
    return ret;
}


/******************************************************************************
* Function    : Ssc_Soh_Notify_SecurityAccess_CompareKey_Failures
* Description : Function used to notify the SOH of Security Access Compare Key Failures
* Arguments   : boolean - failure_occurred
* Return      : -
******************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_Soh_Notify_SecurityAccess_CompareKey_Failures(boolean failure_occurred)
{
    if(failure_occurred==TRUE)
    {
    	/*Notify the SUM_SOH that a Security Access Compare Key failure occurred*/
    	(void) Rte_Write_PP_SSC_SOH_SecurityAccessError_SecurityAccessError(TRUE);
    }
    else
    {
    	/*Notify the SUM_SOH that NO Security Access Compare Key failure occurred*/
    	(void) Rte_Write_PP_SSC_SOH_SecurityAccessError_SecurityAccessError(FALSE);
    }

}

/******************************************************************************
* Function    : Ssc_EcuUnlock_CompareKey
* Description : Internal CompareKey function.
* Arguments   : Key - pointer to challenge key
                OpStatus - status of current Dcm request
                     SecurityLevel - Internal index of security levels data structures
* Return      : E_OK, E_NOT_OK, E_PENDING, or E_COMPARE_KEY_FAILED
* Remarks     : [$Satisfies $SDD_SSC 123]
******************************************************************************/
/* PRQA S 3214 5*/ /* This macro will be used in other functions */
#define SSC_COMPAREKEY_STEP_DONE        					(0u)
#define SSC_COMPAREKEY_STEP_MACGEN      					(1u)
#define SSC_COMPAREKEY_STEP_LOADKEY     					(2u)
#define SSC_COMPAREKEY_STEP_MACVER      					(3u)
#define SSC_COMPAREKEY_STEP_MACVER_CHALLENGE_MSB    		(4u)

/* PRQA S 3673 3*/ /* ErrorCode is used or not depends on SBAT V2 configuration */
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
																		VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																		P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																		VAR(uint8, AUTOMATIC) SecurityLevel)
{
    Std_ReturnType ret = E_NOT_OK;
    static uint8 CompareKeyStep;
    uint8 MECData;
    boolean isSSC_SecurityAccessCompareKeyFailure = FALSE;
    static boolean compKeyFirstTime = TRUE;
    static Std_ReturnType compareKeyRet;
    switch (OpStatus)
    {
        case DCM_INITIAL:
            CompareKeyStep = SSC_COMPAREKEY_STEP_DONE;
            compKeyFirstTime = TRUE;
            compareKeyRet = E_NOT_OK;

            /* [$Satisfies $SDD_SSC 118] */
            if (RTE_E_OK != Rte_Read_RP_MECData_GetMec(&MECData))
            {
                /* can't continue. will return E_NOT_OK */
            }
            /* Check for SBA Validation and SBI Flag [$Satisfies $SDD_SSC 137] */
            else if (
            (FALSE != SBI_Unlock_Session_Flag) ||
			
            (MECData > (uint8) 0)
            )
            {
            	/* Bypass [$Satisfies $SDD_SSC 138] [$Satisfies $SDD_SSC 139] */
            	ret = E_OK;
            	Ssc_Session_Key_Valid = TRUE; /* Set the session key to valid, just in case RID 21E is invoked */
            	/* [$Satisfies $SDD_SSC 508] */
            	SSC_WRITE_SECURE_RAM(SSC_NVM_AddlAuth_Block_FP.NvmRamBlock[0U], RESET_VALUE);

            	/* Request updating NVM */
            	Ssc_ServiceNvmWrite_AddlAuthBlock();
				Ssc_ServiceNvmWrite_BOCValidBlock();
            }
            else
            {
                Ssc_HandleSecurityCheck(&CompareKeyStep, ErrorCode, SecurityLevel);
            }

            if (CompareKeyStep == SSC_COMPAREKEY_STEP_MACGEN)
            {

            	if(FALSE != Ssc_SecurityAcces_GenerateSessionKey(&Ssc_SecuritySeeds[SecurityLevel][0]))
            	{
            		CompareKeyStep = SSC_COMPAREKEY_STEP_LOADKEY;
            		ret = E_PENDING;
            	}
            	else
            	{
            		/* Nothing to do, fall through to return E_NOT_OK [$Satisfies $SDD_SSC 145] */
            	}

            }

            break;
        case DCM_PENDING:
            if(compKeyFirstTime != FALSE)
            {
        	ret = Ssc_EcuUnlock_CompareKey_HandleDcmPending(SecurityLevel,
                                                                &CompareKeyStep,
                                                                &isSSC_SecurityAccessCompareKeyFailure,
                                                                Key);
                compareKeyRet = ret;
                /*Notify the SUM_SOH in case Security Access Compare Key failures occurred [$Satisfies $SDD_SSC 445]*/
                Ssc_Soh_Notify_SecurityAccess_CompareKey_Failures(isSSC_SecurityAccessCompareKeyFailure);
                ret = Ssc_EcuUnlock_Clear_SessionKey_Step(ret, &compKeyFirstTime, SecurityLevel);
            }
            else
            {
                ret = Ssc_EncryptedSessionKey_UpdateWriteStatus(compareKeyRet);
            }
            break;
        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
            Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
            ret = E_OK;
            break;
        default:
            /* Nothing to do */
            break;
    }


    /* by default, ret is E_NOT_OK, unless set to PENDING or OK or E_COMPARE_KEY_FAILED above.
    ** if it's E_NOT_OK or E_COMPARE_KEY_FAILED, then there was an error, in which case, the flags related to this
    ** level should be reset to default. */

    if (ret == E_NOT_OK)
    {
        /* [$Satisfies $SDD_SSC 144] [$Satisfies $SDD_SSC 145] [$Satisfies $SDD_SSC 146] */
        Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
    }

    return ret;
}
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EncryptedSessionKey_UpdateWriteStatus(Std_ReturnType compareKeyRet)
{
    Std_ReturnType ret;
    ret = Ssc_EncryptedSessionKey_GetErrorStatus();
    if(ret == E_OK)
    {
        ret = compareKeyRet;
    }
    return ret;
}
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_Clear_SessionKey_Step(uint8 ret_val, boolean* compKey, uint8 level)
{
	/*PRQA S 2981 2*//* The initialization in this case is useful in order to avoid undesired returned values */
	Std_ReturnType ret = ret_val;
    /* by default, ret is E_NOT_OK, unless set to PENDING or OK or E_COMPARE_KEY_FAILED above.
    ** if it's E_NOT_OK or E_COMPARE_KEY_FAILED, then there was an error, in which case, the flags related to this
    ** level should be reset to default. */
    if (ret == E_COMPARE_KEY_FAILED)
    {
        /* [$Satisfies $SDD_SSC 144] [$Satisfies $SDD_SSC 145] [$Satisfies $SDD_SSC 146] */
        Ssc_EcuUnlock_SecuritySessionEnd(level);
    }
    if (ret != E_PENDING)
    {
        *compKey = FALSE;
        /* [$Satisfies $SDD_SSC 151] [$Satisfies $SDD_SSC 155] [$Satisfies $SDD_SSC 160] */
        ret = Ssc_EcuUnlock_Clear_SessionKey_and_Flag();
    }

    return ret;
}

/******************************************************************************
* Function    : Ssc_EcuUnlock_CompareKey_HandleDcmPending
* Description : helper function for Ssc_EcuUnlock_CompareKey, handle when DCM PENDING logic
* Arguments   : Key - pointer to challenge key
                SecurityLevel - Internal index of security levels data structures
* Return      : E_OK, E_NOT_OK, E_PENDING, or E_COMPARE_KEY_FAILED
******************************************************************************/
/* PRQA S 3206 2*/ /* This parameter will be used depend on configuration of Additional Authentication of Soft Parts (RID 0x05F6) */
static Std_ReturnType Ssc_EcuUnlock_CompareKey_HandleDcmPending(
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) CompareKeyStep,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) isSSC_SecurityAccessCompareKeyFailure,
    CONSTP2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) keyBuff
) {
    Std_ReturnType ret = E_NOT_OK;
    uint8 retMacVerify;


    if (*CompareKeyStep == SSC_COMPAREKEY_STEP_LOADKEY)
    {
        /* [$Satisfies $SDD_SSC 142] Part c */
        ret = Ssc_SecurityAccess_ExtractKey(SSC_C_EcuUnlock_RetryCount, SSC_SESSION_KEY_LENGTH, Ssc_Session_Key);

        if(E_OK == ret)
        {
            *CompareKeyStep = SSC_COMPAREKEY_STEP_MACVER;
        }
        else if(E_PENDING == ret)
        {
            /* Stay at step SSC_COMPAREKEY_STEP_LOADKEY */
        }
        else
        {
            /* Return an error */
        }
    }


    if (*CompareKeyStep == SSC_COMPAREKEY_STEP_MACVER)
    {
        /* [$Satisfies $SDD_SSC 147] */
        retMacVerify = Ssc_SecurityAccess_CompareKey(keyBuff);

        /* Clear out temporary key storage */
        Ssc_SetRAMBufferByConstant(SSC_ECUNLOCK_MACLEN_TO_VERIFY, Ssc_EcuUnlock_MacToVerify, RESET_VALUE, FALSE);

        if (MAC_VER_SUCCESS == retMacVerify)
        {
            /* [$Satisfies $SDD_SSC 509] */
            SSC_WRITE_SECURE_RAM(SSC_NVM_AddlAuth_Block_FP.NvmRamBlock[0U], RESET_VALUE);

            /* Request updating NVM */
            Ssc_ServiceNvmWrite_AddlAuthBlock();
			Ssc_ServiceNvmWrite_BOCValidBlock();
            /* MAC Verified [$Satisfies $SDD_SSC 143] */
            ret = E_OK;
        }
        else
        {
            if(MAC_VER_FAIL_INV_KEY == retMacVerify)
            {
                /* Clear out RAM key storage */
                Ssc_SetRAMBufferByConstant(SSC_SESSION_KEY_LENGTH, localsessionkey, RESET_VALUE, TRUE);
                Ssc_SetRAMBufferByConstant(SSC_SESSION_KEY_LENGTH, Ssc_Session_Key, RESET_VALUE, TRUE);

                /* Set the most significant bit (MSB) of challenge to 1 */
                Ssc_SecuritySeeds[SecurityLevel][0] |= MSB_CHALLENGE_SET;

                *CompareKeyStep = SSC_COMPAREKEY_STEP_MACVER_CHALLENGE_MSB;
            }
		    else
		    {
		        /* E_NOT_OK is returned if CompareKey fails but not due to MAC_VER_FAIL_INV_KEY */
		        ret = E_NOT_OK;
		    }
        }

    }

    if(*CompareKeyStep == SSC_COMPAREKEY_STEP_MACVER_CHALLENGE_MSB)
    {
        /* [$Satisfies $SDD_SSC 510] */
        ret = SSC_GenerateAndCompareKey_ChallengeMSB(&Ssc_SecuritySeeds[SecurityLevel][0], keyBuff, isSSC_SecurityAccessCompareKeyFailure);
    }
    return ret;
}

/*
******************************************************************************
* Function:   Ssc_EcuUnlock_Check_For_Random
* Desc:       Called to during get seed to ensure random number is not all 0xFF.
* Inputs:     databuff = pointer to seed
* Return:     boolean - TRUE if okay to proceed.
******************************************************************************
*/
/* [$Satisfies $SDD_SSC 131] */
static FUNC(boolean, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_Check_For_Random(const uint8* databuff)
{
    boolean ret = FALSE;
    uint8 i;

    for (i = 0; i < SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH; i++)
    {
        if (databuff[i] != 0xFFu)
        {
            ret = TRUE;
            break;
        }
    }

    return (ret);
}

/******************************************************************************
* Function    : Ssc_EcuUnlock_ExtendedReflash_CompareKey_NoBypass
* Description : a helper function of Ssc_EcuUnlock_ExtendedReflash_CompareKey, handles when there are no Bypass, proceed to compare key
* Arguments   : Key - pointer to challenge key
*               OpStatus - status of current Dcm request
*               ErrorCode - pointer to variable where the error code is stored
*               SecurityLevel - Internal index of security levels data structures
*               CorrectSecurityLevelPassed - pointer to a boolean indicating if
*                                           the correct security level was passed
*               SSC_SecurityAccessLowerLevelChecked - pointer to a boolean indicating
*                                                     if a lower-level security access
*                                                     check was performed
*               isSSC_SecurityAccessCompareKeyFailure - pointer to a boolean indicating
*                                                       if a security access compare key
*                                                       failure occurred
* Return      : E_OK, E_NOT_OK, E_PENDING, or E_COMPARE_KEY_FAILED
******************************************************************************/
static Std_ReturnType Ssc_EcuUnlock_ExtendedReflash_CompareKey_NoBypass(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) keyBuff,
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) CorrectSecurityLevelPassed,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) SSC_SecurityAccessLowerLevelChecked,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) isSSC_SecurityAccessCompareKeyFailure,
    P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) macLength, /* PRQA S 3673 1 */ /* these parameters are used depends on configuration of IntgrtedSecrtyPeriphrlKeyStrgPresent */
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) retMacVerify
)
{
    Std_ReturnType ret = E_NOT_OK;
    boolean InitialReflashFlag;
    uint8 encrypted_session_key_stored;
    uint8 i;
    uint32 encrypted_session_key_length;

    /* No bypass, continue with compare key [$Satisfies $SDD_SSC 140] */
    encrypted_session_key_stored = Ssc_is_encrypted_session_key_written();
    InitialReflashFlag = Ssc_Main_GetNvm_InitialReflashFlag();

    /* [$Satisfies $SDD_SSC 156] [$Satisfies $SDD_SSC 158] */
    if ((Ssc_SecurityLevelLookup[SecurityLevel] + 1u) == (Ssc_Main_GetNvm_InitialSecurityAccessLevelPassed() + 0x10u))
    {
        *CorrectSecurityLevelPassed = TRUE;
    }

    if (FALSE == ssc_ExtendedReflash_RandomSeed)
    {
        /* Check the preconditions [$Satisfies $SDD_SSC 172] */
        if ((ENCRYPTED_SESSION_KEY_WRITTEN == encrypted_session_key_stored)
            && (FALSE != InitialReflashFlag)
            && (FALSE != *CorrectSecurityLevelPassed))
        {
            /* Process Extended Reflash Challenge */
            /* [$Satisfies $SDD_SSC 176] Part a */
            Ssc_read_encrypted_session_key(&Ssc_encrypted_session_keyload_buffer[1], &encrypted_session_key_length);
            if (encrypted_session_key_length == SSC_CSM_ENCRYPTED_SESSION_KEY_LENGTH)
            {
                /* Set first byte to RAM_KEY Key Slot Number. */
                SSC_UNLOCK_RAM();
                Ssc_encrypted_session_keyload_buffer[0] = SSC_RAM_KEY;
                Ssc_EcuUnlock_M4M5BufferLength = SSC_CSM_M4M5_LENGTH;
                SSC_LOCK_RAM();
                /* [$Satisfies $SDD_SSC 176] Part b */
                if (FALSE != Ssc_Csm_RbSheLoadKeySlotRamKey(Ssc_encrypted_session_keyload_buffer,
                                                        (SSC_CSM_ENCRYPTED_SESSION_KEY_LENGTH + 1u),
                                                        SSC_C_EcuUnlock_RetryCount))
                {
                    /* [$Satisfies $SDD_SSC 176] Part c */
                    for (i = 0; i < SSC_ECUNLOCK_MACLEN_TO_VERIFY; i++ )
                    {
                        /* copy Key data to aligned array */
                        Ssc_EcuUnlock_MacToVerify[i] = keyBuff[i];
                    }
                    for (i = 0; i < SSC_ECUUNLOCK_VERIFYBUFF_LENGTH; i++)
                    {
                        Ssc_EcuUnlock_VerifyData[i] = 0xFEU;
                    }
                    /* PRQA S 3469 2*/ /* Macros defined by the RTE*/
                    (void)Rte_Enter_Ea_Ssc_MacVer(); /* [$Satisfies $SDD_SSC 101] */
                    *retMacVerify= Ssc_Csm_MacVerify(Ssc_EcuUnlock_VerifyData, SSC_ECUUNLOCK_VERIFYBUFF_LENGTH,
                            SSC_RAM_KEY, 0, Ssc_EcuUnlock_MacToVerify, *macLength, SSC_C_EcuUnlock_RetryCount);
                    if (MAC_VER_SUCCESS == *retMacVerify)
                    {
                        /* MAC Verified [$Satisfies $SDD_SSC 143] */
                        ret = E_OK;
                    }
                    else
                    {
                        if(MAC_VER_FAIL_INV_KEY == *retMacVerify)
                        {
                            /* Compare key failed and the failure was not due to a SECP Error.
                                * [$Satisfies $SDD_SSC 447] */
                            *isSSC_SecurityAccessCompareKeyFailure=TRUE;
                            /* Compare key failed. [$Satisfies $SDD_SSC 144] */
                            ret = E_COMPARE_KEY_FAILED;
                        }
                        else
                        {
                            /* E_NOT_OK is returned if CompareKey fails but not due to MAC_VER_FAIL_INV_KEY */
                            ret = E_NOT_OK;
                        }
                    }
                    /* PRQA S 3469 2*/ /* Macros defined by the RTE*/
                    (void)Rte_Exit_Ea_Ssc_MacVer(); /* [$Satisfies $SDD_SSC 101] */
                }
            }

        }
        else
        {
            /* Extended Reflash seed previously generated but preconditions no longer met [$Satisfies $SDD_SSC 178] */
            /* can't continue. will return E_NOT_OK */
            *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
        }
    }
    else
    {
        *SSC_SecurityAccessLowerLevelChecked=TRUE;
        /* Process random seed Challenge [$Satisfies $SDD_SSC 177] */
        ret = Ssc_EcuUnlock_CompareKey(keyBuff,
                                        OpStatus,
                                        ErrorCode,
                                        SecurityLevel);
    }

    return ret;
}


/******************************************************************************
* Function    : Ssc_EcuUnlock_ExtendedReflash_CompareKey_HandleDcmInitial
* Description : a helper function of Ssc_EcuUnlock_ExtendedReflash_CompareKey, handles when opstatus is DCM_INITIAL
* Arguments   : Key - pointer to challenge key
*               OpStatus - status of current Dcm request
*               ErrorCode - pointer to variable where the error code is stored
*               SecurityLevel - Internal index of security levels data structures
*               CorrectSecurityLevelPassed - pointer to a boolean indicating if
*                                           the correct security level was passed
*               SSC_SecurityAccessLowerLevelChecked - pointer to a boolean indicating
*                                                     if a lower-level security access
*                                                     check was performed
*               isSSC_SecurityAccessCompareKeyFailure - pointer to a boolean indicating
*                                                       if a security access compare key
*                                                       failure occurred
* Return      : E_OK, E_NOT_OK, E_PENDING, or E_COMPARE_KEY_FAILED
******************************************************************************/
static Std_ReturnType Ssc_EcuUnlock_ExtendedReflash_CompareKey_HandleDcmInitial(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) keyBuff,
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) CorrectSecurityLevelPassed,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) SSC_SecurityAccessLowerLevelChecked,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) isSSC_SecurityAccessCompareKeyFailure,
    P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) macLength,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) retMacVerify
)
{
    Std_ReturnType ret = E_NOT_OK;
    uint8 MECData;

    /* Check Bypass [$Satisfies $SDD_SSC 118] */
    if (RTE_E_OK != Rte_Read_RP_MECData_GetMec(&MECData))
    {
        /* Can't continue. will return E_NOT_OK */
    }
    /* Check for SBA Validation and SBI Flag [$Satisfies $SDD_SSC 137] */
    else if (
    (FALSE != Ssc_SBAT_Get_SBI_Unlock_Flag()) ||
	
    (MECData > (uint8)0)
    )
    {
        /* Bypass [$Satisfies $SDD_SSC 138] [$Satisfies $SDD_SSC 139] */
        ret = E_OK;
    SSC_WRITE_SECURE_RAM(SSC_NVM_AddlAuth_Block_FP.NvmRamBlock[0U], RESET_VALUE);
    }
    else
    {
        /* No bypass, continue with compare key [$Satisfies $SDD_SSC 140] */
        ret = Ssc_EcuUnlock_ExtendedReflash_CompareKey_NoBypass(keyBuff,
                                                                OpStatus,
                                                                ErrorCode,
                                                                SecurityLevel,
                                                                CorrectSecurityLevelPassed,
                                                                SSC_SecurityAccessLowerLevelChecked,
                                                                isSSC_SecurityAccessCompareKeyFailure,
                                                                macLength,
                                                                retMacVerify);

    }
    /* Nothing to do, return E_NOT_OK */
    return ret;
}

/******************************************************************************
* Function    : Ssc_EcuUnlock_ExtendedReflash_CompareKey
* Description : Internal CompareKey function for security levels related to
*               Extended Reflash mode
* Arguments   : Key - pointer to challenge key
*               OpStatus - status of current Dcm request
*               SecurityLevel - Internal index of security levels data structures
* Return      : E_OK, E_NOT_OK, E_PENDING, or E_COMPARE_KEY_FAILED
******************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
																						VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																						P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																						VAR(uint8, AUTOMATIC) SecurityLevel)
{
    Std_ReturnType ret = E_NOT_OK;
    static Std_ReturnType compKeyRet = E_NOT_OK;
    boolean CorrectSecurityLevelPassed = FALSE;
    uint8 retMacVerify;
    boolean isSSC_SecurityAccessCompareKeyFailure = FALSE;
    boolean SSC_SecurityAccessLowerLevelChecked=FALSE;
    static boolean compKeyFirstTime = TRUE;
    static Dcm_NegativeResponseCodeType err = 0u;

    uint32 macLength = SSC_ECUNLOCK_MACLEN_TO_VERIFY * 8u;   /* Required by Csm_MacVerify to be in bits */
    /* OFF is defined in the compumethod for this interface/data type*/
    if (OFF != Rte_DRead_RP_PowerMode_VehiclePowerMode())
    {
        /* Can't continue. will return E_NOT_OK [$Satisfies $SDD_SSC 171] */
        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
    }
    else
    {
        switch (OpStatus)
        {
            case DCM_INITIAL:
                compKeyFirstTime = TRUE;
                err = 0u;
                compKeyRet = Ssc_EcuUnlock_ExtendedReflash_CompareKey_HandleDcmInitial(Key,
                                                                                OpStatus,
                                                                                &err,
                                                                                SecurityLevel,
                                                                                &CorrectSecurityLevelPassed,
                                                                                &SSC_SecurityAccessLowerLevelChecked,
                                                                                &isSSC_SecurityAccessCompareKeyFailure,
                                                                                &macLength,
                                                                                &retMacVerify);
                if(compKeyRet != E_PENDING)
                {
                    /* Reset this flag sue to process done then clearing NvM */
                    ssc_ExtendedReflash_RandomSeed = FALSE;
                }
                /* Jump to E_PENDING for clearing NvM in next call again */
                ret = E_PENDING;
                break;
            case DCM_PENDING:
                if(compKeyFirstTime != FALSE)
                {
                    ret = Ssc_EcuUnlock_ExtendedReflash_HandlePending_RandomSeed(Key,
                                                                                 OpStatus,
                                                                                 ErrorCode,
																		         SecurityLevel,
																		         &compKeyFirstTime,
																		         &SSC_SecurityAccessLowerLevelChecked,
																		         &compKeyRet);
                }
                else
                {
                   ret = Ssc_EcuUnlock_ExtendedReflash_HandlePending_ErrorStatus(ErrorCode,
                                                                                 &err,
                                                                                 &compKeyRet);
                }
                break;
            case DCM_CANCEL:
            case DCM_FORCE_RCRRP_OK:
                Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
                ret = E_OK;
                break;
            default:
                /* Nothing to do */
                break;
        }
    }
    if(SSC_SecurityAccessLowerLevelChecked==FALSE)
    {
    	/*Notify the SUM_SOH in case Security Access Compare Key failures occurred
    	 * [$Satisfies $SDD_SSC 447] */
    	Ssc_Soh_Notify_SecurityAccess_CompareKey_Failures(isSSC_SecurityAccessCompareKeyFailure);
    }
    /* by default, ret is E_NOT_OK, unless set to PENDING or OK or E_COMPARE_KEY_FAILED above.
     ** if it's E_NOT_OK or E_COMPARE_KEY_FAILED, then there was an error, in which case, the flags related to this
     ** level should be reset to default. */
    if (ret == E_NOT_OK)
    {
        /* [$Satisfies $SDD_SSC 144] [$Satisfies $SDD_SSC 145] [$Satisfies $SDD_SSC 146] */
        Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
    }

    return (ret);
}
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_HandlePending_ErrorStatus(
                                                                        P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                                                        const Dcm_NegativeResponseCodeType* err,
																		const Std_ReturnType* compKeyRet)
{
    /* Initiate E_NOT_OK to ensure the final return is compKeyRet value only if the write successfully */
    Std_ReturnType ret;
    ret = Ssc_EncryptedSessionKey_GetErrorStatus();
    if(ret == E_OK)
    {
        ret = *compKeyRet;
        *ErrorCode = *err;
    }
    else if(ret == E_NOT_OK)
    {
        *ErrorCode = *err;
    }
    else
    {
        /* Still E_PENDING */
    }
    return ret;
}
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_HandlePending_RandomSeed(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
																		VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																		P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																		VAR(uint8, AUTOMATIC) SecurityLevel,
																		boolean* cKfirstTime,
																		boolean* secALLcheck,
																		Std_ReturnType* compKeyRet)
{
    Std_ReturnType ret;
	if (TRUE == ssc_ExtendedReflash_RandomSeed)
    {
        *secALLcheck = TRUE;
        /* Process random seed Challenge [$Satisfies $SDD_SSC 177] */
        *compKeyRet = Ssc_EcuUnlock_CompareKey(Key,
                                   OpStatus,
                                   ErrorCode,
                                   SecurityLevel);
        /* Is the Key comparison completed */
        if(*compKeyRet != E_PENDING)
        {
           /* Comparison completed, then reset the flag for the random seed generation */
           ssc_ExtendedReflash_RandomSeed = FALSE;
        }
        /* Jump to E_PENDING for clearing NvM or CompareKey status is checked again.*/
        ret = E_PENDING;
    }
    else
    {   /* [$Satisfies $SDD_SSC 151] [$Satisfies $SDD_SSC 155] [$Satisfies $SDD_SSC 160] */
        ret = Ssc_EcuUnlock_Clear_SessionKey_and_Flag();
        *cKfirstTime = FALSE;
    }
    return ret;
}


/*
******************************************************************************
* Function:   Ssc_EcuUnlock_Clear_SessionKey_and_Flag
* Desc:       Called to clear encrypted session key and other extended reflash flags.
* Return:     E_NOT_OK, or E_PENDING
******************************************************************************
*/
static Std_ReturnType Ssc_EcuUnlock_Clear_SessionKey_and_Flag(void)
{
    uint32 i;
    /*PRQA S 2981 2*//* The initialization in this case is useful in order to avoid undesired returned values */
    Std_ReturnType ret = E_NOT_OK;
    /* Clear InitialReflashFlag [$Satisfies $SDD_SSC 150] [$Satisfies $SDD_SSC 151] */
    Ssc_main_set_nvm_InitialReflashFlag(0u);

    /* Clear ENCRYPTED_SESSION_KEY [$Satisfies $SDD_SSC 154] [$Satisfies $SDD_SSC 155] */
    /* The full Ssc_encrypted_session_key array (SSC_CSM_EXPORTRAMKEY_BUFFER_LENGTH) is cleared and
     * the Encrypted session key NvM RAM block (SSC_CSM_ENCRYPTED_SESSION_KEY_LENGTH) is updated. */
    SSC_UNLOCK_RAM();
    for (i = 0; i < SSC_CSM_EXPORTRAMKEY_BUFFER_LENGTH; i++)
    {
        Ssc_encrypted_session_key[i] = 0u;
    }
    SSC_LOCK_RAM();

    /* We only need to store 64 bytes. The Keyslot doesn't need to be written. */
    ret = Ssc_write_encrypted_session_key(Ssc_encrypted_session_key);

    /* E_PENDING is returned that indicate the write job is accepted by NvM */
    if(ret != E_PENDING)
    {
        /* NvM Write request failed. */
		ret = E_NOT_OK;
    }
    /* Clear InitialSecurityAccessLevelPassed */
    /* [$Satisfies $SDD_SSC 156] [$Satisfies $SDD_SSC 158] [$Satisfies $SDD_SSC 159] [$Satisfies $SDD_SSC 160] */
    Ssc_main_set_nvm_InitialSecurityLevelFlag(0xFFu);
    return ret;
}

/******************************************************************************
* Function    : Ssc_EcuUnlock_ExtendedReflash_GetSeed
* Description : Internal GetSeed function for security levels related to the
*               Extended Reflash mode.
* Arguments   : OpStatus - status of current Dcm request
*               Seed - Output buffer for the seed value
*               ErrorCode - Output buffer for error code
*               SecurityLevel - Internal index of security levels data structures
* Return      : E_OK, E_NOT_OK, or E_PENDING
******************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EcuUnlock_ExtendedReflash_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
										     P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
										     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
										     VAR(uint8, AUTOMATIC) SecurityLevel)
{
    Std_ReturnType ret = E_NOT_OK;
    uint16 j;
    uint8 * const SeedBuff = Seed;
    uint8 MECData;

    /* OFF is defined in the compumethod for this interface/data type*/
    if (OFF != Rte_DRead_RP_PowerMode_VehiclePowerMode())
    {
        /* [$Satisfies $SDD_SSC 170] */
        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
    }
    else
    {
        switch (OpStatus)
        {
            case DCM_INITIAL:
            case DCM_PENDING:
				/* Start SBAT Validation. [$Satisfies $SDD_SSC 113] */
                if ( FALSE != Ssc_SBAT_Get_Validation_InProgress() )
                {
                	ret = E_PENDING;

                }
                /* [$Satisfies $SDD_SSC 118] */
                else if (RTE_E_OK != Rte_Read_RP_MECData_GetMec(&MECData))
                {
                    /* [$Satisfies $SDD_SSC 135] */
                    *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
                }
                else
                {
                    if (
                    (Ssc_SBAT_Get_SBI_Unlock_Flag() == FALSE) &&
                    
                    (MECData == 0u)
                    )
                    {
                    	ret = Ssc_EcuUnlock_ExtendedReflash_GenerateSeed(OpStatus, SeedBuff, ErrorCode, SecurityLevel);
                    }
                    else
                    {
                        /* Bypass [$Satisfies $SDD_SSC 124] [$Satisfies $SDD_SSC 125] */
                        Ssc_SecuritySeeds[SecurityLevel][0] = Ssc_SecurityLevelLookup[SecurityLevel];
                        for (j = 0; j < SSC_ECUID_LENGTH; j++)
                        {
                            Ssc_SecuritySeeds[SecurityLevel][j + 1u] = 0xFFu;
                            SeedBuff[j] = 0xFFu;
                        }
                        for (j = 0; j < SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH; j++ )
                        {
                            Ssc_SecuritySeeds[SecurityLevel][j + SSC_ECUID_LENGTH + 1u] = 0xFFu;
                            SeedBuff[j + SSC_ECUID_LENGTH] = 0xFFu;
                        }
                        ret = E_OK;
                    }
                }
                break;
            case DCM_CANCEL:
            case DCM_FORCE_RCRRP_OK:
                Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
                ret = E_OK;
                break;
            default:
                /* Nothing to do */
                break;
        }
    }
    /* by default, ret is E_NOT_OK, unless set to pending or ok above.
    ** if it's E_NOT_OK, then there was an error, in which case, the flags related to this
    ** level should be reset to default. */
    if (ret == E_NOT_OK)
    {
        /* [$Satisfies $SDD_SSC 135] */
        Ssc_EcuUnlock_SecuritySessionEnd(SecurityLevel);
    }

    return (ret);
}


/******************************************************************************
* Sub-function : Ssc_EcuUnlock_ExtendedReflash_GenerateSeed
* Description  : Helper function to generate a seed for the security level.
* Arguments    : SecurityLevel - Internal index of security levels data structures
*                SeedBuff - Output buffer for the seed value
*                ErrorCode - Output buffer for error code
* Return       : E_OK or E_NOT_OK
******************************************************************************/
static Std_ReturnType Ssc_EcuUnlock_ExtendedReflash_GenerateSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) SeedBuff,
                                    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                    VAR(uint8, AUTOMATIC) SecurityLevel)
{
    uint16 j;
    boolean InitialReflashFlag;
    Std_ReturnType ret = E_NOT_OK;
    boolean CorrectSecurityLevelPassed = FALSE;
    uint8 encrypted_session_key_stored;

    /* No bypass. Generate Seed [$Satisfies $SDD_SSC 126] */
    encrypted_session_key_stored = Ssc_is_encrypted_session_key_written();
    InitialReflashFlag = Ssc_Main_GetNvm_InitialReflashFlag();

    /* [$Satisfies $SDD_SSC 158] */
    if ((Ssc_SecurityLevelLookup[SecurityLevel] + 1u) == (Ssc_Main_GetNvm_InitialSecurityAccessLevelPassed() + 0x10u))
    {
        CorrectSecurityLevelPassed = TRUE;
    }

    /* Check the preconditions [$Satisfies $SDD_SSC 172] */
    if ((ENCRYPTED_SESSION_KEY_WRITTEN == encrypted_session_key_stored)
            && (FALSE != InitialReflashFlag)
            && (FALSE != CorrectSecurityLevelPassed))
    {
        /* Generate a 31 byte Seed (ECU_ID[16] | 0xFF[15]). [$Satisfies $SDD_SSC 174] */
        if (Ssc_EcuId_Valid == FALSE)
        {
            /* Try again to Get EcuID from NVM */
            if (Ssc_EcuUnlockGetEcuID() == FALSE)
            {
                /* [$Satisfies $SDD_SSC 135] */
                *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
            }
        }

        /* The Ssc_EcuUnlockGetEcuId() will set EcuId_Valid to TRUE if it succeeds. */
        if (Ssc_EcuId_Valid != FALSE)
        {
            Ssc_SecuritySeeds[SecurityLevel][0] = Ssc_SecurityLevelLookup[SecurityLevel];

            /* Build Seed. The stored seed has 1 byte for the Security Level */
            for (j = 0; j < SSC_ECUID_LENGTH; j++)
            {
                Ssc_SecuritySeeds[SecurityLevel][j + 1u] = Ssc_EcuId[j];
                SeedBuff[j] = Ssc_EcuId[j];
            }

            for (j = 0; j < SSC_SECURITYACCESS_RANDOM_NUMBER_LENGTH; j++ )
            {
                /* Save Seed. The stored seed has 1 byte for the Security Level */
                Ssc_SecuritySeeds[SecurityLevel][j + SSC_ECUID_LENGTH + 1u] = 0xFFu;
                SeedBuff[j + SSC_ECUID_LENGTH] = 0xFFu;
            }

            ret = E_OK;
        }
        else
        {
            /* [$Satisfies $SDD_SSC 135] */
            *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
        }
    }
    else
    {
        /* Call the GetSeed function for generating a random seed [$Satisfies $SDD_SSC 173] */
        ret = Ssc_EcuUnlock_GetSeed(OpStatus, SeedBuff, ErrorCode, SecurityLevel);
        if (E_OK == ret)
        {
            /* Save the random seed state for Extended Reflash Security Level */
            ssc_ExtendedReflash_RandomSeed = TRUE;
        }
    }
    return ret;
}

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
* @def_sdd{181}
* SecurityAccess_01_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x01 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_1)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 181]*/
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_01_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_CompareKey(Key,
                                    OpStatus,
                                    ErrorCode,
                                    SSC_SEC_LEVEL_01);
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
* @def_sdd{180}
* SecurityAccess_01_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x01 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_1)
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 180] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_01_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_01);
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
* @def_sdd{183}
* SecurityAccess_03_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x03 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_2)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 183] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_03_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_CompareKey(Key,
                                    OpStatus,
                                    ErrorCode,
                                    SSC_SEC_LEVEL_03);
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
* @def_sdd{182}
* SecurityAccess_03_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x03 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]   Dcm_OpStatusType
*@param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_2)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 182] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_03_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_03);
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
* @def_sdd{185}
* SecurityAccess_05_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x05 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_3)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 185] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_05_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_CompareKey(Key,
                                    OpStatus,
                                    ErrorCode,
                                    SSC_SEC_LEVEL_05);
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
* @def_sdd{184}
* SecurityAccess_05_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x05 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]  Dcm_OpStatusType
*@param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_3)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 184] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_05_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_05);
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
* @def_sdd{187}
* SecurityAccess_09_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x09 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_5)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 187] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_09_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_CompareKey(Key,
                                    OpStatus,
                                    ErrorCode,
                                    SSC_SEC_LEVEL_09);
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
* @def_sdd{186}
* SecurityAccess_09_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x09 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]   Dcm_OpStatusType
*@param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_5)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 186] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_09_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_09);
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
* @def_sdd{189}
* SecurityAccess_0B_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x0B provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_6)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 189] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_0B_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_CompareKey(Key,
                                    OpStatus,
                                    ErrorCode,
                                    SSC_SEC_LEVEL_0B);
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
* @def_sdd{188}
* SecurityAccess_0B_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x0B provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]  Dcm_OpStatusType
*@param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_6)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 188] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_0B_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_0B);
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
* @def_sdd{191}
* SecurityAccess_0D_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x0D provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_7)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 191] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_0D_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_CompareKey(Key,
                                    OpStatus,
                                    ErrorCode,
                                    SSC_SEC_LEVEL_0D);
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
* @def_sdd{190}
* SecurityAccess_0D_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x0D provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]  Dcm_OpStatusType
*@param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_7)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 190] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_0D_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_0D);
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
* @def_sdd{193}
* SecurityAccess_11_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x11 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_9)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 193] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_11_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_ExtendedReflash_CompareKey(Key,
                                                    OpStatus,
                                                    ErrorCode,
                                                    SSC_SEC_LEVEL_11);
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
* @def_sdd{192}
* SecurityAccess_11_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x11 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]  Dcm_OpStatusType
*@param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_9)
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 192] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_11_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_ExtendedReflash_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_11);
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
* @def_sdd{195}
* SecurityAccess_13_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x13 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_10)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 195] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_13_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_ExtendedReflash_CompareKey(Key,
                                                    OpStatus,
                                                    ErrorCode,
                                                    SSC_SEC_LEVEL_13);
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
* @def_sdd{194}
* SecurityAccess_13_GetSeed implementation.
*
* This runnable implements the GetSeed service of the Security Level 0x13 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
*
*@param[in]  Dcm_OpStatusType
*@param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_10)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 194] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_13_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_ExtendedReflash_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_13);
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
* @def_sdd{197}
* SecurityAccess_15_CompareKey implementation.
*
* This runnable implements the CompareKey service of the Security Level 0x15 provided to the Dcm module through a C/S interface.
*
* @sat_srs_ecun{095} @sat_srs_ecun{096} @sat_srs_ecun{125}
*
*@param[in]  P2CONST(DCMDSPSECURITYKEYSIZE_11)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* [$Satisfies $SDD_SSC 197] */
/* [$Satisfies $SDD_SSC 102] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_15_CompareKey(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Key,
                                                                     VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                     P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_ExtendedReflash_CompareKey(Key,
                                                    OpStatus,
                                                    ErrorCode,
                                                    SSC_SEC_LEVEL_15);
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
 * @def_sdd{196}
 * SecurityAccess_15_GetSeed implementation.
 *
 * This runnable implements the GetSeed service of the Security Level 0x15 provided to the Dcm module through a C/S interface.
 *
 * @sat_srs_ecun{093} @sat_srs_ecun{094} @sat_srs_ecun{124}
 *
 * @param[in]  Dcm_OpStatusType
 * @param[out]  CONSTP2VAR(DCMDSPSECURITYSEEDSIZE_11)
 * @param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
 * @return Std_ReturnType
 */
/* [$Satisfies $SDD_SSC 102] [$Satisfies $SDD_SSC 196] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_15_GetSeed(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Seed,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    return Ssc_EcuUnlock_ExtendedReflash_GetSeed(OpStatus, Seed, ErrorCode, SSC_SEC_LEVEL_15);
}
/**
* @}
* @}
*/
#define SSC_INITIALEXTENDEDREFLASH_GENERAL_ERROR (0x11u)
#define SSC_INITIALEXTENDEDREFLASH_SUCCESS       (0x00u)
/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 *
 * @brief SecurityAccess_InitiateExtendedReflash_21E implementation.
 *
 *  This runnable implements the RID 0x021E Diagnostic Initiate Extended Reflash provided to the Dcm module through a C/S interface.
 *
 * @param[in]  Dcm_OpStatusType
 * @param[out] CONSTP2VAR(uint8)
 * @param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
 * @return Std_ReturnType
 * @sat_srs_ssc{165}
 */
/* [$Satisfies $SDD_SSC 166] */
/* PRQA S 1503 4*/ /* This function will be called by DCM */
/* PRQA S 0624 3*/ /* This function is not generated, the  DataOut type is compliant with the original one.*/
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SecurityAccess_InitiateExtendedReflash_21E(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                   P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
                                                                                   P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    boolean subfunctionpassed = TRUE;
    /*PRQA S 2981 2*//* The initialization in this case is useful in order to avoid undesired returned values */
    Std_ReturnType ret = E_NOT_OK;
    static boolean firstWrite = TRUE;
    /* The variable to indicate the writing is needed or not */

    /* [$Satisfies $SDD_SSC 167] */
    *DataOut_DcmDspStartRoutineOutSignal_0 = SSC_INITIALEXTENDEDREFLASH_GENERAL_ERROR;

    switch (OpStatus)
    {
        case DCM_INITIAL:
            firstWrite = TRUE;
            /* OFF is defined in the compumethod for this interface/data type [$Satisfies $SDD_SSC 162] */
            if (OFF == Rte_DRead_RP_PowerMode_VehiclePowerMode())
            {
            	/*[$Satisfies $SDD_SSC 104] */
            	Dcm_SecLevelType secLevel;
                (void)Rte_Call_RP_DcmService_GetSecurityLevel_GetSecurityLevel(&secLevel);

                switch(secLevel)
                {
                    case SSC_DCM_SLEVEL_01:
                    	/*[$Satisfies $SDD_SSC 163] */
                        Ssc_main_set_nvm_InitialSecurityLevelFlag(Ssc_SecurityLevelLookup[SSC_SEC_LEVEL_01] + 1u);
                    break;

                    case SSC_DCM_SLEVEL_03:
                        /*[$Satisfies $SDD_SSC 163] */
                        Ssc_main_set_nvm_InitialSecurityLevelFlag(Ssc_SecurityLevelLookup[SSC_SEC_LEVEL_03] + 1u);
                    break;

                    case SSC_DCM_SLEVEL_05:
                        /*[$Satisfies $SDD_SSC 163] */
                        Ssc_main_set_nvm_InitialSecurityLevelFlag(Ssc_SecurityLevelLookup[SSC_SEC_LEVEL_05] + 1u);
                    break;

                    default:
                        Ssc_main_set_nvm_InitialSecurityLevelFlag(0xFFu); /* erase it */
                        subfunctionpassed = FALSE;
                    break;
                }

            }
            else
            {
                subfunctionpassed = FALSE;
            }

            if ((subfunctionpassed == FALSE) || (Ssc_Session_Key_Valid == FALSE))
            {
                /* Session Key hasn't been generated, return error. [$Satisfies $SDD_SSC 168] */
                *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
                ret = E_NOT_OK;
                break;
            }
    		else
    		{
    			ret = InitiateExtendedReflash_021E_Job_Request(DataOut_DcmDspStartRoutineOutSignal_0);

    			if (TRUE == KeyLoaded_Failed)
    			{
    				KeyLoaded_Failed = FALSE;
    				break;
    			}
}

            /* PRQA S 2003 3*/ /* The preceding 'switch' clause has been meant without jump statement */
        case DCM_PENDING:
            if(firstWrite != FALSE)
            {
                ret = Ssc_InitiateExtendedReflash_HandleWritingStatus(DataOut_DcmDspStartRoutineOutSignal_0);
                firstWrite = FALSE;
            }
            else
            {
                ret = Ssc_InitiateExtendedReflash_WriteStatus(DataOut_DcmDspStartRoutineOutSignal_0);
            }
            break;
        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
        default:
            ret = E_OK;
            break;
    }
    return (ret);
}

static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_InitiateExtendedReflash_HandleWritingStatus(P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut)
{
	Std_ReturnType ret;
    boolean isNvMWriting;

    /* PRQA S 2003 3*/ /* The preceding 'switch' clause has been meant without jump statement */
    isNvMWriting = SecurityAccess_InitiateExtendedReflash_21E_HandleDcmPending(dataOut);
    if(isNvMWriting)
    {
        ret = E_PENDING;
    }
    else
    {
        ret = E_OK;
    }
    return ret;
}
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_InitiateExtendedReflash_WriteStatus(P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut)
{
    Std_ReturnType ret;
    ret = Ssc_EncryptedSessionKey_GetErrorStatus();
    if(ret == E_OK)
    {
        *DataOut = SSC_INITIALEXTENDEDREFLASH_SUCCESS;
    }
    else if(ret == E_NOT_OK)
    {
        *DataOut = SSC_INITIALEXTENDEDREFLASH_GENERAL_ERROR;
        ret = E_OK;
    }
    else
    {
        /* NvM WriteBlock is still pending. */
        ret = E_PENDING;
    }
     return ret;
}
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_EncryptedSessionKey_GetErrorStatus(void)
{
   /* Request NvM_GetErrorStatus. */
   Ssc_NvmGetErrorStatus(&SSC_NVMEncryptedSessionKey_FP,
        				ERR_SSC_NVM_ENCRYPTEDSESSIONKEY_WRITE_FAIL,
                        &Ssc_LastRequestResult_EncryptedSessionKey);
   return Ssc_LastRequestResult_EncryptedSessionKey;
}
static FUNC(boolean, SUM_SSC_CODE) SecurityAccess_InitiateExtendedReflash_21E_HandleDcmPending(P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0)
{
    uint8 writeStatus;
    boolean isNvMWriting = FALSE;
    {
	/* [$Satisfies $SDD_SSC 166] Part c */
	SSC_WRITE_SECURE_RAM(wrapped_encryptedSessionKey_length,SSC_CSM_EXPORTRAMKEY_BUFFER_LENGTH);

	if (FALSE == Ssc_Csm_RbSheExportRamKey(Ssc_encrypted_session_key,
			                               &wrapped_encryptedSessionKey_length,
			                               SSC_C_EcuUnlock_RetryCount))
	{
		/* Read error codes from BswM [$Satisfies $SDD_SSC 167] */
		*DataOut_DcmDspStartRoutineOutSignal_0 = Ssc_GetSECP_Error();
	}
	else
	{
            isNvMWriting = TRUE;
            writeStatus = Ssc_write_encrypted_session_key(Ssc_encrypted_session_key);
            /* E_PENDING is returned here that means the write job is accepted by NVM module in BSW */
            if (writeStatus != E_PENDING)
            {
                *DataOut_DcmDspStartRoutineOutSignal_0 = SSC_INITIALEXTENDEDREFLASH_GENERAL_ERROR;
                isNvMWriting = FALSE;
            }
        }
	}

    return isNvMWriting;
}

static Std_ReturnType InitiateExtendedReflash_021E_Job_Request(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0)
{
	/*PRQA S 2981 2*//* The initialization in this case is useful in order to avoid undesired returned values */
	Std_ReturnType ret = E_NOT_OK;


	/* [$Satisfies $SDD_SSC 166] Part a and b */
	if (FALSE == Ssc_Csm_RbSheLoadPlainKey(Ssc_Session_Key, SSC_SESSION_KEY_LENGTH, SSC_C_EcuUnlock_RetryCount))
	{
		/* Read error codes from BswM [$Satisfies $SDD_SSC 167] */
		*dataOut0 = Ssc_GetSECP_Error();

		KeyLoaded_Failed = TRUE;

		/* for readability, return here */
		ret = E_OK;
	}
	/* Don't want a break here, fall down to DCM_PENDING to finish this job */

	return (ret);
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
* ReadMemorySecurityVerification implementation.
*
* This runnable implements the ReadMemorySecurityVerification operation of the SSC_DIAG_ReadMemorySecurityVerification interface with the SUM_DIAG module.
* It checks the ranges of memory access requests according to the areas defined in the SscConfigSet/SscMemoryRange container.
*
*
*@param[in]  P2CONST(uint8) Memory adress
*@param[in]  uint16 Memory size
*@return Std_ReturnType
*/
/* PRQA S 1503 3*/ /* This function will be called by DIAG */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) ReadMemorySecurityVerification(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) RequestData,
                                                                       VAR(uint16, AUTOMATIC) DataSize)

{
    const uint8* memoryStart = RequestData;
	/* PRQA S 0488 1 *//* Justification: pointer arithmetic is required and safe in this context */
    const uint8* memoryEnd = RequestData + DataSize - 1u;
    Std_ReturnType ret = E_NOT_OK;
    uint8 numRanges = 0;
    boolean in_default = FALSE;
    boolean in_unlock = FALSE;

    boolean in_whitelist = FALSE;
    uint8 RMECData;


    Dcm_SecLevelType secLevel;

    /*[$Satisfies $SDD_SSC 104]*/
    (void)Rte_Call_RP_DcmService_GetSecurityLevel_GetSecurityLevel(&secLevel);

    /* Addition of start address and data size shall not cause overflow */
    if (memoryEnd >= memoryStart)
    {
	/*Check Range for Unlock Defult range.*/
		if ((memoryStart >= Ssc_DefaultMemoryRanges[0].addressRangeStart)
		     && (memoryEnd <= Ssc_DefaultMemoryRanges[0].addressRangeEnd))
        {
            in_default = TRUE;
            numRanges++;
        }

	/*Check Range for Unlock memory range.*/
		if ((memoryStart >= Ssc_UnlockMemoryRanges[0].addressRangeStart)
		     && (memoryEnd <= Ssc_UnlockMemoryRanges[0].addressRangeEnd))
		{
            in_unlock = TRUE;
            numRanges++;
        }
	/*Check Range for Whitelisted memory range.*/
		if ((memoryStart >= Ssc_WhitelistedMemoryRanges[0].addressRangeStart)
			&& (memoryEnd <= Ssc_WhitelistedMemoryRanges[0].addressRangeEnd))
		{
            in_whitelist = TRUE;
            numRanges++;
        }
        /* RequestData shall consist of only one range and shall contain a valid memory area */
        if ((1u == numRanges)
         && (in_default == FALSE)
        )
        {
            RMECData = Ssc_Get_RMEC_Value();
            /* If memory area included in a Whitelisted range, check RMEC value and unlocked Security Level */
            if ((FALSE != in_whitelist)
                && ((RMECData > 0u)
                    || (SSC_DCM_SLEVEL_09 == secLevel)
                    || (SSC_DCM_SLEVEL_0B == secLevel)))
            {
                ret = E_OK;
            }
            /* If memory area included in an Unlock range, check unlocked Security Level */
            if ((FALSE != in_unlock)
                && ((SSC_DCM_SLEVEL_09 == secLevel)
                    || (SSC_DCM_SLEVEL_0B == secLevel)))
            {
                ret = E_OK;
            }
        }
        else
        {
    	    /*Nothing to do. Ret E_NOT_OK (Sure for the defaul range)*/
        }
    }
    else
	{
	    /*Nothing to do. Ret E_NOT_OK*/
    }
    return ret;

}
/*
******************************************************************************
* Function:   Ssc_check_IVMAS_init
* Desc:       This function is called to check IVMAS at main_init. It verifies if all messages
* 			  are disabled.
* Inputs:     none.
* Return:     FALSE: If all messages are disabled
* 			  TRUE: If at least one message is enabled.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* PRQA S 1532 1*/ /*PRQA S 1503 1*//* Actually it is used only once, in future it can be used more than once */
FUNC(boolean, SUM_SSC_CODE) Ssc_check_IVMAS_init(void)
{
	boolean Message_Ivmas;
	/* PRQA S 3205 5*/ /*PRQA S 1503 1*//* It is up to project configurations */
	boolean pduDisabled = FALSE;
	uint16 i, k;
	Std_ReturnType retRTE_DisTxPdu;

	Message_Ivmas = FALSE;

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
    for(i=0;(i<SSC_NUM_RX_SECURED_MESSAGES)&&(Message_Ivmas == FALSE);i++)
    {
     for(k=0u; (k<Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber)
                &&(Message_Ivmas == FALSE); k++)
     {
       if (TRUE == Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[k].EntryEnabled())
       {
         Message_Ivmas = TRUE;
       }
     }
    }
#endif

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
    /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
    for(i=0;(i<SSC_NUM_TX_SECURED_MESSAGES)&&(Message_Ivmas == FALSE);i++)
    {
        if(Ssc_TxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
        {
        	/* In case Service Protocol, disable Tx PDU is not applicable */
        	retRTE_DisTxPdu = RTE_E_OK;
        	pduDisabled = FALSE;
        }
        else
        {
        	retRTE_DisTxPdu = Ssc_TxMessage_Configuration[i].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
        }

    	if((retRTE_DisTxPdu == RTE_E_OK)&&(pduDisabled == FALSE))
    	{
    		Message_Ivmas = TRUE;
    	}
    }
#endif

    return Message_Ivmas;
}
/* PRQA S 1503 1*/ /* PRQA S 1532 1*//* Actually it is used only once, in future it can be used more than once */
FUNC(boolean, SUM_SSC_CODE) check_second_condition_Ivmas(void)
{
	boolean Message_Ivmas = TRUE;
	/* PRQA S 3205 3 */ /* It is up to project configurations */
	uint16 i,k;
	boolean pduDisabled = FALSE;
	Std_ReturnType retRTE_DisTxPdu;

	/* PRQA S 3469 2*/ /*Function-like macro defined by the RTE*/
    /* PRQA S 3415 1*/ /* The getter function in known to have no side-effect*/
	if((Rte_CData_MAC_OPS_CAL() == SSC_MAC_OPS_CAL_DEV_ONLY_CAL_ALLOWED) && (Ssc_SBAT_Get_SBI_MAC_Flag() == TRUE))
    {
	   Message_Ivmas = FALSE;
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
      /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
      for(i=0; (i<SSC_NUM_RX_SECURED_MESSAGES)&&(Message_Ivmas == FALSE);i++)
      {
       /* Process the Tentative Counter if the MACT entry is enabled. */
       for(k=0u; (k<Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber)
                  &&(Message_Ivmas == FALSE); k++)
       {
         if (FALSE != Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[k].EntryEnabled())
         {
            if(MAC_MSG_CAL.MAC_MSG_CAL_Entry[i].get_MSG_MAC_STATUS() != SSC_MSG_MAC_STATUS_BYPASS)
           {
             Message_Ivmas = TRUE;
           }
         }
       }
      }
#endif

#if (SSC_NUM_TX_SECURED_MESSAGES > 0u)
      /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
      for(;(i<(SSC_NUM_RX_SECURED_MESSAGES+SSC_NUM_TX_SECURED_MESSAGES))&&(Message_Ivmas == FALSE);i++)
      {
        if(Ssc_TxMessage_Configuration[(i-SSC_NUM_RX_SECURED_MESSAGES)].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
        {
        	/* In case Service Protocol, disable Tx PDU is not applicable */
        	retRTE_DisTxPdu = RTE_E_OK;
        	pduDisabled = FALSE;
        }
        else
        {
        	retRTE_DisTxPdu = Ssc_TxMessage_Configuration[(i-SSC_NUM_RX_SECURED_MESSAGES)].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
        }

       if((retRTE_DisTxPdu == RTE_E_OK)&&(pduDisabled == FALSE))
       {
         if(MAC_MSG_CAL.MAC_MSG_CAL_Entry[i].get_MSG_MAC_STATUS() != SSC_MSG_MAC_STATUS_BYPASS)
         {
           Message_Ivmas = TRUE;
         }
       }
      }
#endif
    }
	return Message_Ivmas;
}
/*
******************************************************************************
* Function:   Ssc_EcuUnlock_Get_Ivmas
* Desc:       Called to check the Ivmas validity.
* Inputs:     none.
* Return:     boolean - Ivmas.
******************************************************************************
*/
/* PRQA S 1532 1*/ /* Actually it is used only once, in diffent configurations it can be used more than once */
FUNC(void, SUM_SSC_CODE) Ssc_Set_Ivmas(boolean set_Ivmas)
{
    SSC_WRITE_SECURE_RAM(Ivmas, set_Ivmas);
    /*[$Satisfies $SDD_SSC 558]*/
    /*copy the IVMAS data to PPORT PP_SSC_SWC_IVMAS */
    (void)Rte_Write_PP_SSC_SWC_IVMAS_IVMAS_Enabled(set_Ivmas);
}

/*
******************************************************************************
* Function:   Ssc_EcuUnlock_Get_Ivmas
* Desc:       Called to check the Ivmas validity.
* Inputs:     none.
* Return:     boolean - Ivmas.
******************************************************************************
*/
/* PRQA S 1532 1*/ /* Actually it is used only once, in future it can be used more than once */
FUNC(boolean, SUM_SSC_CODE) Ssc_Get_Ivmas(void)
{
	/*[$Satisfies $SDD_SSC 116]*/
	return Ivmas;
}

#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON)
/*
******************************************************************************
* Function:   Ssc_KeyDerivationFunction
* Desc:       Create additional keys from another key initially provisioned to the ECU
* Return:     boolean - success.
******************************************************************************
*/
/* [$Satisfies $SDD_SSC 448]  [$Satisfies $SDD_SSC 449] [$Satisfies $SDD_SSC 450]*/
/* PRQA S 1505 1*/ /* Actually it is used only once, in future it can be used more than once */
FUNC(boolean, SUM_SSC_CODE) Ssc_KeyDerivationFunction(void)
{
	boolean success;

	SSC_WRITE_SECURE_RAM(Ssc_RID04DB_04DC_KeyLen, SSC_SESSION_KEY_LENGTH);
	/* PRQA S 3469 2*/ /* Required by RTE */
    (void)Rte_Enter_EA_Ssc_MacGen(); /* Because of Csm_MacGenerate(): The user of this function must ensure exclusive access for this Csm service */
    success = Ssc_Csm_MacGenerate(SSC_RID_4DB_4DC_InputData, 32u, SSC_UNLOCK_ECU_KEY, 0u, SSC_RID_4DB_4DC_Session_Key, &Ssc_RID04DB_04DC_KeyLen, SSC_C_KeyProvisionBusy_RetryCount);
	/* PRQA S 3469 2*/ /* Required by RTE */
    (void)Rte_Exit_EA_Ssc_MacGen();
    return success;
}

/*
******************************************************************************
* Function:   Ssc_EncryptedReadServices_GenerateKey
* Return:     boolean - success.
******************************************************************************
*/
/* [$Satisfies $SDD_SSC 454] */
/* PRQA S 1505 1*/ /* Actually it is used only once, in future it can be used more than once */
FUNC(boolean, SUM_SSC_CODE) Ssc_EncryptedReadServices_GenerateKey(void)
{
	boolean success;
	uint8 i;

	/* Get EcuId and populate the input Data */
	success = Ssc_EcuUnlockGetEcuID();
	if( success == TRUE )
	{
		SSC_UNLOCK_RAM();
		for( i=0u; i<SSC_ECUID_LENGTH; i++ )
		{
			SSC_RID_4DB_4DC_InputData[i+10u] = Ssc_EcuId[i];
		}
		SSC_LOCK_RAM();

		/* Generate Encryption_key */
		success = Ssc_KeyDerivationFunction();
	}

	return success;
}

/*
******************************************************************************
* Function:   Ssc_SymEncrypt
* Desc:       Encrypt with CSM or CAL
* Inputs:     retrytimes
* Return:     boolean - success.
******************************************************************************
*/
/* PRQA S 1505 2*/ /* Actually it is used only once, in future it can be used more than once */
/* [$Satisfies $SDD_SSC 454] */
FUNC(boolean, SUM_SSC_CODE) Ssc_SymEncrypt(uint8 retrytimes)
{

	boolean success;
	/* PRQA S 3469 2*/ /* Unused variable */
	SUM_PARAM_UNUSED(retrytimes);

	if( Ssc_Csm_KeyElementManagement(SSC_CRYPTO_KE_CIPHER_IV, SSC_RID_4DB_4DC_InitVector, SSC_INIT_VEC_SIZE) != FALSE)
	{
		if( Ssc_Csm_Encrypt(SSC_RID_4DB_4DC_PlainTextBuffer, Ssc_RID04DB_04DC_Buff_length, SSC_RID_4DB_4DC_CipherTextBuff, &Ssc_RID04DB_04DC_Buff_length, SSC_CSM_RETRY_VALUE) != FALSE)
		{
			success = TRUE;
		}
		else
		{
			success = FALSE;
		}
	}
	else
	{
		success = FALSE;
	}

	return success;
}

/*
******************************************************************************
* Function:   Ssc_MacGenerate
* Desc:       Generate the MAC with CSM or CAL
* Inputs:     RetryTimes
* Return:     boolean - success.
******************************************************************************
*/
/* PRQA S 1505 2*/ /* Actually it is used only once, in future it can be used more than once */
/* [$Satisfies $SDD_SSC 454] */
FUNC(boolean, SUM_SSC_CODE) Ssc_MacGenerate(uint8 RetryTimes)
{
	boolean success;

	/* PRQA S 3469 4*/ /* Required by RTE */
	SSC_WRITE_SECURE_RAM(resultLength, SSC_RID04DB_04DC_MACRESULT_LEN);
	(void)Rte_Enter_EA_Ssc_MacGen(); /* Because of Csm_MacGenerate(): The user of this function must ensure exclusive access for this Csm service */
	success = Ssc_Csm_MacGenerate(SSC_RID_4DB_4DC_CipherTextBuff, Ssc_RID04DB_04DC_Buff_length, SSC_UNLOCK_ECU_KEY, 0u, SSC_RID_4DB_4DC_MacBuffer, &resultLength, RetryTimes);
	(void)Rte_Exit_EA_Ssc_MacGen();

	return success;
}

/*
******************************************************************************
* Function:   Ssc_EncryptedReadServices_PopulateRoutineStatusRecords
* Desc    :   Populate the Routine Status Records for RID 0x04DB or 0x04DC
* Out     :	  DataOut_EcuId, DataOut_EncryptedDataAndMAC
* Return  :   boolean - success.
******************************************************************************
*/
/* [$Satisfies $SDD_SSC 455] */
/* PRQA S 1505 1*/ /* Actually it is used only once, in future it can be used more than once */
FUNC(boolean, SUM_SSC_CODE) Ssc_EncryptedReadServices_PopulateRoutineStatusRecords(uint8 *DataOut_EcuId, uint8 *DataOut_EncryptedDataAndMAC)
{
	boolean success;
	uint32 i;

	success = Ssc_EcuUnlockGetEcuID();
	if( success == TRUE)
	{
		for( i=0u; i<SSC_ECUID_LENGTH; i++ )
		{
			DataOut_EcuId[i] = Ssc_EcuId[i];
		}

		/* Populate DataOut_EncryptedDataAndMAC */
		for( i=0u; i<Ssc_RID04DB_04DC_Buff_length; i++)
		{
			DataOut_EncryptedDataAndMAC[i] = SSC_RID_4DB_4DC_CipherTextBuff[i];
		}

		for( i=0u; i<resultLength; i++)
		{
			DataOut_EncryptedDataAndMAC[Ssc_RID04DB_04DC_Buff_length + i] = SSC_RID_4DB_4DC_MacBuffer[i];
		}
	}

	return success;
}

/*
******************************************************************************
* Function:   Ssc_EraseKey
* Desc:       Erase Key
* Inputs:     Key.
* Return:     void.
******************************************************************************
*/
/* PRQA S 1505 2*/ /* Actually it is used only once, in future it can be used more than once */
/* [$Satisfies $SDD_SSC 454] */
FUNC(void, SUM_SSC_CODE) Ssc_EraseEncryptionKey(void)
{
	uint8 i;

	SSC_UNLOCK_RAM();
	for (i = 0u; i <  SSC_DERIVED_KEY_LENGTH; i++)
	{
		SSC_RID_4DB_4DC_Session_Key[i] = 0u;
	}
	SSC_LOCK_RAM();
}


/******************************************************************************
 * Function name : Ssc_RID_04DB_04DC_EncryptionSteps
 * Description   : This function manages the encryptions steps for producing results
 * 				   for routines 0x4DB and 0x4DC
 * Parameter in  :
 * Parameter out : ecuid_out - Value of the ECU Identifier
 * 				 : dataout - Value of the encrypted data plus the MAC
 * 				 : retVal - Routine return values
 * 				 : errorCode - error code returned
 * Return value  : void
 *****************************************************************************/
static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_RID_04DB_04DC_EncryptionSteps(uint8 *ecuid_out,
																uint8 *dataout,
																uint32 *encr_data_len_out,
																uint16 *currentDataLen,
																Std_ReturnType *retVal,
		                                                        uint8 * const errorCode) {

	switch(SSC_RID_4DB_4DC_Rid_Status)
	{
		case SSC_RID_4DB_4DC_Encryption:
			 /* PRQA S 3469 4*/ /* Unused variable */
			SUM_PARAM_UNUSED(ecuid_out);
			SUM_PARAM_UNUSED(dataout);
			SUM_PARAM_UNUSED(encr_data_len_out);
			SUM_PARAM_UNUSED(currentDataLen);

			if(!Ssc_SymEncrypt(SSC_CSM_RETRY_VALUE)) {
				SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_Error;
				Ssc_EraseEncryptionKey();
				*errorCode = DCM_E_CONDITIONSNOTCORRECT;
				*retVal = E_NOT_OK;
			}
			else
			{
				SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_MAC_Gen;
				*retVal = E_PENDING;
			}

			break;
		case SSC_RID_4DB_4DC_MAC_Gen:
			/* PRQA S 3469 4*/ /* Unused variable */
			SUM_PARAM_UNUSED(ecuid_out);
			SUM_PARAM_UNUSED(dataout);
			SUM_PARAM_UNUSED(encr_data_len_out);
			SUM_PARAM_UNUSED(currentDataLen);

			if(!Ssc_MacGenerate(SSC_CSM_RETRY_VALUE)) {
				SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_Error;
				Ssc_EraseEncryptionKey();
				*errorCode = DCM_E_CONDITIONSNOTCORRECT;
				*retVal = E_NOT_OK;
			}
			else
			{
				SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_RoutineOk;
				*retVal = E_PENDING;
			}

			break;
		case SSC_RID_4DB_4DC_RoutineOk:
			if(!Ssc_EncryptedReadServices_PopulateRoutineStatusRecords(ecuid_out, dataout)) {
				*errorCode = DCM_E_CONDITIONSNOTCORRECT;
				*retVal = E_NOT_OK;
			}
			else
			{
				*errorCode = 0x00;
				*retVal = E_OK;
				*encr_data_len_out = Ssc_RID04DB_04DC_Buff_length;
				*currentDataLen = (uint16)(Ssc_RID04DB_04DC_Buff_length + resultLength);
			}

			/* Routine is completed: regardless of how it turned out, state erases the key and reset the status to PlainText generation */
			SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
			Ssc_EraseEncryptionKey();

			break;
		default:
			/* SSC_RID_4DB_4DC_Error on previous step, do nothing */
			/* PRQA S 3469 2*/ /* Unused variable */
			SUM_PARAM_UNUSED(ecuid_out);
			/* PRQA S 3469 2*/ /* Unused variable */
			SUM_PARAM_UNUSED(dataout);
			/* PRQA S 3469 2*/ /* Unused variable */
			SUM_PARAM_UNUSED(encr_data_len_out);
			/* PRQA S 3469 2*/ /* Unused variable */
			SUM_PARAM_UNUSED(currentDataLen);

			SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
			*errorCode = DCM_E_CONDITIONSNOTCORRECT;
			*retVal = E_NOT_OK;

		break;
	}
}
#endif


#if (Ssc_RID_04DB_Support == STD_ON)

/**
 * \defgroup Runnables
 * @{
 * \addtogroup OptionalsRIDs
 * @{
 */

/**
 * \name Runnable_SSC_RID_04DB_EncryptedDIDRead
 * \brief This function handles the request for RID 0x04DB.
 *
 * Routine function aligns itself to DCM status, implementing a Finite State Machine within in DCM
 * Pending status and the verification phase in DCM INITIAL status
 *
 * \param[in]  DataIn_RID_04DB_IN_NumberofDIDs          - Number of DIDs to be read
 * \param[in]  DataIn_RID_04DB_IN_DIDList               - List of DIDs Identifier to be read
 * \param[in]  OpStatus                                 - current Dcm operating status
 * \param[out] DataOut_RID_04DB_OUT_EcuId               - Array contains ECU Identifier
 * \param[out] DataOut_RID_04DB_OUT_Length              - Length of encrypted data
 * \param[out] DataOut_RID_04DB_OUT_EncryptedDataAndMAC - Array contains CipherTex and MAC data
 * \param[out] currentDataLength						- length of cipherTex plus MAC data
 * \param[out] ErrorCode								- Error code produced from Routine execution steps
 * \return     											E_OK - Everything ok<br>
 * 		       											E_PENDING - Routine still in progress<br>
 * 		       											E_NOT_OK - Routine failed
 */
 /*[$Satisfies $SDD_SSC 451][$Satisfies $SDD_SSC 457] [$Satisfies $SDD_SSC 458]*/
/* PRQA S 1503 5*/ /* This function will be called by OS */
/* PRQA S 0624 2*/ /* Dynamic reference type to typedef generated by script and RTE */
/* PRQA S 1330 1*/ /* parameter identifiers are being defined in rte */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_RID_04DB_EncryptedDIDRead(VAR(Ssc_RID04DB_List_lengthType, AUTOMATIC) DataIn_RID_04DB_IN_NumberofDIDs,
                                                                               P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_RID_04DB_IN_DIDList,
                                                                               VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																			   P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_RID_04DB_OUT_EcuId,
                                                                               P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) DataOut_RID_04DB_OUT_Length,
                                                                               P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_RID_04DB_OUT_EncryptedDataAndMAC,
                                                                               P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)

{
	boolean step_esit;
	Std_ReturnType returnValue = E_NOT_OK;

	static uint16 dids[Ssc_MAX_NUMBER_OF_SUPPORTED_DID_FOR_RID_04DB];
	uint32 plainText_length;

	static 	boolean is_pending;
	static uint8 current_did;

    switch (OpStatus)
    {
        case DCM_INITIAL:
        	is_pending = FALSE;
            SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
            current_did = 0;
            Ssc_RID04DB_PlainText_Reset();

            /*
			 *  SECURITY_VERIFICATION_1: Number of DIDs not greater than the maximum supported and never greater than 10
			 *	SECURITY_VERIFICATION_2: All the DID ID in the request are among the DIDs supported
			 */
            /*[$Satisfies $SDD_SSC 459] [$Satisfies $SDD_SSC 452]*/
			if(TRUE == Ssc_RID04DB_CheckDIDList(DataIn_RID_04DB_IN_NumberofDIDs, DataIn_RID_04DB_IN_DIDList, dids, (uint16)Ssc_MAX_NUMBER_OF_SUPPORTED_DID_FOR_RID_04DB))
			{

				/* NO pending operation - clean buffer in order to delete reminders of previous values */
				/*[$Satisfies $SDD_SSC 460][$Satisfies $SDD_SSC 456]*/
				Sum_Ssc_ClearBuffer(SSC_RID_4DB_4DC_PlainTextBuffer, Ssc_MAX_RESP_BUFFER_LEN_4DB_4DC);
				returnValue = E_PENDING;
			}
			else
			{
				*ErrorCode = DCM_E_REQUESTOUTOFRANGE;
				returnValue = E_NOT_OK;
			}
        break;
        case DCM_PENDING:
        	switch(SSC_RID_4DB_4DC_Rid_Status)
        	{
        		case SSC_RID_4DB_4DC_PlainTextGeneration:

        			returnValue = E_OK;
        			/* Form the plain text to be encrypted */
        			/* Based on the DID IDs in dataIn0. obtain size and data of those DIDs */
        			/* Obtain buffer with the structure of data to be encrypted */
        			/*[$Satisfies $SDD_SSC 460]*/
					SSC_RID_4DB_4DC_Rid_Status = generateRID_04DB_PlainText(
							SSC_RID_4DB_4DC_PlainTextBuffer,
							dids,
							DataIn_RID_04DB_IN_NumberofDIDs,
							&plainText_length,
							&current_did,
							&returnValue,
							ErrorCode);

					/* update the length of the plaintext buffer */
					SSC_WRITE_SECURE_RAM(Ssc_RID04DB_04DC_Buff_length, plainText_length);
                break;
                case SSC_RID_4DB_4DC_GenerateKey:
					/* Generate encryption key */
					if(Ssc_EncryptedReadServices_GenerateKey())
                    {
                        SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_ExtractKey;
						returnValue = E_PENDING;
                    }
                    else
                    {
                        SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
                        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
						returnValue = E_NOT_OK;
						Ssc_EraseEncryptionKey();
                    }

                	break;
        		case SSC_RID_4DB_4DC_ExtractKey:
					/* load encryption key: Ssc_SymKeyExtract() */
					step_esit = Ssc_SymKeyExtract(SSC_CSM_RETRY_VALUE, &is_pending, SSC_RID_4DB_4DC_Session_Key, (uint32)16u);
					if(step_esit)
					{
						SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_Encryption;
                        returnValue = E_PENDING;

					}
					else {
						*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
						returnValue = E_NOT_OK;
						SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
						Ssc_EraseEncryptionKey();
					}

         break;

        case SSC_RID_4DB_4DC_Encryption:
        case SSC_RID_4DB_4DC_MAC_Gen:
        case SSC_RID_4DB_4DC_RoutineOk:
        default:

	        /* Call 3: Populate the routine response */
	        Ssc_RID_04DB_04DC_EncryptionSteps(DataOut_RID_04DB_OUT_EcuId, DataOut_RID_04DB_OUT_EncryptedDataAndMAC, DataOut_RID_04DB_OUT_Length, currentDataLength, &returnValue, ErrorCode);

	        break;
       }
       	break;
       case DCM_CANCEL:
       case DCM_FORCE_RCRRP_OK:
       default:
       		/* Call Ssc_EraseKey() to erase the key of RID 0x04DB stored in Secure RAM */
       		Ssc_RID04DB_PlainText_Reset();
        	Ssc_EraseEncryptionKey();
        	*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
            break;
    }

    return returnValue;
}
/**
 * @}
 * @}
 */
#endif

/*
******************************************************************************
* Function:   Ssc_SymKeyExtract
* Desc:       Load a key from Secure RAM to the security peripheral RAM slot
* Inputs:     retrytimes
* Inouts:	  Pending
* Return:     boolean - success.
******************************************************************************
*/
/* PRQA S 1505 3*/ /* Actually it is used only once, in future it can be used more than once */
/* PRQA S 3673 2*/ /* Actually it is used only once, in future it can be used more than once */
/* [$Satisfies $SDD_SSC 454] */
FUNC(boolean, SUM_SSC_CODE) Ssc_SymKeyExtract(uint8 retrytimes, boolean* pending, const uint8_a4 * const Input_Key, uint32 KeyBufferLength)
{
	boolean success;

	/* PRQA S 3469 2*/ /* Unused variable */
    SUM_PARAM_UNUSED(pending);

	success = Ssc_Csm_RbSheLoadPlainKey(Input_Key, KeyBufferLength, retrytimes);

	return success;
}

/**
* \defgroup Runnables
* @{
* \addtogroup ModeSwitchEvent
* @{
*/
/*!
* Runnable_CheckDiagSession implementation.
*
* This runnable is called when the Session status changes and if it is the DEFAULT one it clean the saved seeds and security keys.
* Is triggered by a Mode Switch on the port SUM_DIAG_SESSION
*
*@param[in]  void
*@return void
*/
/* PRQA S 1503 3*/ /* This function will be called by BswM */
FUNC(void, SUM_SSC_IVNA_CODE) Runnable_CheckDiagSession(void)
{
	/* Process DiagSession [$Satisfies $SDD_SSC 106] */
	uint8 oldMode, nextMode;
	(void)Rte_Mode_RP_Ssc_BswM_DiagSession_SUM_DIAG_SESSION(&oldMode, &nextMode);

	Ssc_EcuUnlock_DiagSession_Status(nextMode);
}
/**
* @}
* @}
*/
/**********************************************************************
 *  * Function name : Ssc_write_encrypted_session_key
 * Description   : Storage of Encrypted Session Key into Secure NVM.

* NOTE: for CAL version, this will be 16 bytes, with Csm, 65 bytes.
* [$Satisfies $SDD_SSC 152] [$Satisfies $SDD_SSC 321] [$Satisfies $SDD_SSC 322]
  [$Satisfies $SDD_SSC 323] [$Satisfies $SDD_SSC 324] [$Satisfies $SDD_SSC 325]
  [$Satisfies $SDD_SSC 326] [$Satisfies $SDD_SSC 327] [$Satisfies $SDD_SSC 328]
***********************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_write_encrypted_session_key(const uint8* session_key)
{
    /*PRQA S 2981 2*//* The initialization in this case is useful in order to avoid undesired returned values */
    Std_ReturnType ret = E_NOT_OK;
	uint8 isKeyWritten_u8;

	/* Set encrypted session key as not written */
	isKeyWritten_u8 = ENCRYPTED_SESSION_KEY_NOT_WRITTEN;

    /* Get the last request result if still pending. */
    if (E_PENDING == Ssc_LastRequestResult_EncryptedSessionKey)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVMEncryptedSessionKey_FP,
        						   ERR_SSC_NVM_ENCRYPTEDSESSIONKEY_WRITE_FAIL,
                                   &Ssc_LastRequestResult_EncryptedSessionKey);
    }

    /* Update RAM block and request NVM writing only if last request completed. */
    if (E_PENDING != Ssc_LastRequestResult_EncryptedSessionKey)
    {
    	/* Prepare Encrypted Session Key RAM block*/
    	Ssc_EcuUnlock_Set_EncryptedSessionKey_ramblock(session_key);

        /* Request Write Encrypted Session Key into NVM */
        Ssc_NvmWriteBlock(&SSC_NVMEncryptedSessionKey_FP,
        					   ERR_SSC_NVM_ENCRYPTEDSESSIONKEY_WRITE_FAIL,
                               &Ssc_LastRequestResult_EncryptedSessionKey);

        ret = Ssc_LastRequestResult_EncryptedSessionKey;
        /* In case, request write Encrypted Session Key accepted
         * then start requesting write Encrypted Session Key flag with TRUE*/
    	if (E_PENDING == Ssc_LastRequestResult_EncryptedSessionKey)
    	{
    		isKeyWritten_u8 = ENCRYPTED_SESSION_KEY_WRITTEN;
    	}
    }

    /* Request write Encrypted Session Key flag */
	Ssc_NvmWrite_IsEncryptedSessionKeyWritten(isKeyWritten_u8);
	return ret;
}

/**********************************************************************
 *  * Function name : Ssc_is_encrypted_session_key_written
 * Description   : Indication the Storage of Encrypted Session Key into Secure NVM.

* [$Satisfies $SDD_SSC 152]
***********************************************************************/
static FUNC(uint8, SUM_SSC_CODE) Ssc_is_encrypted_session_key_written(void)
{
	return (*SSC_NVMIsEncryptedSessionKeyWritten_FP.NvmRamBlock);
}

/**********************************************************************
 *  * Function name : Ssc_read_encrypted_session_key
 * Description   : Retrieve the Storage of Encrypted Session Key into Secure NVM.

* [$Satisfies $SDD_SSC 152]
***********************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_read_encrypted_session_key(uint8* session_key, uint32* length)
{
	/* Return session_key and length.
		with Csm, should return 64 byte buffer, for Cal, return 16 byte buffer */
	uint32 index;

	SSC_UNLOCK_RAM();
	for(index = 0; index < ENCRYPTED_SESSION_KEY_LENGTH; index++)
	{
		session_key[index] = (SSC_NVMEncryptedSessionKey_FP.NvmRamBlock)[index];
	}
	SSC_LOCK_RAM();

	*length = ENCRYPTED_SESSION_KEY_LENGTH;
}

static FUNC(void, SUM_SSC_CODE) Ssc_NvmWrite_IsEncryptedSessionKeyWritten(uint8 isKeyWritten_u8)
{
	static Std_ReturnType Ssc_LastReqResult_EncryptedSessionKey_Flag = E_OK;
	/* Get the last request result if still pending. */
	if (E_PENDING == Ssc_LastReqResult_EncryptedSessionKey_Flag)
	{
		Ssc_NvmGetErrorStatus(&SSC_NVMIsEncryptedSessionKeyWritten_FP,
								   ERR_SSC_NVM_ENCRYPTEDSESSIONKEY_FLAG_WRITE_FAIL,
								   &Ssc_LastReqResult_EncryptedSessionKey_Flag);
	}

	/* Update RAM block and request NVM writing only if last request completed. */
	if (E_PENDING != Ssc_LastReqResult_EncryptedSessionKey_Flag)
	{
		/* Prepare Encrypted Session Key flag RAM block */
		SSC_WRITE_SECURE_RAM(SSC_NVMIsEncryptedSessionKeyWritten_FP.NvmRamBlock[0], isKeyWritten_u8);

		/* Request NvM_WriteBlock. */
		Ssc_NvmWriteBlock(&SSC_NVMIsEncryptedSessionKeyWritten_FP,
							   ERR_SSC_NVM_ENCRYPTEDSESSIONKEY_FLAG_WRITE_FAIL,
							   &Ssc_LastReqResult_EncryptedSessionKey_Flag);
	}
}


/*
******************************************************************************
* Function:   Ssc_EcuUnlock_Set_SessionKey_RAM
* Desc:       Called to copy the encrypted session key in RAM, in preparation for NvM storage.
******************************************************************************
*/
static void Ssc_EcuUnlock_Set_EncryptedSessionKey_ramblock(const uint8* session_key)
{
    uint32 i;

    /* Clear ENCRYPTED_SESSION_KEY [$Satisfies $SDD_SSC 154] [$Satisfies $SDD_SSC 155] */

    SSC_UNLOCK_RAM();
    for(i = 0; i < SSC_CSM_ENCRYPTED_SESSION_KEY_LENGTH; i++)
	{
		SSC_NVMEncryptedSessionKey_FP.NvmRamBlock[i] = session_key[i];
	}
    SSC_LOCK_RAM();

}

#if (Ssc_RID_04DC_Support == STD_ON)

/**
 * \defgroup Runnables
 * @{
 * \addtogroup OptionalsRIDs
 * @{
 */
/******************************************************************************
 * @name       Runnable_SSC_RID_04DC_EncryptedMemoryRead
 * @brief      This function handles the request for RID 0x04DC.
 * @param[in]  DataIn_RID_04DC_IN_AddressandLengthFormatIdentifier - Format of memory address
 * @param[in]  DataIn_RID_04DC_IN_MemoryAddress - Input address for reading operation
 * @param[in]  DataIn_RID_04DC_IN_MemorySize - Size of Memory to be read
 * @param[in]  OpStatus - current Dcm operating state
 * @param[out] DataOut_RID_04DC_OUT_EcuId - Ecu Identifier as array of bytes
 * @param[out] DataOut_RID_04DC_OUT_Length - length of Encrypted data that are produced
 * @param[out] DataOut_RID_04DC_OUT_EncryptedDataAndMAC - array to store ciphertText and MAC data
 * @param[out] currentDataLength - length of cipherTex plus MAC data
 * @param[out] ErrorCode - Dcm Error code produced by routine
 * @return     E_OK - Routine ends with OK status<br>
 * 			   E_PENDING - Routine in progress<br>
 * 			   E_NOT_OK - Routine fails
 *****************************************************************************/
 /*[$Satisfies $SDD_SSC 451][$Satisfies $SDD_SSC 462][$Satisfies $SDD_SSC 463]*/
/* PRQA S 1503 5*/ /* This function will be called by OS */
/* PRQA S 0624 2*/ /* Dynamic reference type to typedef generated by script and RTE */
/* PRQA S 1330 1*/ /* parameter identifiers are being defined in rte */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Runnable_SSC_RID_04DC_EncryptedMemoryRead(VAR(Ssc_RID04DC_Address_lengthType, AUTOMATIC) DataIn_RID_04DC_IN_AddressandLengthFormatIdentifier,
                                                                                               P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_RID_04DC_IN_MemoryAddress,
                                                                                               VAR(uint16, AUTOMATIC) DataIn_RID_04DC_IN_MemorySize,
                                                                                               VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                               P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_RID_04DC_OUT_EcuId,
                                                                                               P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) DataOut_RID_04DC_OUT_Length,
                                                                                               P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_RID_04DC_OUT_EncryptedDataAndMAC,
                                                                                               P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	/* PRQA S 0306 1*/ /* Cast is verified to correct endianess */
	const uint8* memoryStart = (uint8 *)(Ssc_ConvertPointerBigEndianToCurrentEndianness(DataIn_RID_04DC_IN_MemoryAddress));
	/* PRQA S 0488 1 *//* Justification: pointer arithmetic is required and safe in this context */
	const uint8* memoryEnd 	 = memoryStart + DataIn_RID_04DC_IN_MemorySize - 1u;
	boolean step_esit;
	Std_ReturnType returnValue = E_NOT_OK;
	uint32 plainText_length;
	static 	boolean is_pending;

	/* PRQA S 3469 2*/ /* Unused variable */
	SUM_PARAM_UNUSED(DataIn_RID_04DC_IN_AddressandLengthFormatIdentifier);


    if ((DataIn_RID_04DC_IN_MemorySize < 1u) || (DataIn_RID_04DC_IN_MemorySize > Ssc_TEXT_BUFFER_MAX_LEN_FOR_04DC))
    {
        *ErrorCode = DCM_E_REQUESTOUTOFRANGE;
        returnValue = E_NOT_OK;
    }
    else
    {
        switch (OpStatus)
        {
            case DCM_INITIAL:
            	is_pending = FALSE;
                SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;

                /*Check Memory boundries [$Satisfies $SDD_SSC 464]*/
    			if(E_OK == RID_04DC_CheckMemoryBoundaries(memoryStart,memoryEnd,ErrorCode))
    			{

    			   /* NO pending operation - clean buffer in order to delete reminders of previous values [$Satisfies $SDD_SSC 456]*/
    			   Sum_Ssc_ClearBuffer(SSC_RID_4DB_4DC_PlainTextBuffer, Ssc_MAX_RESP_BUFFER_LEN_4DB_4DC);
    			   returnValue = E_PENDING;

    		   }
    		   else
    		   {
    			   returnValue = E_NOT_OK;
    		   }

    		break;
            case DCM_PENDING:
            	switch(SSC_RID_4DB_4DC_Rid_Status)
            	{
            		case SSC_RID_4DB_4DC_PlainTextGeneration:
            			/* Form the plain text to be encrypted */
            			/* Based on the DID IDs in dataIn0. obtain size and data of those DIDs */
            			/* Obtain buffer with the structure of data to be encrypted */
            			/*[$Satisfies $SDD_SSC 465]*/
    					GenerateRID_04DC_PlainText(SSC_RID_4DB_4DC_PlainTextBuffer,memoryStart,DataIn_RID_04DC_IN_MemorySize,&plainText_length);
    					/* update the length of the plaintext buffer */
    					SSC_WRITE_SECURE_RAM(Ssc_RID04DB_04DC_Buff_length, plainText_length);
    					/* plain text generation went well - No PENDING operations are present */
    					SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_GenerateKey;
    					returnValue = E_PENDING;
                    break;

                    case SSC_RID_4DB_4DC_GenerateKey:

    						/* Generate encryption key */
    						if(Ssc_EncryptedReadServices_GenerateKey())
                            {
                                SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_ExtractKey;
    							returnValue = E_PENDING;
                            }
                            else
                            {
                                SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
                                *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
    							returnValue = E_NOT_OK;
    							Ssc_EraseEncryptionKey();
                            }

                        break;


            		case SSC_RID_4DB_4DC_ExtractKey:
            					/* load encryption key: Ssc_SymKeyExtract() */
    							step_esit = Ssc_SymKeyExtract(SSC_CSM_RETRY_VALUE, &is_pending, SSC_RID_4DB_4DC_Session_Key, (uint32)16u);
    							if(step_esit)
    							{
    								SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_Encryption;
                                    returnValue = E_PENDING;

    							}
    							else {
    								*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
    								returnValue = E_NOT_OK;
    								SSC_RID_4DB_4DC_Rid_Status = SSC_RID_4DB_4DC_PlainTextGeneration;
    								Ssc_EraseEncryptionKey();
    							}

             break;

            case SSC_RID_4DB_4DC_Encryption:
            case SSC_RID_4DB_4DC_MAC_Gen:
            case SSC_RID_4DB_4DC_RoutineOk:
            default:


            /* Call 3: Populate the routine response */
            Ssc_RID_04DB_04DC_EncryptionSteps(DataOut_RID_04DC_OUT_EcuId, DataOut_RID_04DC_OUT_EncryptedDataAndMAC, DataOut_RID_04DC_OUT_Length, currentDataLength, &returnValue, ErrorCode);

            break;
           }
           break;
            case DCM_CANCEL:
            case DCM_FORCE_RCRRP_OK:
            default:
                /* Call Ssc_EraseKey() to erase the key of RID 0x04DB stored in Secure RAM */
            	Ssc_EraseEncryptionKey();
            	*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
                break;
        }
    }

    return returnValue;
}

/**
 * @}
 * @}
 */
#endif

/******************************************************************************
 * Function name : Ssc_ServiceNvmWrite_BOCValidBlock
 * Description   : This function updates the RAM block value and requests the
 *                 NvM_WriteBlock for a NVM block if no other
 *                 write operation is ongoing on.
 * Parameter InOut  : none.
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 505] [$Satisfies $SDD_SSC 567]  */
static FUNC(void, SUM_SSC_CODE) Ssc_ServiceNvmWrite_BOCValidBlock(void)
{
	Std_ReturnType RetVal;
    DisableWrite DisableWriteData;

	/* Read Voltage operation range from SUM_SUSD to determine whether Voltage in range*/
	(void)Rte_Read_RP_SUSD_SSC_BatteryVoltage_DisableNVMWrite_DisableWriteData(&DisableWriteData);

	/* Get the last request result if still pending. */
    if (E_PENDING == Ssc_LastRequestWriteResult_BOCValid)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVM_SBIBOSecCounterValid_Block_FP,
        					   ERR_SSC_NVM_BOCFLAG_WRITE_FAIL,
							   &Ssc_LastRequestWriteResult_BOCValid);
    }

	/* Update RAM block and request NVM writing only if last request completed. also check Battery Voltage Operating in range */
    if ((E_PENDING != Ssc_LastRequestWriteResult_BOCValid)&&(DisableWriteData == FALSE))
    {
        /* Request to store RAM block value into NVM. */
    	RetVal = SSC_NVM_SBIBOSecCounterValid_Block_FP.Ssc_RteCallNvmWriteBlock_fp(SSC_NVM_SBIBOSecCounterValid_Block_FP.NvmRamBlock);

        if (E_OK == RetVal)
        {
            /* Successfully accepted for write. Result pending. */
        	Ssc_LastRequestWriteResult_BOCValid = E_PENDING;
        }
	}
}
#pragma PRQA_MESSAGES_ON 4340, 4394

/******************************************************************************
 * Function name : Ssc_ServiceNvmWrite_AddlAuthBlock
 * Description   : This function updates the RAM block value and requests the
 *                 NvM_WriteBlock for a NVM block if no other
 *                 write operation is ongoing on.
 * Parameter InOut  : none.
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 505] [$Satisfies $SDD_SSC 567]  */
static FUNC(void, SUM_SSC_CODE) Ssc_ServiceNvmWrite_AddlAuthBlock(void)
{
	Std_ReturnType RetVal;
    DisableWrite DisableWriteData;

	/* Read Voltage operation range from SUM_SUSD to determine whether Voltage in range*/
	(void)Rte_Read_RP_SUSD_SSC_BatteryVoltage_DisableNVMWrite_DisableWriteData(&DisableWriteData);

	/* Get the last request result if still pending. */
    if (E_PENDING == Ssc_LastRequestWriteResult_AddlAuth)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVM_AddlAuth_Block_FP,
        					   ERR_SSC_NVM_ADDITIONAL_AUTH_WRITE_FAIL,
							   &Ssc_LastRequestWriteResult_AddlAuth);
    }

	/* Update RAM block and request NVM writing only if last request completed. also check Battery Voltage Operating in range */
    if ((E_PENDING != Ssc_LastRequestWriteResult_AddlAuth)&&(DisableWriteData == FALSE))
    {
        /* Request to store RAM block value into NVM. */
    	RetVal = SSC_NVM_AddlAuth_Block_FP.Ssc_RteCallNvmWriteBlock_fp(SSC_NVM_AddlAuth_Block_FP.NvmRamBlock);

        if (E_OK == RetVal)
        {
            /* Successfully accepted for write. Result pending. */
        	Ssc_LastRequestWriteResult_AddlAuth = E_PENDING;
        }
	}
}


/*
******************************************************************************
* Function:   SSC_GenerateAndCompareKey_ChallengeMSB
* Desc:       Function is used to generate and compare key with the MSB of challenge is set.
* Inputs:     Seedbuff - pointer to seed
* 			  Keybuff - pointer to key
* 			  isSSC_SACompareKeyFailure - store status SA failure reason.
* Return:     retval - E_OK if okay to proceed.
******************************************************************************
*/
/* [$Satisfies $SDD_SSC 504] [$Satisfies $SDD_SSC 512] */
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) SSC_GenerateAndCompareKey_ChallengeMSB(const uint8_a4* Seedbuff,
																					  const uint8_a4* Keybuff,
																					  boolean* isSSC_SACompareKeyFailure)
{
	Std_ReturnType RetVal = E_NOT_OK;
	uint8 retMacVerify;
	static SSC_SecurityAccess_Steps SSC_MACGenVer_State = SSC_SA_GenerateSessionKey;

	switch(SSC_MACGenVer_State)
		{
			case SSC_SA_GenerateSessionKey:
				if(TRUE == Ssc_SecurityAcces_GenerateSessionKey(Seedbuff))
				{
					SSC_MACGenVer_State = SSC_SA_LoadKey;
					RetVal = E_PENDING;
				}
				break;

			case SSC_SA_LoadKey:
				RetVal = Ssc_SecurityAccess_ExtractKey(SSC_C_EcuUnlock_RetryCount, SSC_SESSION_KEY_LENGTH, Ssc_Session_Key);

				if(E_PENDING != RetVal)
				{
					if (E_OK == RetVal)
					{
						SSC_MACGenVer_State = SSC_SA_CompareKey;
						RetVal = E_PENDING;
					}
					else
					{
						/* return an error and reset state */
						SSC_MACGenVer_State = SSC_SA_GenerateSessionKey;
					}
				} /*endif*/

				break;

			case SSC_SA_CompareKey:
				retMacVerify = Ssc_SecurityAccess_CompareKey(Keybuff);

				if (MAC_VER_SUCCESS == retMacVerify)
				{
					/* [$Satisfies $SDD_SSC 513] */
					SSC_WRITE_SECURE_RAM(SSC_NVM_AddlAuth_Block_FP.NvmRamBlock[0U], SET_VALUE);
					SSC_WRITE_SECURE_RAM(SSC_NVM_SBIBOSecCounterValid_Block_FP.NvmRamBlock[0U], RESET_VALUE);

					/* Clear out temporary key storage */
					Ssc_SetRAMBufferByConstant(SSC_ECUNLOCK_MACLEN_TO_VERIFY, Ssc_EcuUnlock_MacToVerify, RESET_VALUE, FALSE);

					/* MAC Verified [$Satisfies $SDD_SSC 143] */
					RetVal = E_OK;
				}
				else
				{
					if(MAC_VER_FAIL_INV_KEY == retMacVerify)
					{
						/* [$Satisfies $SDD_SSC 514] */
						SSC_WRITE_SECURE_RAM(SSC_NVM_AddlAuth_Block_FP.NvmRamBlock[0U], RESET_VALUE);

						/* Compare key failed and the failure was not due to a SECP Error.
						 * [$Satisfies $SDD_SSC 447] */
						*isSSC_SACompareKeyFailure = TRUE;

						/* Compare key failed. [$Satisfies $SDD_SSC 144] */
						RetVal = E_COMPARE_KEY_FAILED;
					}
                    else
                    {
		                /* E_NOT_OK is returned if CompareKey fails but not due to MAC_VER_FAIL_INV_KEY */
						RetVal = E_NOT_OK;
                    }
				}

				/* Request updating NVM */
				Ssc_ServiceNvmWrite_AddlAuthBlock();
				Ssc_ServiceNvmWrite_BOCValidBlock();

				/* Finish and reset state */
				SSC_MACGenVer_State = SSC_SA_GenerateSessionKey;
				break;

			default:
				/* Do nothing */
				break;
		}

	return RetVal;
}

/*
******************************************************************************
* Function:   Ssc_SecurityAcces_GenerateSessionKey
* Desc:       Function is used to generate session key for Security Access function.
* Input: 	  DataBuff - Pointer to input data buffer to be computed MAC.
* Return:     boolean - success.
******************************************************************************
*/
/* PRQA S 1505 1*/ /* Actually it is used only once, in future it can be used more than once */
static FUNC(boolean, SUM_SSC_CODE) Ssc_SecurityAcces_GenerateSessionKey(const uint8_a4* DataBuff)
{

	boolean success;

	/* [$Satisfies $SDD_SSC 142] Part a and b */
	SSC_WRITE_SECURE_RAM(resultLength, SSC_SESSION_KEY_LENGTH); /* in bytes */

	/* PRQA S 3469 2*/ /* Required by RTE */
	/* [$Satisfies $SDD_SSC 101] */
    (void)Rte_Enter_EA_Ssc_MacGen(); /* Because of Csm_MacGenerate(): The user of this function must ensure exclusive access for this Csm service */
    /* [$Satisfies $SDD_SSC 147] */
    success = Ssc_Csm_MacGenerate(DataBuff, SSC_SECURITYACCESS_SEED_LENGTH,\
    		SSC_UNLOCK_ECU_KEY, 0, localsessionkey, &resultLength, SSC_C_EcuUnlock_RetryCount);

    /* PRQA S 3469 2*/ /* Required by RTE */
    /* [$Satisfies $SDD_SSC 101] */
    (void)Rte_Exit_EA_Ssc_MacGen();

    if (FALSE != success)
    {
    	Ssc_Session_Key_Valid = TRUE;

    	/* Copy Generated session key to correct variable. then clear our local key */
    	Ssc_CopyRAMBuffer(SSC_SESSION_KEY_LENGTH, Ssc_Session_Key, localsessionkey, TRUE);
    	Ssc_SetRAMBufferByConstant(SSC_SESSION_KEY_LENGTH, localsessionkey, RESET_VALUE, TRUE);
    }

    return success;
}

/***********************************************************************************
 * Function name : Ssc_SecurityAccess_ExtractKey
 * Description   : This function loads and validates the RAM Key.
 * Parameter in  : retrytimes - number of retries.
 * 				 : Keybuff_length - length of input key
 * 				 : Keybuff - buffer contains key.
 * Parameter out : None
 * Return value  : Std_ReturnType - RetVal
 ************************************************************************************/

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_SecurityAccess_ExtractKey(uint8 retrytimes, uint32 Keybuff_length, const uint8_a4 * Keybuff)
{
	/* Variable used to verify if the RAM_KEY has been (is being) properly loaded */
	boolean isSuccess;
	Std_ReturnType RetVal;

	/* Load ram key: Ssc_SymKeyExtract() */
	/* [$Satisfies $SDD_SSC 147] */
	isSuccess = Ssc_SymKeyExtract(retrytimes, NULL_PTR, Keybuff, Keybuff_length);

	/* If the key loading was successful */
	if(TRUE == isSuccess)
	{
		RetVal = E_OK;
	}
	else
	{
		RetVal= E_NOT_OK; /* Fall through to return E_NOT_OK [$Satisfies $SDD_SSC 145] */
	}

	return RetVal;
}

/***********************************************************************************
 * Function name : Ssc_SecurityAccess_CompareKey
 * Description   : This function is used for comparing the generated response with received response from Tester.
 * Parameter in  : None
 * Parameter out : None
 * Return value  : Std_ReturnType - RetVal
 ************************************************************************************/

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_SecurityAccess_CompareKey(const uint8_a4 * Keybuff)
{
	uint32 macLength = SSC_ECUNLOCK_MACLEN_TO_VERIFY * 8u;
	Std_ReturnType retMacVerify;
	uint8 Input_Data = 0xFFu;


                /* [$Satisfies $SDD_SSC 142] Part d */
                Ssc_CopyRAMBuffer(SSC_ECUNLOCK_MACLEN_TO_VERIFY, Ssc_EcuUnlock_MacToVerify, Keybuff, FALSE);

                /* Populate buffer to be computed MAC with 0xFFu */
            	Ssc_SetRAMBufferByConstant(SSC_ECUUNLOCK_VERIFYBUFF_LENGTH, Ssc_EcuUnlock_VerifyData, Input_Data, FALSE);

                /* PRQA S 3469 2*/ /* Macros defined by the RTE*/
                (void)Rte_Enter_Ea_Ssc_MacVer(); /* [$Satisfies $SDD_SSC 101] */

                /* [$Satisfies $SDD_SSC 147] */
                retMacVerify = Ssc_Csm_MacVerify(Ssc_EcuUnlock_VerifyData, SSC_ECUUNLOCK_VERIFYBUFF_LENGTH,
                        SSC_RAM_KEY, 0, Ssc_EcuUnlock_MacToVerify, macLength, SSC_C_EcuUnlock_RetryCount);

                /* PRQA S 3469 2*/ /* Macros defined by the RTE*/
                (void)Rte_Exit_Ea_Ssc_MacVer(); /* [$Satisfies $SDD_SSC 101] */

    return retMacVerify;
}
/******************************************************************************
* Function : Ssc_Update_Unlock_SessionFlag
* Description : Updates the unlock session flag based on the security level and various unlock flags.
* Arguments : SecurityLevel: Security level for the ECU unlock.
* Return : not return
******************************************************************************/
static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_Update_Unlock_SessionFlag(VAR(uint8, AUTOMATIC) SecurityLevel)
{
    if (TRUE == Ssc_SBAT_Get_SBI_Unlock_Flag())
    {
        /*[$Satisfies $SDD_SSC 469]*/
        /* PRQA S 3415 10*/ /* The getter function in known to have no side-effect*/
        boolean isUnlockFlagSet =
            (((SecurityLevel == SSC_SEC_LEVEL_01) || (SecurityLevel == SSC_SEC_LEVEL_11)) && (Ssc_SBAT_Get_SBI_Service_Unlock_Flag() == TRUE)) ||
            (((SecurityLevel == SSC_SEC_LEVEL_03) || (SecurityLevel == SSC_SEC_LEVEL_13)) && (Ssc_SBAT_Get_SBI_Plant_Unlock_Flag() == TRUE)) ||
            (((SecurityLevel == SSC_SEC_LEVEL_05) || (SecurityLevel == SSC_SEC_LEVEL_15)) && (Ssc_SBAT_Get_SBI_OTA_Unlock_Flag() == TRUE)) ||
            ((SecurityLevel == SSC_SEC_LEVEL_09) && (Ssc_SBAT_Get_SBI_Eng_Unlock_Flag() == TRUE)) ||
            ((SecurityLevel == SSC_SEC_LEVEL_0B) && (Ssc_SBAT_Get_SBI_RemDiag_Unlock_Flag() == TRUE)) ||
            ((SecurityLevel == SSC_SEC_LEVEL_0D) && (Ssc_SBAT_Get_SBI_Supplier_Unlock_Flag() == TRUE));

        SSC_WRITE_SECURE_RAM(SBI_Unlock_Session_Flag, isUnlockFlagSet);
    }
}
/******************************************************************************
* Function : Ssc_Handle_ZeroMECData
* Description : Handles the seed generation process when the Manufacturer Enable Counter (MEC) data is zero.
* Arguments : SecurityLevel: Security level for the ECU unlock.
    SeedBuff: Pointer to the seed buffer.
    ErrorCode: Pointer to the error code.
* Return : Std_ReturnType: Status of the seed generation process.
******************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_Handle_ZeroMECData(
    VAR(uint8, AUTOMATIC) SecurityLevel,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) SeedBuff,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	Std_ReturnType ret = E_NOT_OK;
    boolean APSRKPC_flag = Ssc_Get_APSRKPC_flag();

    if ((FALSE == APSRKPC_flag) &&
        ((SecurityLevel == SSC_SEC_LEVEL_05) || (SecurityLevel == SSC_SEC_LEVEL_09) ||
        (SecurityLevel == SSC_SEC_LEVEL_0B) || (SecurityLevel == SSC_SEC_LEVEL_0D) ||
        (SecurityLevel == SSC_SEC_LEVEL_15)))
    {
        /*[$Satisfies $SDD_SSC 470]*/
        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
    }
    else
    {
        ret = Ssc_EcuUnlock_GenerateAndSetSeed(SecurityLevel, SeedBuff, ErrorCode);
    }
    return ret;
}

/******************************************************************************
* Function    : Ssc_HandleSecurityCheck
* Description : Handles the initial operation status for key comparison.
* Return      : void
* Remarks     : This function will handle the initial operation status including setting session flags.
******************************************************************************/
/* PRQA S 3206 5*/ /* ErrorCode and SecurityLevel are used in case SecurityLevel supported */
static FUNC(void, SUM_SSC_IVNA_CODE) Ssc_HandleSecurityCheck(
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) CompareKeyStep,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    VAR(uint8, AUTOMATIC) SecurityLevel)
{
        /*[$Satisfies $SDD_SSC 471]*/
        boolean APSRKPC_flag = Ssc_Get_APSRKPC_flag();
        if ((FALSE == APSRKPC_flag) && ((SecurityLevel == SSC_SEC_LEVEL_05) || (SecurityLevel == SSC_SEC_LEVEL_09) ||
                                        (SecurityLevel == SSC_SEC_LEVEL_0B) || (SecurityLevel == SSC_SEC_LEVEL_0D) ||
                                        (SecurityLevel == SSC_SEC_LEVEL_15)))
        {
            *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
        }
        else
        {
            /* No bypass, continue with compare key [$Satisfies $SDD_SSC 140] */
            *CompareKeyStep = SSC_COMPAREKEY_STEP_MACGEN;
        }
}
/******************************************************************************
* Function    : Ssc_Decrement_RMEC_And_Write
* Description : Decrements the RMEC value in the NVM block and writes the updated value back to NVM.
* Remarks     : [$Satisfies $SDD_SSC 598]
* Return      : void
******************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_Decrement_RMEC_And_Write(void)
{
    Std_ReturnType RetVal;
    DisableWrite DisableWriteData;

    /* Decrement the RMEC value */
    SSC_NVM_RMEC_Block_FP.NvmRamBlock[0] = (SSC_NVM_RMEC_Block_FP.NvmRamBlock[0] > 0u) ?
                                                (SSC_NVM_RMEC_Block_FP.NvmRamBlock[0] - 1u) :
                                                0u;

	/* Read Voltage operation range from SUM_SUSD to determine whether Voltage in range*/
	(void)Rte_Read_RP_SUSD_SSC_BatteryVoltage_DisableNVMWrite_DisableWriteData(&DisableWriteData);

	/* Get the last request result if still pending. */
    if (E_PENDING == Ssc_LastRequestWriteResult_RMEC)
    {
        Ssc_NvmGetErrorStatus(&SSC_NVM_RMEC_Block_FP,
        					   ERR_SSC_NVM_RMEC_WRITE_FAIL,
							   &Ssc_LastRequestWriteResult_RMEC);
    }

	/* Update RAM block and request NVM writing only if last request completed. also check Battery Voltage Operating in range */
    if ((E_PENDING != Ssc_LastRequestWriteResult_RMEC) && (DisableWriteData == FALSE))
    {
        /* Request to store RAM block value into NVM. */
    	RetVal = SSC_NVM_RMEC_Block_FP.Ssc_RteCallNvmWriteBlock_fp(SSC_NVM_RMEC_Block_FP.NvmRamBlock);

        if (E_OK == RetVal)
        {
            /* Successfully accepted for write. Result pending. */
        	Ssc_LastRequestWriteResult_RMEC = E_PENDING;
        }
	}
}

/******************************************************************************
* Function    : Ssc_Get_RMEC_Value
* Description : This function retrieves the current value of the RMEC.
* Return      : uint8 - The current RMEC value.
******************************************************************************/
FUNC(uint8, SUM_SSC_CODE) Ssc_Get_RMEC_Value(void)
{
    return SSC_NVM_RMEC_Block_FP.NvmRamBlock[0];
}


/******************************************************************************
* Function    : Ssc_Set_RMEC_Value
* Description : This function update the current value of the RMEC.
                The RMEC value must be between 0 and 127.
* @param[in] Data: Pointer to the data to write, which should be a valid
* @param[in] bufferLen: Buffer lenght
* Return    : Std_ReturnType - E_OK success, E_NOT_OK unsuccess
******************************************************************************/
/* PRQA S 3219 1 */ //  The function can be used by functions other than RE_Ssc_ReadMemoryEnableCounter_WriteData.
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Set_RMEC_Value (P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data, VAR(uint8, AUTOMATIC)bufferLen)
{
	Std_ReturnType ret = E_NOT_OK;
	uint8 i;
	if (Data != NULL_PTR)
	{
        if (*Data <= 127u)
        {
            for (i=0; i < bufferLen; i++)
            {
                SSC_NVM_RMEC_Block_FP.NvmRamBlock[i] = Data[i];

            }
            ret = E_OK;
        }
	}
	else
	{
		/* Nothing to do.*/
	}

	return ret;
}
/******************************************************************************
* Function    : RE_Ssc_ReadMemoryEnableCounter_ReadData
* Description : This function implements the read Data operation for DID 0xE010.
*
*@Param[in] OpStatus : Status of the operation
*@Param[out] Data : Buffer to populate. In this case, pointer to an array of 1 byte
*@Return  Std_ReturnType E_OK for success, E_NOT_OK for failure.
******************************************************************************/
 /* [$Satisfies $SDD_SSC 599] */ /* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_Ssc_ReadMemoryEnableCounter_ReadData (VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data )
{
	uint8 i;
	SUM_PARAM_UNUSED(OpStatus);

    /*PRQA S 2877 1*/ /* The number of iterations depends on the configuration*/
	for (i=0; i < SSC_DID_E010_LEN; i++)
    {
        Data[i]= SSC_NVM_RMEC_Block_FP.NvmRamBlock[i];

    }

	return E_OK;
}

/******************************************************************************
* Function    : RE_Ssc_ReadMemoryEnableCounter_WriteData
* Description : This function implements the write data operation for DID 0xE010.
*
* @param[in] Data: Pointer to the data to write
* @param[in] OpStatus: Status of the operation
* @param[out] ErrorCode: response code indicating success/failure
******************************************************************************/
 /* [$Satisfies $SDD_SSC 599] */ /* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_Ssc_ReadMemoryEnableCounter_WriteData(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data ,VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
	P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
 	Std_ReturnType ret = E_NOT_OK;
	SUM_PARAM_UNUSED(OpStatus);

	if (Ssc_Set_RMEC_Value(Data,SSC_DID_E010_LEN) == E_OK)
    {
        /* Notify that the RAM block content has changed */
        SSC_NVM_RMEC_Block_FP.Ssc_RteCallNvmSetRamBlockStatus_fp(TRUE);
        /* Successful DID write operation */
        ret = E_OK;
    }
    else if ((Data != NULL_PTR) && (*Data > 127u))
    {
        /* RMEC value out of range */
        *ErrorCode = DCM_E_REQUESTOUTOFRANGE;
    }
    else
    {
        /* Write operation failed */
        *ErrorCode = DCM_E_GENERALREJECT;
    }

    return ret;
}

/******************************************************************************
* Function    : RE_Ssc_ReadMemoryEnableCounter_ConditionCheckRead
* Description : This function implements the check read condition for DID 0xE010.
*
* @param[in] OpStatus: Status of the operation
* @param[out] ErrorCode: response code indicating success/failure
******************************************************************************/
 /* [$Satisfies $SDD_SSC 599] */ /* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) RE_Ssc_ReadMemoryEnableCounter_ConditionCheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus, P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	SUM_PARAM_UNUSED(OpStatus);
	/* No specific condition to  check. */
	*ErrorCode = 0;
	return E_OK;
}
