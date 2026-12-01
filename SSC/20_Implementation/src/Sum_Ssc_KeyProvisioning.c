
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
 * Description : File for managing Key Provisioning functionality
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Counters.h"
#include "Sum_Ssc_Utilities.h"
#include "Csm.h"

/* typedef for function pointers */
typedef void (*Read_F081_Data_Func)(uint8* Data);

/* Key provisioning is only for ECUs with Security Peripheral. */
/*******************************************************************************
 Data
 *******************************************************************************/
/* EKPS Flag State */ 
static uint8 Ssc_KP_EcuKeyProvisionStateFlag;
static uint8 Ssc_KP_KeySlotProvisionStateFlags[SSC_KSPS_FLAGS_BYTE_SIZE];
static boolean Ssc_Key_Provision_Active_Flag = FALSE;

/*  Timeout counter limit to provide a positive response to routine identifier 0x200 (Provision Security Peripheral General Keys)
*   or 0x0272 (Provision Security Peripheral All Keys) */
static uint32 Ssc_Average_Time_To_Provision_Key_Slot;
/*  Counter for the software counter used to check for Key Provisioning Timeout */
static uint32 Ssc_Main_Counter_KP;

static uint16 Ssc_KP_KSPS_21to50_DataLength;
static uint16 Ssc_KP_KSPS_51to100_DataLength;
static uint16 Ssc_KP_KSPS_101to150_DataLength;
static uint16 Ssc_KP_KSPS_151to200_DataLength;
static uint16 Ssc_KP_KSPS_201to255_DataLength;
/* PRQA S 3218 3 */ /* This variable which is only access in one function when SSC_NUMBER_KEYSLOTS_SUPPORTED match condition*/
static boolean Ssc_DataSplitDifDIDSig_21to50 = FALSE;
static boolean Ssc_DataSplitDifDIDSig_101to150 = FALSE;
static boolean Ssc_DataSplitDifDIDSig_151to200 = FALSE;

/*******************************************************************************
 Const
 *******************************************************************************/

/*******************************************************************************
 Internal
 *******************************************************************************/
#define SSC_CALC_KP_BYTE_NUM(KeyID) (((KeyID) - SSC_MINIMUM_KEYID) / 8u)
#define SSC_CALC_KP_BIT_MASK(KeyID) (1u<<(7u - (((KeyID) - SSC_MINIMUM_KEYID)%8u)))

/* No Clear bit defined.  */
#define SET_KEY_SLOT_PROVISIONED(KeyID) \
    Ssc_KP_KeySlotProvisionStateFlags[SSC_CALC_KP_BYTE_NUM(KeyID)] |= (uint8)SSC_CALC_KP_BIT_MASK(KeyID)
#define TEST_KEY_SLOT_PROVISIONED(KeyID) \
    (uint8)(Ssc_KP_KeySlotProvisionStateFlags[SSC_CALC_KP_BYTE_NUM(KeyID)] & (uint8)SSC_CALC_KP_BIT_MASK(KeyID))

#define SSC_F081_KSPS_MSB_MASK (0x1Fu)
#define SSC_F081_KSPS_LS_OFFSET (3u)
#define SSC_F081_KSPS_LSB_MASK (0xE0u)
#define SSC_F081_KSPS_RS_OFFSET (5u)
/* Key Slot Provision State Flags mask from Key_21 to Key_50*/
#define SSC_F081_BYTE6_MASK (0xE0u)
#define SSC_F081_BYTE9_LSB_MASK (0x80u)
#define SSC_F081_BYTE_LENGTH_KSPSF_21TO50 (4u)
/* PRQA S 3214 2 */ /*The macro can be used in the future*/
/* Key Slot Provision State Flags mask from Key_51 to Key_100*/
#define SSC_F081_BYTE_LENGTH_KSPSF_51TO100 (6u)
/* Key Slot Provision State Flags mask from Key_101 to Key_150*/
#define SSC_F081_BYTE22_LSB_MASK (0x18u)
#define SSC_F081_BYTE18_BIT_5TO3_MASK (0x07u)
#define SSC_F081_BYTE_LENGTH_KSPSF_101TO150 (7u)
/* Key Slot Provision State Flags mask from Key_151 to Key_200*/
#define SSC_F081_BYTE28_BIT_7TO4_MASK (0x1Eu)
#define SSC_F081_BYTE28_BIT_3_MASK (0x01u)
#define SSC_F081_BYTE_LENGTH_KSPSF_151TO200 (6u)
/* Key Slot Provision State Flags mask from Key_201 to Key_255*/
#define SSC_F081_BYTE35_BIT_7TO5_MASK (0x1Cu)
#define SSC_F081_BYTE_LENGTH_KSPSF_201TO255 (7u)

/* RID 204/205 Defines. */
#define SSC_RID204_205_ENTRY_SIZE (7u)
#define SSC_FID_VERIFY_ONLY_SET_BITMASK (0x01u)
#define MAX_NUMBER_OF_MESSAGE_ENTRIES 500u

/* The RID 205 requires plaintext to be on 16 BYTE boundary */
#define SSC_RID205_BYTE_BOUNDARY    (16u)
#define SSC_RID205_PADDED_BUFF_SIZE \
    (((SSC_NUM_OF_MACT_ENTRIES * SSC_RID204_205_ENTRY_SIZE) + (SSC_RID205_BYTE_BOUNDARY - 1u)) / SSC_RID205_BYTE_BOUNDARY) * SSC_RID205_BYTE_BOUNDARY

/* Mac Result Length for RID 205 */
#define SSC_RID205_MACRESULT_LEN    (16u)

/* Rid 200 and 272 #defines.*/
#define SSC_RID200_272_M1M2M3Key_LEN (65u)
#define SSC_RID272_LEN  (1u + SSC_CSM_M4M5_LENGTH)
#define SSC_RID_200_272_AUTH_ID_DATA_INDEX (16U)
#define SSC_UPDATE_ID_BITMASK (0xF0u)
#define SSC_AUTH_ID_BITMASK   (0x0Fu)
#define SSC_MASTER_ECU_KEY_ID (0x01u)
/* Response codes */
#define SSC_RID_200_272_LOAD_KEY_SUCCESS						(0x00u)
#define SSC_RID_200_272_NVM_WRITE_ERROR							(0x61u)
#define SSC_RID_200_272_TIMEOUT_ERROR							(0x62u)
#define SSC_RID_200_ENCRYPTED_RECORD_WHEN_ECU_NOT_REGIONALIZED	(0x63u)
#define SSC_RID_200_KP_KEY_FAILED_TO_LOAD						(0x64u)
#define SSC_RID_200_272_AUTH_ID_NOT_MATCH						(0x70u)

#if SSC_NUM_OF_MACT_ENTRIES > 0
/* PRQA S 3214 6*/ /* This macro will be used in other functions */
#define SSC_RID205_GENERICMACGENSTEP      (0u)
#define SSC_RID205_LOADKEYSTEP             (1u)
#define SSC_RID205_LOADKEYCONTINUESTEP     (2u)
#define SSC_RID205_ENCRYPTSTEP             (3u)
#define SSC_RID205_MACGENSTEP              (4u)
#define SSC_RID205_INCORRECTMESSAGELENGTH  (5u)
#endif

#define CSM_SYNC_DISPATCH_ID   (0x15970020u)

/* Init Vector Size. */
/* The size of this vector for CBC is assumed to be 16 bytes. */
#define SSC_INIT_VEC_SIZE (16u)

/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_START_SEC_UNSEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/* PRQA S 3218 2 */ /* PRQA S 3678 2 */ /* This variable which is only access in one function and written by the HSM, should be in the secure RAM area. */
static SSC_ALIGN uint8 MacGen0xFFArray[16];
static SSC_ALIGN uint8 InitVector[SSC_INIT_VEC_SIZE] = {0U};
/* Because the RID 205 routine may take more than one call to finish, and because the local buffer may be large,
*  it's created as a static array. */
#if (SSC_NUM_OF_MACT_ENTRIES > 0)
/* PRQA S 3218 1 */ /* This variable which is only access in one function and written by the HSM, should be in the secure RAM area. */
static SSC_ALIGN uint8 Ssc_KP_RID_205_localbuff[SSC_RID205_PADDED_BUFF_SIZE] = {0u};
#endif
/* Make this static to prevent large data on stack. */
static SSC_ALIGN uint8 m1m2m3[SSC_RID200_272_M1M2M3Key_LEN];
/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_STOP_SEC_UNSEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"

/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_START_SEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/* RID 250 ChiperBuffer.... this can be potentially removed by using the Dcm RoutineStatusOut buffer directly to store chiper.  TBD */
#if (SSC_NUM_OF_MACT_ENTRIES > 0)
/* PRQA S 3218 1 */ /* This variable which is only access in one function and written by the HSM, should be in the secure RAM area. */
static SSC_ALIGN uint8 Ssc_KP_RID_205_chipherbuff[SSC_RID205_PADDED_BUFF_SIZE];
#endif
/* To prevent a huge amount of data on the stack, making these RID 205 data elements static. */
/* PRQA S 3218 2 */ /* This variable which is only access in one function and written by the HSM, should be in the secure RAM area. */
static SSC_ALIGN uint8 MacBuff[16];
static uint32 MacResultLen;
static SSC_ALIGN uint8 Ssc_KP_M4M5Buffer[SSC_CSM_M4M5_LENGTH];
static uint32 Ssc_KP_M4M5BufferLength;
/* PRQA S 3218 2 */ /* This variable which is only access in one function and written by the HSM, should be in the secure RAM area. */
static uint32 locallen;
/* PRQA S 3218 1 */ /* It needs to be in Secure RAM. */
static SSC_ALIGN uint8 keyBuffer[SSC_RID200_272_M1M2M3Key_LEN];
/* PRQA S 3218 7 */ /* It needs based on config another function will be using. */
static uint8 Rid200ProcessResultBuffer[SSC_RID200_272_M1M2M3Key_LEN-1u];
static uint32 Rid200ProcessResultLength;
static Std_ReturnType Rid200ProcessCountersErrorStatus;
static Std_ReturnType Rid200ProcessKspsFlagsErrorStatus;
static Std_ReturnType Rid200ProcessEkpsFlagErrorStatus;

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/* HSM_MonitorTimer handling context */
typedef struct {
    uint16 currentValue;
    uint16 timeoutValue;
    boolean isRunning;
    boolean hasExpired;
} Ssc_HSM_MonitorTimer_Type;

static boolean Ssc_BulkSHEKeyLoad_isEnabled;
static Ssc_HSM_MonitorTimer_Type Ssc_HSM_MonitorTimer_Context = {0u, 0u, FALSE, FALSE};
#define SSC_BULK_ENABLE_RETRY_VALUE        (2u)
#define SSC_BULK_DISABLE_RETRY_VALUE       (2u)
#define SSC_UPD_SYS_IMAGE_RETRY_VALUE      (2u)
#endif

/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_STOP_SEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"

/*******************************************************************************
 Functions
 *******************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid200Processing(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                                                  VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
																  CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																  VAR(uint8, AUTOMATIC) NumOfLeftKeys);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid200_ProvisionKeyStart(
														P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
														P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
														P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
														VAR(uint8, AUTOMATIC) NumOfLeftKeys);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_DecryptSheKeyEnable(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
                                                                   P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) resultLength,
                                                                   P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) resultBuffer);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Key_Slot_IdConsistency_Check(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0);

static FUNC(Std_ReturnType, SUM_SSC_CODE)Ssc_Provision_Key_Slot(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
                                                                VAR(uint8, AUTOMATIC) NumOfLeftKeys,
                                                                P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) countersErrorStatus,
                                                                P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) kspsFlagsErrorStatus,
                                                                P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) ekpsFlagErrorStatus
                                                                );
static Std_ReturnType Ssc_KP_Rid200Processing_StatusResponse(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0);
static void Ssc_RestoreValuesOnNvmFailure(const uint8* previousKspsValues, const uint8 size, const uint8 previousEkpsfValue);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid272Processing(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                                                  VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid272Processing_Init (
                                            P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                            CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) rid272_dataOut,
                                            CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0);

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid3D9Processing(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                                                  VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																  P2CONST(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                  CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
                                                                  CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_3D9_HandleBulkSHEDisabling(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
    P2CONST(Std_ReturnType, AUTOMATIC, RTE_APPL_DATA) Rid3d9_ret,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) bulkSHE_FinalizeRequested,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Rid3d9_outputBuffer,
    VAR(uint16, AUTOMATIC) Rid3d9_outputLength);

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_3D9_HandleRegularProcessing(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    P2VAR(Std_ReturnType, AUTOMATIC, RTE_APPL_DATA) Rid3d9_ret,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) bulkSHE_FinalizeRequested,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Rid3d9_outputBuffer,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) Rid3d9_outputLength);

static FUNC(void, SUM_SSC_CODE) Ssc_KP_3D9_CopyBuffer(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) srcBuffer,
    VAR(uint16, AUTOMATIC) length,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) destBuffer);

/* Helper function for Bulk SHE finalization failure handling */
static FUNC(void, SUM_SSC_CODE) Ssc_BulkSHE_HandleFinalizationFailure(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength);

/* Bulk SHE Keyload handling context */
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_BulkSHEKeyLoad_Start(void);
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_BulkSHEKeyLoad_Finalize(void);
static Std_ReturnType Ssc_BulkSHE_UpdateSystemImage(Ssc_FinalizeBulkSHE_StateType* bulkShePhase);
static Std_ReturnType Ssc_BulkSHE_PollStatus(Ssc_FinalizeBulkSHE_StateType* bulkShePhase);
static Std_ReturnType Ssc_BulkSHE_DisableBulkLoad(Ssc_FinalizeBulkSHE_StateType* bulkShePhase);

/* Helper function for HSM_MonitorTimer handling */
static FUNC(void, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_Start(void);
static FUNC(void, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_Stop(void);
static FUNC(boolean, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_IsExpired(void);
#endif
#if (SSC_NUM_OF_MACT_ENTRIES > 0)
static FUNC(uint32, SUM_SSC_CODE) Ssc_KP_get_cal_table_response_204_205(
        CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) buff);
#endif

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Check_and_Set_EcuProvisionFlag(uint8 key);
static Std_ReturnType SSC_Check_WriteFlagResult(uint8 NumOfLeftKeys, uint8 keySlot);
#endif

static FUNC(boolean, SUM_SSC_CODE) Ssc_KP_RidEnableConditions(void);
#if (SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
static FUNC(boolean, SUM_SSC_CODE) Ssc_KP_Check_EnabledConditions_3D9(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
																	  P2CONST(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                      CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
#endif
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_21to50(uint16* DataLength);
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_51to100(uint16* DataLength);
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_101to150(uint16* DataLength);
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_151to200(uint16* DataLength);
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_201to255(uint16* DataLength);

static FUNC(void,SUM_SSC_CODE) Ssc_Prv_UpdateDataSplitIndicator(void);

static FUNC(boolean,SUM_SSC_CODE) Ssc_KP_Check_KeySlotNumberM1_Consistency(uint8 KeySlotNumber, uint8 M1LastByte, boolean Rid272_Flag);

/* Helper functions for Read_F081_Data  */
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index0(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index1(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index2(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index3(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index4(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index5(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index6(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index7(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index8(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index9(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index10(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);

/* Helper functions for KP_Read_F084_Data */
static FUNC(void, SUM_SSC_IVNA_CODE) KP_Read_F084_NumEntries(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data, uint16* indexes, uint16 *indexes_len);
static FUNC(void, SUM_SSC_IVNA_CODE) KP_Read_F084_Msg_ID_Counter(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data, const uint16* indexes, uint16 indexes_len);

/* Helper functions for Ssc_KP_get_cal_table_response_204_205 */
static void Ssc_KP_PopulateBufferEntry(uint16 index, CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) buff, P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) buff_cursor);

/* Helper functions for Ssc_KP_SecuredECUKeyPRovisionData_Start_205 */
static void Ssc_KP_SecuredECUKeyPRovisionData_HandleInitialStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint16 *num_enabled_entries, uint8 *RID205_Step);
static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleGenericMacGenStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint8 *RID205_Step);
static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleLoadKeyStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint8 *RID205_Step);

static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleEncryptStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint8 *RID205_Step);
static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleMacGenStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																			P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
																			P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
																			uint16 num_enabled_entries	);
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_KP_SecuredECUKeyPRovisionData_CheckConditions(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
static Std_ReturnType Ssc_KP_Rid272Processing_StatusResponse(
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0
);
static void Ssc_KP_Rid272_ResetBuffers(uint8 *dataOut0, uint8 *ssc_rid272_dataOut);

static void Ssc_KP_Rid272_CopyOutputData(const uint8 *ssc_rid272_dataOut,
                                         uint8 *dataOut0);

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/* Helper functions for Ssc_KP_Rid3D9Processing */
static Std_ReturnType Ssc_KP_Rid3D9_ProcessSingleKeySlot(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                        CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer,
										CONSTP2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn1,
										CONSTP2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut1,
                                        uint8* n_key,
                                        uint8* r_key,
										Std_ReturnType *ret_rid200);

static FUNC(void, SUM_SSC_CODE) Ssc_KP_Rid3D9_InitializationHandler(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
    VAR(uint8, AUTOMATIC) *n_key,
    VAR(uint8, AUTOMATIC) *r_key,
    Std_ReturnType *ret_rid200,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer);

static FUNC(void, SUM_SSC_CODE) Ssc_KP_Rid3D9_PrepareRid200Processing(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn1,
    VAR(uint8, AUTOMATIC) n_key,
    VAR(Std_ReturnType, AUTOMATIC) ret_rid200,
    CONSTP2VAR(Dcm_OpStatusType, AUTOMATIC, RTE_APPL_DATA) OpStatus1);

static FUNC(void, SUM_SSC_CODE) Ssc_KP_Rid3D9_HandleKeyProcessingResult(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer,
    VAR(Std_ReturnType, AUTOMATIC) ret);

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid3D9_ProcessSingleKeySequence(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn1,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut1,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) n_key,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) r_key,
    P2VAR(Std_ReturnType, AUTOMATIC, RTE_APPL_DATA) ret_rid200,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
#endif
#if (SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/***********************************************************************************
 * Function name : Ssc_KP_Check_EnabledConditions_3D9
 * Description   : This function is called to check the enable conditions and the validity of key slot numbers.
 * Parameter in  : dataIn0 - buffer containing the Routine Control Option Record
 * Parameter out : none
 * Return value  : boolean - TRUE if enable conditions for RID 3D9 are met, FALSE otherwise.
 ************************************************************************************/
static FUNC(boolean, SUM_SSC_CODE) Ssc_KP_Check_EnabledConditions_3D9(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
																	  P2CONST(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                      CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    boolean ret;
    uint16 key_slot_n_idx = 1u;
    uint8 n_key_slot_valid = 0u;
    uint16 data_len;
    const uint8 csm_start = 0;

    data_len = (uint16)dataIn0[0] * SSC_RID200_272_M1M2M3Key_LEN;

    /* Enable Conditions check. [$Satisfies $SDD_SSC 380] */
    if (FALSE == Ssc_KP_RidEnableConditions())
    {
        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
        if(TRUE == Ssc_Key_Provision_Active_Flag)
        {
            /* Clear the flag in case KP already started. */
            Ssc_Key_Provision_Active_Flag = FALSE;
            /* [$Satisfies $SDD_SSC 609] */
            (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
        }
        ret = FALSE;
    }
    else if( (*currentDataLength)==(data_len+1u) )
    {
        /*  [$Satisfies $SDD_SSC 382] */
        /*Check the key slots number validity */
        while((key_slot_n_idx < data_len) &&
        	  (((dataIn0[key_slot_n_idx] >= SSC_MINIMUM_KEYID) && (dataIn0[key_slot_n_idx] <= SSC_NUMBER_KEYSLOTS_SUPPORTED))
        	  || (dataIn0[key_slot_n_idx] >= APSRKP_KEYSLOTNUMBER_THRESHOLD)
              ))
        {
            key_slot_n_idx = key_slot_n_idx + SSC_RID200_272_M1M2M3Key_LEN;
            n_key_slot_valid++;
        }

        /*Verify valid key slot numbers:
         * The number of valid key slots should correspond to the number of keys to be provisioned.
         * If at least one of the configured Key Slots has an invalid number, the provision request
         * is rejected with NRC 0x31. */
        if(n_key_slot_valid < dataIn0[0])
        {
            *ErrorCode = DCM_E_REQUESTOUTOFRANGE;
            ret = FALSE;
        }
        else
        {
            ret = TRUE;
        }
    }
    else
    {
        *ErrorCode = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT;
        ret = FALSE;
    }

    return ret;
}
#endif
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
/***********************************************************************************
 * Function name : Ssc_KeyProvisioning_IsActive
 * Description   : This function is called to check if KP is ongoing.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : boolean - TRUE if KP ongoing, FALSE otherwise.
 ************************************************************************************/
FUNC(boolean, SUM_SSC_CODE) Ssc_KeyProvisioning_IsActive(void)
{
    return (Ssc_Key_Provision_Active_Flag);
}
#endif
#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/***********************************************************************************
 * Function name : Ssc_KP_Init
 * Description   : This function is called during Init to initialize EKPSF and KSPS
 *                 flags.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 ************************************************************************************/
/* PRQA S 1532 2 */ /* This function is called in Ssc_Main_Init(). However, all functions related to Key Provisioning
 * are implemented here in favor of code readability */
FUNC(void, SUM_SSC_CODE) Ssc_KP_Init(void)
{
    /* Assuming NvM_ReadAll completed successfully, read EKPS Flag RAM block. [$Satisfies $SDD_SSC 314] */
    Ssc_KP_EcuKeyProvisionStateFlag = Ssc_Main_GetNvm_EkpsFlag();

    /* Assuming NvM_ReadAll completed successfully, read KSPS Flags RAM block. [$Satisfies $SDD_SSC 314] */
    Ssc_Main_GetNvm_KspsFlags(Ssc_KP_KeySlotProvisionStateFlags);

    /* Init KP Active Flag. */
    Ssc_Key_Provision_Active_Flag = FALSE;

    /* [$Satisfies $SDD_SSC 412] [$Satisfies $SDD_SSC 417] Calculate */
    /* PRQA S 3469 3*/ /*Function-like macro defined by the RTE*/
    /*Ssc_Average_Time_To_Provision_Key_Slot from calibrated parameters SSC_DIAG_TimeOverhead and SSC_MFG_KeyProvisionTime in ms */
	Ssc_Average_Time_To_Provision_Key_Slot = (Rte_CData_SSC_MFG_KeyProvisionTime());
	Ssc_Average_Time_To_Provision_Key_Slot = ((Ssc_Average_Time_To_Provision_Key_Slot - Rte_CData_SSC_DIAG_TimeOverhead()) / (SSC_NUMBER_KEYSLOTS_SUPPORTED - 1u));

	/* Data length in number of Bytes of key slots supported for Key Slot Provision State Flags_21to50 */
	Ssc_Prv_GetDataLength_KSPS_21to50(&Ssc_KP_KSPS_21to50_DataLength);
	Ssc_Prv_GetDataLength_KSPS_51to100(&Ssc_KP_KSPS_51to100_DataLength);
	Ssc_Prv_GetDataLength_KSPS_101to150(&Ssc_KP_KSPS_101to150_DataLength);
	Ssc_Prv_GetDataLength_KSPS_151to200(&Ssc_KP_KSPS_151to200_DataLength);
	Ssc_Prv_GetDataLength_KSPS_201to255(&Ssc_KP_KSPS_201to255_DataLength);

	//updating the data split indicator
    Ssc_Prv_UpdateDataSplitIndicator();
}
#endif
/***********************************************************************************
 * Function name : Ssc_KP_TimerIncrement
 * Description   : This function is called in Ssc_Main (cyclically) to increment the counter
 *                 dedicated to Key Provisioning timeout timer .
 * Parameter in  : increment - step increment in us for counter
 * Parameter out : none
 * Return value  : none
 ************************************************************************************/
/* PRQA S 1532 2 */ /* This function is called in Ssc_Main(). However, all functions related to Key Provisioning
 * are implemented here in favor of code readability */
FUNC(void, SUM_SSC_CODE) Ssc_KP_TimerIncrement(uint32 increment)
{
    Ssc_Main_Counter_KP += increment;
}
#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/***********************************************************************************
 * Function name : Ssc_KP_Check_and_Set_EcuProvisionFlag
 * Description   : This function checks if the KSPS Flag of the updated Key Slot
 *                 should be set. It also set the EKPS Flag if all KSPS Flags are
 *                 set.
 * Parameter in  : key - key slot number
 * Parameter out : none
 * Return value  : E_NOT_OK if an NvM_WriteBlock request fails for any Flag,
 *                 E_OK otherwise
 ************************************************************************************/
/*[$Satisfies $SDD_SSC 362] [$Satisfies $SDD_SSC 389] */
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Check_and_Set_EcuProvisionFlag(uint8 key)
{
    uint32 i;
    boolean allset = TRUE;
    Std_ReturnType ret = E_OK;
    /* Set the Key Slot Provision State Flag only if not previously set.*/
    if (TEST_KEY_SLOT_PROVISIONED(key) == 0U)
    {
        SET_KEY_SLOT_PROVISIONED(key);
        /* Keyslot changed, hence request the NVM Write. */
        if (E_PENDING != Ssc_Main_NvmWrite_KspsFlags(Ssc_KP_KeySlotProvisionStateFlags))
        {
            /* NvM Write request failed. */
            ret = E_NOT_OK;
        }
    }
    /* If EKPSF is 0, check to see if it should be set to 1 */
    if (Ssc_KP_EcuKeyProvisionStateFlag == 0u)
    {
        for (i = 0; i < SSC_KSPS_FLAGS_BYTE_SIZE; i++)
        {
            if ((Ssc_KP_KeySlotProvisionStateFlags[i] & Ssc_Key_Slot_Provision_All_Keys_Mask[i]) != Ssc_Key_Slot_Provision_All_Keys_Mask[i])
            {
                allset = FALSE;
            }
        }
        /* if allset is TRUE, that means all supported keys are provisioned. */
        if (allset != FALSE)
        {
        	/* [$Satisfies $SDD_SSC 363] [$Satisfies $SDD_SSC 390] */
            Ssc_KP_EcuKeyProvisionStateFlag = 1u;

			/* [$Satisfies $SDD_SSC 364] [$Satisfies $SDD_SSC 391] */
            /* Perform a Nvm write operation and handle any rollbacks in the event of a failure */
            if (E_PENDING != Ssc_Main_NvmWrite_EkpsFlag(Ssc_KP_EcuKeyProvisionStateFlag))
            {
                /* NvM Write request failed, so reset the EKPS Flag and update the NVM Ram block to the previous state */
                Ssc_KP_EcuKeyProvisionStateFlag = 0u;
                Ssc_NVMECUProvisionStateFlag_FP.NvmRamBlock[0] = Ssc_KP_EcuKeyProvisionStateFlag;
                ret = E_NOT_OK;
            }
        }
    }

    return ret;
}

/***********************************************************************************
 * Function name : SSC_Check_WriteFlagResult
 * Description   : This function checks if the KSPS Flag of the updated Key Slot
 *                 should be set. It also set the EKPS Flag if all KSPS Flags are
 *                 set.
 * Parameter in  : NumOfLeftKeys - the number of remaining key slots
 * Parameter in  : keySlot - key slot number
 * Parameter out : none
 * Return value  : E_NOT_OK if an NvM_WriteBlock request fails,
 *                 E_OK otherwise
 ************************************************************************************/
static Std_ReturnType SSC_Check_WriteFlagResult(uint8 NumOfLeftKeys, uint8 keySlot)
{
	Std_ReturnType writeFlagsResult;
	if(NumOfLeftKeys == 0u)
	{
		writeFlagsResult = Ssc_KP_Check_and_Set_EcuProvisionFlag(keySlot);
	}
	else
	{
		if(TEST_KEY_SLOT_PROVISIONED(keySlot) == 0u)
		{
			SET_KEY_SLOT_PROVISIONED(keySlot);
		}
		writeFlagsResult = E_OK;
	}

	return writeFlagsResult;
}
#endif

/***********************************************************************************
 * Function name : Ssc_KP_RidEnableConditions
 * Description   : This function checks the Enable Conditions of RIDs 0x200, 0x204,
 *                 0x205, and a subset for 0x272, and 0x03D9
 * Parameter in  : none
 * Parameter out : none
 * Return value  : TRUE if Normal Communication is disabled on all channels AND
                   Vehicle Power Mode is OFF, FALSE otherwise
 ************************************************************************************/
 /* [$Satisfies $SDD_SSC 353] */
static FUNC(boolean, SUM_SSC_CODE) Ssc_KP_RidEnableConditions(void)
{
    boolean ret = TRUE;
    uint8 i;
    SUM_DiagNormalCom_ModeType status;

    if (OFF == Rte_DRead_RP_PowerMode_VehiclePowerMode())
    {
    	/* PRQA S 2877 6*/ /* The number of channels is configurable */
        for (i = 0; i < SSC_NUMBER_CHANNELS; i++)
        {
            if ((RTE_E_OK != Ssc_DisableNormalComm_Channels[i](&status))
                || (SUM_DiagNormalCom_Enable == status))
            {
                ret = FALSE;
                break;
            }
        }
    }
    else
    {
        ret = FALSE;
    }

    return ret;
}
/***********************************************************************************
 Function name :   Ssc_KP_MACT_Select_Enabled_Entries
 Description   :   Select MACT entries enabled by their calibration parameter.
                   If the output buffer is NULL or too small, the function will only
                   return the number of entries without populating the buffer.
 Parameter in  :   indexes_len Length of the output array
 Parameter out :   indexes     Output array of MACT indexes
 Return value  :   Number of indexes written to the output array
 ************************************************************************************/
/* [CYS-VMAc6f60_287] [CYS-VMAf28a40_521] [CYS-VMAf28a40_522] */

#if (SSC_NUM_OF_MACT_ENTRIES > 0)
FUNC(uint16, SUM_SSC_IVNA_CODE) Ssc_KP_MACT_Select_Enabled_Entries(uint16 *indexes, uint16 indexes_len)
{
    uint16 cursor = 0u;
    uint16 i;
    boolean entry_enabled;
    boolean pdu_disabled;
    Std_ReturnType retRTE_DisTxPdu;
    uint8 j;

    for (i = 0u; i < SSC_NUM_OF_MACT_ENTRIES; i++)
    {
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
        /* If this is a Tx message, check the SSM_C_DisableTx parameter, otherwise
         * check the MACT calibration parameter.
         */
        if (Ssc_MACT_MessageConfiguration[i].MessageTx == TRUE)
        {
            pdu_disabled = TRUE;
            if(Ssc_TxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
            {
            	/* In case Service Protocol, disable Tx PDU is not applicable */
            	retRTE_DisTxPdu = RTE_E_OK;
            	pdu_disabled = FALSE;
            }
            else
            {
            	retRTE_DisTxPdu = Ssc_TxMessage_Configuration[Ssc_MACT_MessageConfiguration[i].MessageIndex].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pdu_disabled);
            }

            entry_enabled = (boolean)((retRTE_DisTxPdu == RTE_E_OK) && (pdu_disabled == FALSE));
        }
        else
#endif /* SSC_NUM_TX_SECURED_MESSAGES */
        {
        	entry_enabled = FALSE;
        	for(j=0; (!entry_enabled) && (j<Ssc_Message_Configuration_Table.Entries[i].VariableFieldsCollection.VariableFieldsNumber); j++)
        	{
        		entry_enabled = Ssc_Message_Configuration_Table.Entries[i].VariableFieldsCollection.VariableFields[j].EntryEnabled();
        	}
        }

        if (entry_enabled == TRUE)
        {
            /* We expect an array capable of holding the maximum number of indexes */
            if ((indexes != NULL_PTR) && (indexes_len >= SSC_NUM_OF_MACT_ENTRIES))
            {
                indexes[cursor] = i;
            }

            cursor++;
        }
    }
    return cursor;
}
#endif /* SSC_NUM_OF_MACT_ENTRIES */

#if SSC_NUM_OF_MACT_ENTRIES > 0
/***********************************************************************************
 Function name :   Ssc_Key_Slot_Numbers_Validity
 Description   :   Search for Key Slot number greater than NOKSS
					(SSC_NUMBER_KEYSLOTS_SUPPORTED)
 Parameter in  :   -
 Parameter out :   -
 Return value  :   FALSE if at least one key slot number greater than NOKSS
 ************************************************************************************/
/* PRQA S 1532 2 */ /* This function is called in Ssc_Main_CheckU19A3_57(). However, all functions related to Key Provisioning
 * are implemented here in favor of code readability */
FUNC(boolean, SUM_SSC_IVNA_CODE) Ssc_Key_Slot_Numbers_Validity(void)
{
	uint16 i, j;
	boolean returnValue;

	returnValue = TRUE;
    for (i = 0; (returnValue) && (i<SSC_NUM_OF_MACT_ENTRIES); i++)
    {
		for (j=0u; j<Ssc_Message_Configuration_Table.Entries[i].VariableFieldsCollection.VariableFieldsNumber; j++)
		{
			/* PRQA S 2992 1 */ /* PRQA S 2996 1 */ /* PRQA S 2880 4 */ /*KeySlotNo and SSC_NUMBER_KEYSLOTS_SUPPORTED depend on the configuration, so this condition is not always false*/
			if (Ssc_Message_Configuration_Table.Entries[i].VariableFieldsCollection.VariableFields[j].KeySlotNo>SSC_NUMBER_KEYSLOTS_SUPPORTED)
			{
				returnValue = FALSE;
				break;
			}
		}
    }

    return returnValue;
}
#endif

/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
* Read_F080_Data_CheckRead implementation.
*
* This runnable implements the ConditionCheckRead service for the DID 0xF080 ECU Key Provision State Flag.
* It checks if the conditions to read the DID 0xF080 are met.
*
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* PRQA S 1503 3*/ /* This function will be called by OS */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F080_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                 P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	Std_ReturnType ret;
    SUM_PARAM_UNUSED(OpStatus);
	if(Ssc_Get_Ivmas()==TRUE)
	{
       *ErrorCode = 0;
       ret=E_OK;
	}
	else
	{
		*ErrorCode=DCM_E_REQUESTOUTOFRANGE;
		ret=E_NOT_OK;
	}
    return ret;
}
/*
* 
*
*  The function allows to restore the values that were in the KSPS and EKPS buffers before the write request was made.
*  This is required in case the NVM write request failed, to maintain the consistency between RAM and NVM.
*
*@param[in]  P2VAR(uint8) the buffer contains the previous values of the KSPS Flags
*@param[in]  const uint8 size of the buffer
*@param[in]  const uint8  the previous value of the EKPS Flag

*@return void
*/
static void Ssc_RestoreValuesOnNvmFailure(const uint8* previousKspsValues, const uint8 size, const uint8 previousEkpsfValue)
{
    uint8 i;
    /* EKPS Flag*/
    Ssc_KP_EcuKeyProvisionStateFlag = previousEkpsfValue;
    Ssc_NVMECUProvisionStateFlag_FP.NvmRamBlock[0] = previousEkpsfValue;
    /*KSPS Flags*/
    for(i=0; i < size; i++)
    {
        Ssc_KP_KeySlotProvisionStateFlags[i] = previousKspsValues[i];
        Ssc_NVMKeySlotProvisionFlags_FP.NvmRamBlock[i] = previousKspsValues[i];
            
    }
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
* Write_F080_Data implementation.
*
* This runnable implements the WriteData service for the DID 0xF080 ECU Key Provision State Flag.
* It updates the value of the EKPS and KSPS Flags, only if EKPSF is 1.
*
*@param[in]  P2CONST(uint8)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* PRQA S 1503 3*/ /* This function will be called by OS */ 
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Write_F080_Data(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) Data,
                                                        VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                        P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    uint8 i;
    /* Support buffer for KSPS Flags and EKPS Flag to preserve consistency during NvM write operations */
    static uint8 previousKspsValues[SSC_KSPS_FLAGS_BYTE_SIZE];
    static uint8 previousEkpsfValue;
    Std_ReturnType ret = E_NOT_OK;
    Std_ReturnType ekpsfWriteResult;
    Std_ReturnType kspsfWriteResult;
    static Std_ReturnType ekpsFlagErrorStatus;
    static Std_ReturnType kspsFlagsErrorStatus;

    if(Ssc_Get_Ivmas()==TRUE)
    {
		switch (OpStatus)
		{
			case DCM_INITIAL:
				if (0u == *Data)
				{   
        	        /* [$Satisfies $SDD_SSC 318] *//* Update flags only if EKPSF is 1. */
					if (Ssc_KP_EcuKeyProvisionStateFlag == 1u)
					{   
                        /* Copy the current EKPS Flag value before updating, in case a rollback is required. */
                        previousEkpsfValue = Ssc_KP_EcuKeyProvisionStateFlag;
						/* Set the EKPS Flag to zero */
						Ssc_KP_EcuKeyProvisionStateFlag = 0u;

						for (i = 0; i < SSC_KSPS_FLAGS_BYTE_SIZE; i++)
						{   
                            /* Copy KSPS flags, before zeroing, in case a rollback is required. */
                            previousKspsValues[i] = Ssc_KP_KeySlotProvisionStateFlags[i];
                            /* Set the KPS Flag to zero */
							Ssc_KP_KeySlotProvisionStateFlags[i] = 0u;
						}
                        /* Perform the Nvm operations */
						ekpsfWriteResult = Ssc_Main_NvmWrite_EkpsFlag(Ssc_KP_EcuKeyProvisionStateFlag);
						kspsfWriteResult = Ssc_Main_NvmWrite_KspsFlags(Ssc_KP_KeySlotProvisionStateFlags);
                        
                        /* Check if any of the NvM write requests failed */
						if ((E_PENDING != ekpsfWriteResult)|| (E_PENDING != kspsfWriteResult))
						{
							/* NvM Write request failed, so restore the previous values for EKPS and KSPS Flags */
                            Ssc_RestoreValuesOnNvmFailure(previousKspsValues, SSC_KSPS_FLAGS_BYTE_SIZE, previousEkpsfValue);
                            
							*ErrorCode = DCM_E_GENERALPROGRAMMINGFAILURE;
						}
						else
						{
							/* NvM Write request accepted. */
							ret = E_PENDING;
							/* Reset error status variables. */
							ekpsFlagErrorStatus = E_OK;
							kspsFlagsErrorStatus = E_OK;
						}
					}
					else
					{
						/* Just return OK if EKPSF already at 0. */
						ret = E_OK;
					}
				}
				else
				{
					/* Value not allowed. */
					*ErrorCode = DCM_E_REQUESTOUTOFRANGE;
				}
				break;
			case DCM_PENDING:
				Ssc_Main_GetEkpsFlagsErrorStatus(&ekpsFlagErrorStatus);
				Ssc_Main_GetKspsFlagsErrorStatus(&kspsFlagsErrorStatus);
				if ((E_OK == ekpsFlagErrorStatus)
					&& (E_OK == kspsFlagsErrorStatus))
				{
					/* All NvM writes completed successfully. */
					ret = E_OK;
				}
				else if ((E_NOT_OK == ekpsFlagErrorStatus)
						 || (E_NOT_OK == kspsFlagsErrorStatus))
				{
					/* At least one write failed. Rollback RAM state to previous values. */
					Ssc_RestoreValuesOnNvmFailure(previousKspsValues, SSC_KSPS_FLAGS_BYTE_SIZE, previousEkpsfValue);
                    
					*ErrorCode = DCM_E_GENERALPROGRAMMINGFAILURE;
				}
				else
				{
					/* Some NvM WriteBlock is still pending. */
					ret = E_PENDING;
				}
				break;
			default:
				/* Nothing to do */
				break;
		}
    }
    else
    {
    	*ErrorCode=DCM_E_REQUESTOUTOFRANGE;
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
* Read_F080_Data implementation.
*
* This runnable implements the ReadData service for the DID 0xF080 ECU Key Provision State Flag.
* It provides the current value of DID 0xF080.
*
*@param[in]   Dcm_OpStatusType
*@param[out]  CONSTP2VAR(uint8)
*@return Std_ReturnType
*/
/* PRQA S 1503 3*/ /* This function will be called by OS */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F080_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                       P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    switch (OpStatus)
    {
        case DCM_INITIAL:
        case DCM_PENDING:
            /* Write the ECU Provision state flag into the pointer provided */
            *Data = Ssc_KP_EcuKeyProvisionStateFlag;
            break;
        default:
            /* Nothing to do */
            break;
    }
    return E_OK;
}
/**
* @}
* @}
*/
/***********************************************************************************
 Function name :   Read_F081_Data_Index0
 Description   :   Byte 0 of F081 (ISPKSP) indicates if the ECU has an integrated security peripheral for key storage, returning 0x01 if supported, otherwise 0x00.
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index0(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    /* Byte 0 contains the Integrated Security Peripheral Key Storage Present (ISPKSP) field. */
    Data[0] = 1u;
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index1
 Description   :   Byte 1 of F081 (IVMAS) If the ECU supports Message Authentication, byte one of this DID shall be returned as 0x01, otherwise 0x00.
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index1(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
	/*[$Satisfies $SDD_SSC 434][$Satisfies $SDD_SSC 435]*/
    /* Byte 1 contains the In Vehicle Message Authentication Supported (Ssc_Get_Ivmas()) field. */
    if(Ssc_Get_Ivmas()==FALSE)
    {
        Data[1] = 0u;
    }
    else
    {
        Data[1] = 1u;
    }
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index2
 Description   :   Byte 2 of F081: Number of Key Slots Supported (NOKSS)
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index2(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    /* Byte 2 contains the Number of Key Slots Supported (NOKSS) field. */
    Data[2] = SSC_NUMBER_KEYSLOTS_SUPPORTED;
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index3
 Description   :   Byte 3 of F081: Key Slot Provision State Flags 2-9
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index3(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    /* Byte 3 contains the Key Slot Provision State Flags (KSPS) from Key_2 to Key_9. */
    Data[3] = Ssc_KP_KeySlotProvisionStateFlags[0];
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index4
 Description   :   Byte 4 of F081: Key Slot Provision State Flags 10-17
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index4(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    /* Byte 4 contains the Key Slot Provision State Flags (KSPS) from Key_10 to Key_17. */
    Data[4] = Ssc_KP_KeySlotProvisionStateFlags[1];
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index5
 Description   :   Byte 5 of F081: Key Slot Provision State Flags 18-20
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index5(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    /* Byte 5 contains the Key Slot Provision State Flags (KSPS) from Key_18 to Key_20. */
    /* Bit 4 - bit 1 are set to 0, while bit 0 is set to ECU Key Provision State Flag (EKPSF). */
    Data[5] = Ssc_KP_KeySlotProvisionStateFlags[2] & SSC_F081_BYTE6_MASK;
    Data[5] = Data[5] | (Ssc_KP_EcuKeyProvisionStateFlag & 0x01u);
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index6
 Description   :   Byte 6 to byte 9 of F081: Key Slot Provision State Flags 21-50
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index6(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    uint8 i ;
    // Loop through the max 4 data entries (Byte 6 to Byte 9 - KSPS from 21To50)
    for (i = 0; i<Ssc_KP_KSPS_21to50_DataLength; i++)
    {
        /*for KSPS from 21To50, Ssc_KP_KeySlotProvisionStateFlags will be start at index 2*/
        uint8 flagIndex = (uint8)2 + i;
        uint8 byteIndex = (uint8)6 + i;

        /* Special handling for Data[9] (Byte 9), if the NOKSS > 50, then get value KSPS from key_51 to Key_52 and save them to Byte 9*/
        if ((SSC_F081_BYTE_LENGTH_KSPSF_21TO50 -(uint8)1) == i )
        {
            Data[byteIndex] |= ((Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_KSPS_MSB_MASK) << SSC_F081_KSPS_LS_OFFSET);
            /* if the NOKSS > 50, then get value KSPS from key_51 to Key_52 and save them to Byte 9*/
            if (Ssc_DataSplitDifDIDSig_21to50 == TRUE)

            {
                Data[byteIndex] |= ((Ssc_KP_KeySlotProvisionStateFlags[flagIndex+(uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET);
            }
            else
            {
                Data[byteIndex] |= ((Ssc_KP_KeySlotProvisionStateFlags[flagIndex+(uint8)1] & SSC_F081_BYTE9_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET);
            }
        }
        else
        {
            // Extract bits 0-4 from the (2 + i)th Ssc_KP_KeySlotProvisionStateFlags, shift left by 3 to fit into the desired output format
            Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_KSPS_MSB_MASK) << SSC_F081_KSPS_LS_OFFSET;
            // Extract bits 5-7 from the (3 + i)th Ssc_KP_KeySlotProvisionStateFlags, shift right by 5 to fit into the desired output format
            Data[byteIndex] |= (Ssc_KP_KeySlotProvisionStateFlags[flagIndex+(uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET;
        }
    }
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index7
 Description   :   Byte 10 to byte 15 of F081: Key Slot Provision State Flags 51-100
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index7(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    uint8 i ;
    // Loop through the max 6 data entries (Byte 10 to Byte 15 - KSPS from 51To100)
    for (i = 0; i < Ssc_KP_KSPS_51to100_DataLength; i++)
    {
        /*for KSPS from 51To100, Ssc_KP_KeySlotProvisionStateFlags will be start at index 6*/
        uint8 flagIndex = (uint8)6 + i;

        uint8 byteIndex = (uint8)10 + i;
        // Extract bits 0-4 from the (6 + i)th Ssc_KP_KeySlotProvisionStateFlags, shift left by 3 to fit into the desired output format
        Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_KSPS_MSB_MASK) << SSC_F081_KSPS_LS_OFFSET;
        // Extract bits 5-7 from the (7 + i)th Ssc_KP_KeySlotProvisionStateFlags, shift right by 5 to fit into the desired output format
        Data[byteIndex] |= (Ssc_KP_KeySlotProvisionStateFlags[flagIndex+(uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET;
    }
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index8
 Description   :   Byte 16 to byte 22 of F081: Key Slot Provision State Flags 101-150
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
/* PRQA S 3219 1 */ // The Function will be used when the condition SSC_NUMBER_KEYSLOTS_SUPPORTED match.
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index8(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    // Loop through the max 7 data entries (Byte 16 to Byte 22 - KSPS from 101To150)
    uint8 i ;
    for (i = 0; i < Ssc_KP_KSPS_101to150_DataLength; i++)
    {
        /*for KSPS from 101To150, Ssc_KP_KeySlotProvisionStateFlags will be start at index 12*/
        uint8 flagIndex = (uint8)12 + i;

        uint8 byteIndex = (uint8)16 + i;
        // Special handling for Byte 22 (Data[22])
        if((SSC_F081_BYTE_LENGTH_KSPSF_101TO150 - (uint8)1) == i)
        {
            Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_BYTE22_LSB_MASK) << SSC_F081_KSPS_LS_OFFSET;
            /* if the NOKSS > 150, then get value KSPS from key_151 to Key_156 and save them to Byte 22*/
            if (Ssc_DataSplitDifDIDSig_101to150 == TRUE) {
                    Data[byteIndex] |= ((Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_BYTE18_BIT_5TO3_MASK) << SSC_F081_KSPS_LS_OFFSET);
                    Data[byteIndex] |= ((Ssc_KP_KeySlotProvisionStateFlags[flagIndex+(uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET);
            }
        }
        else {
            // Extract the MSB and LSB values, applying shifts and masks
            Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_KSPS_MSB_MASK) << SSC_F081_KSPS_LS_OFFSET;
            Data[byteIndex] |= (Ssc_KP_KeySlotProvisionStateFlags[flagIndex+(uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET;
        }
    }
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index9
 Description   :   Byte 23 to byte 28 of F081: Key Slot Provision State Flags 151-200
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
/* PRQA S 3219 1 */ // The Function will be used when the condition SSC_NUMBER_KEYSLOTS_SUPPORTED match.
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index9(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    // Loop through the max 6 data entries (Byte 23 to Byte 28 - KSPS from 151To200)
    uint8 i ;
    for (i = 0; i < Ssc_KP_KSPS_151to200_DataLength; i++) {

            /*for KSPS from 151To200, Ssc_KP_KeySlotProvisionStateFlags will be start at index 19*/
            uint8 flagIndex = (uint8)19 + i;

            uint8 byteIndex = (uint8)23 + i;
            // Special handling for Byte 28 (Data[28])
            if ((SSC_F081_BYTE_LENGTH_KSPSF_151TO200 - (uint8)1) == i)
            {

                Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_BYTE28_BIT_7TO4_MASK) << SSC_F081_KSPS_LS_OFFSET;
                /* if the NOKSS > 200, then get value KSPS from key_201 to Key_204 and save them to Byte 24*/
                if (Ssc_DataSplitDifDIDSig_151to200 == TRUE) {
                    Data[byteIndex] |= ((Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_BYTE28_BIT_3_MASK) << 3);
                    Data[byteIndex] |= ((Ssc_KP_KeySlotProvisionStateFlags[flagIndex+(uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET);
                }
            }
            else
            {
                // Extract the MSB and LSB values, applying shifts and masks
                Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_KSPS_MSB_MASK) << SSC_F081_KSPS_LS_OFFSET;
                Data[byteIndex] |= (Ssc_KP_KeySlotProvisionStateFlags[flagIndex + (uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET;
            }
        }
}
/***********************************************************************************
 Function name :   Read_F081_Data_Index10
 Description   :   Byte 29 to byte 35 of F081: Key Slot Provision State Flags 201-255
 Parameter in  :   None
 Parameter out :   Data
 Return value  :   None
 ************************************************************************************/
/* PRQA S 3219 1 */ // The Function will be used when the condition SSC_NUMBER_KEYSLOTS_SUPPORTED match.
static FUNC(void, SUM_SSC_CODE) Read_F081_Data_Index10(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    // Loop through a maximum of 7 data entries (Byte 29 to Byte 35)
    uint8 i ;
    for (i = 0; i < Ssc_KP_KSPS_201to255_DataLength ; i++)
    {
            /*for KSPS from 151To200, Ssc_KP_KeySlotProvisionStateFlags will be start at index 25*/
            uint8 flagIndex = (uint8)25 + i;

            uint8 byteIndex = (uint8)29 + i;
            // Special handling for Byte 35 (Data[35])
            if((SSC_F081_BYTE_LENGTH_KSPSF_201TO255 - (uint8)1) == i)
            {
                 Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_BYTE35_BIT_7TO5_MASK) << SSC_F081_KSPS_LS_OFFSET;
            }
            else
            {
                // For Bytes 29 to 34
                // Extract and shift MSB and LSB, with special handling for the last entry
                Data[byteIndex] = (Ssc_KP_KeySlotProvisionStateFlags[flagIndex] & SSC_F081_KSPS_MSB_MASK) << SSC_F081_KSPS_LS_OFFSET;
                Data[byteIndex] |= (Ssc_KP_KeySlotProvisionStateFlags[flagIndex + (uint8)1] & SSC_F081_KSPS_LSB_MASK) >> SSC_F081_KSPS_RS_OFFSET;
            }
    }
}

#if ((SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)&&(SSC_NUM_OF_MACT_ENTRIES > 0))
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
* Ssc_KP_ECUKeyPRovisionData_Start_204 implementation.
*
* This runnable implements the RID 0x0204 ECU Key Provision Data provided to the Dcm module through a C/S interface.
*
*@param[in]  Dcm_OpStatusType
*@param[out]  CONSTP2VAR(uint8)
*@param[out]  CONSTP2VAR(uint16)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_KP_ECUKeyPRovisionData_Start_204(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																	    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
																		P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
																		P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    /* The SecurityAccess should be configured already in the Dcm configuration. */
    Std_ReturnType ret = E_NOT_OK;
    uint16 num_enabled_entries;
    uint32 num_bytes_written;
    /* Enable Conditions check */
    if(Ssc_Get_Ivmas()==TRUE)
    {
		if (FALSE == Ssc_KP_RidEnableConditions())
		{
			*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
		}
		else
		{
			switch (OpStatus)
			{
				case DCM_INITIAL:
				case DCM_PENDING:
					num_bytes_written = Ssc_KP_get_cal_table_response_204_205(&DataOut_DcmDspStartRoutineOutSignal_0[2]);
					num_enabled_entries = (uint16)(num_bytes_written / SSC_RID204_205_ENTRY_SIZE);

					if(num_enabled_entries>MAX_NUMBER_OF_MESSAGE_ENTRIES)
					{
				    	*ErrorCode = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT;
					}
					else
					{
						DataOut_DcmDspStartRoutineOutSignal_0[0] = (uint8) (num_enabled_entries / 256u);
						DataOut_DcmDspStartRoutineOutSignal_0[1] = (uint8) num_enabled_entries;

						/* Casting from unit32 to uint16 to number of bytes written into the buffer align with
						 * the number of Message Data entries included in the "MACT" */
						*currentDataLength =(uint16) (2u + num_bytes_written);
						ret = E_OK;
					}

					break;
				case DCM_CANCEL:
				case DCM_FORCE_RCRRP_OK:
				default:
					/* Nothing to do */
					break;
			}
		}
    }
    else
    {
    	*ErrorCode=DCM_E_REQUESTOUTOFRANGE;
    }
    return ret;
}
#endif
/**
* @}
* @}
*/
#if ((SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)&&(SSC_NUM_OF_MACT_ENTRIES > 0))
/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
* Ssc_KP_SecuredECUKeyPRovisionData_Start_205 implementation.
*
* This runnable implements the RID 0x0205 Secured ECU Key Provision Data provided to the Dcm module through a C/S interface.
*
*@param[in]  Dcm_OpStatusType
*@param[out]  CONSTP2VAR(uint8)
*@param[out]  CONSTP2VAR(uint16)
*@param[out]  CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/

/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_KP_SecuredECUKeyPRovisionData_Start_205(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                               P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
                                                                               P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    /* Done via Dcm configuration */
    Std_ReturnType ret = E_NOT_OK;
    static uint16 num_enabled_entries;
    static uint8 RID205_Step = SSC_RID205_GENERICMACGENSTEP;

    /* Enable Conditions check */
    if (E_OK == Ssc_KP_SecuredECUKeyPRovisionData_CheckConditions(ErrorCode))
    {
        switch (OpStatus)
        {
            case DCM_INITIAL:
                /* Step 1 */
                Ssc_KP_SecuredECUKeyPRovisionData_HandleInitialStep(ErrorCode,&num_enabled_entries, &RID205_Step);

            /* Fall through, no break here. */
            case DCM_PENDING: /* PRQA S 2003 */
                /* Step 3 */
                /* Rid 205 state 3 is to generate generic MAC */
                if (RID205_Step == SSC_RID205_GENERICMACGENSTEP)
                {
                    ret = Ssc_KP_SecuredECUKeyPRovisionData_HandleGenericMacGenStep(ErrorCode, &RID205_Step);
                }
                else if (RID205_Step == SSC_RID205_LOADKEYSTEP)
                {
                    /* Step 4 */
                    /* Load Key encryption to RAM KEY */
                    /* More than one diag request should not be pending at the same time, therefore, it's not required
                    * to do an exclusive area here. */
                    ret = Ssc_KP_SecuredECUKeyPRovisionData_HandleLoadKeyStep(ErrorCode, &RID205_Step);
                }

                else if (RID205_Step == SSC_RID205_ENCRYPTSTEP)
                {
                    ret = Ssc_KP_SecuredECUKeyPRovisionData_HandleEncryptStep(ErrorCode, &RID205_Step);
                }
                else if (RID205_Step == SSC_RID205_MACGENSTEP)
                {
                    ret = Ssc_KP_SecuredECUKeyPRovisionData_HandleMacGenStep(ErrorCode, DataOut_DcmDspStartRoutineOutSignal_0, currentDataLength, num_enabled_entries);
                }
                else
                {
                    /* Nothing to do */
                }
                break;
            case DCM_CANCEL:
            case DCM_FORCE_RCRRP_OK:
                RID205_Step = SSC_RID205_GENERICMACGENSTEP;
                break;
            default:
                /* Nothing to do */
                break;
        }
    }
    return ret;
}
/**
* @}
* @}
*/
#endif

/***********************************************************************************
 Function name :   Ssc_KP_SecuredECUKeyPRovisionData_CheckConditions
 Description   :   helper function to handle Checking conditions for Ssc_KP_SecuredECUKeyPRovisionData_Start_205
 ************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_KP_SecuredECUKeyPRovisionData_CheckConditions(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    Std_ReturnType ret= E_OK;
    if (Ssc_Get_Ivmas() == FALSE) {
        *ErrorCode = DCM_E_REQUESTOUTOFRANGE;
        ret = E_NOT_OK;
    }

    if (Ssc_KP_RidEnableConditions() == FALSE) {
        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
        ret = E_NOT_OK;
    }

    return ret;
}

/***********************************************************************************
 Function name :   Ssc_KP_SecuredECUKeyPRovisionData_HandleInitialStep
 Description   :   helper function to handle Initial Step for Ssc_KP_SecuredECUKeyPRovisionData_Start_205
 ************************************************************************************/
static void Ssc_KP_SecuredECUKeyPRovisionData_HandleInitialStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint16 *num_enabled_entries, uint8 *RID205_Step)
{
    uint32 locallen_var;
	/* Step 1 */
	locallen_var = Ssc_KP_get_cal_table_response_204_205(Ssc_KP_RID_205_localbuff);
	*num_enabled_entries = (uint16)(locallen_var / SSC_RID204_205_ENTRY_SIZE);

	if( *num_enabled_entries > MAX_NUMBER_OF_MESSAGE_ENTRIES )
	{
		*RID205_Step = SSC_RID205_INCORRECTMESSAGELENGTH;
		*ErrorCode = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT;
	}
	else
	{
		*RID205_Step = SSC_RID205_GENERICMACGENSTEP;
		/* Pad Zeros */
		/* Step 5 */
		locallen_var = Ssc_Prv_ZeroPadBuffer(Ssc_KP_RID_205_localbuff, locallen_var, SSC_RID205_PADDED_BUFF_SIZE, SSC_RID205_BYTE_BOUNDARY);
		SSC_WRITE_SECURE_RAM(locallen, locallen_var);
	}

}

/***********************************************************************************
 Function name :   Ssc_KP_SecuredECUKeyPRovisionData_HandleGenericMacGenStep
 Description   :   helper function to handle GenericMacGen Step for Ssc_KP_SecuredECUKeyPRovisionData_Start_205
 ************************************************************************************/
static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleGenericMacGenStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint8 *RID205_Step)
{
	Std_ReturnType ret = E_NOT_OK;
    uint32 i;
    boolean success;

	for (i = 0; i < 16u; i++)
	{
		MacGen0xFFArray[i] = 0xFFu;
	}
	SSC_WRITE_SECURE_RAM(MacResultLen, SSC_RID205_MACRESULT_LEN);
	(void)Rte_Enter_EA_Ssc_MacGen();	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
	success = Ssc_Csm_MacGenerate (MacGen0xFFArray, 16, SSC_UNLOCK_ECU_KEY, 0, MacBuff, &MacResultLen, SSC_C_KeyProvisionBusy_RetryCount);
	(void)Rte_Exit_EA_Ssc_MacGen();		/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
	if (success != FALSE)
	{
		/* Because the CSM MacGen could take a bit to finish, we don't want to use up too much CPU
			** time in one call.  Therefore, by design, return E_PENDING here.  */
		ret = E_PENDING;
		*RID205_Step = SSC_RID205_LOADKEYSTEP;
	}
	else
	{
		*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
	}
	return ret;
}

/***********************************************************************************
 Function name :   Ssc_KP_SecuredECUKeyPRovisionData_HandleLoadKeyStep
 Description   :   helper function to handle LoadKey Step for Ssc_KP_SecuredECUKeyPRovisionData_Start_205
 ************************************************************************************/
static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleLoadKeyStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint8 *RID205_Step)
{
	Std_ReturnType ret;

	if (FALSE != Ssc_Csm_RbSheLoadPlainKey(MacBuff, SSC_RID205_MACRESULT_LEN, SSC_C_KeyProvisionBusy_RetryCount))
	{
		/* Because the LoadKey could take a bit to finish, we don't want to use up too much CPU
			* time in one call.  Therefore, by design, return E_PENDING here.  */
		ret = E_PENDING;
		*RID205_Step = SSC_RID205_ENCRYPTSTEP;
	}
	else
	{
		*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
		ret = E_NOT_OK;
	}

	return ret;
}



/***********************************************************************************
 Function name :   Ssc_KP_SecuredECUKeyPRovisionData_HandleEncryptStep
 Description   :   helper function to handle Encrypt Step for Ssc_KP_SecuredECUKeyPRovisionData_Start_205
 ************************************************************************************/
static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleEncryptStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode, uint8 *RID205_Step)
{
	Std_ReturnType ret = E_NOT_OK;
	/* Step 5 */
	if(FALSE != Ssc_Csm_KeyElementManagement(SSC_CRYPTO_KE_CIPHER_IV, InitVector, SSC_INIT_VEC_SIZE))
	{
		if (FALSE != Ssc_Csm_Encrypt(Ssc_KP_RID_205_localbuff, locallen, Ssc_KP_RID_205_chipherbuff, &locallen, SSC_C_KeyProvisionBusy_RetryCount))
		{
			/* Because the Encrypt could take a bit to finish, we don't want to use up too much CPU
				** time in one call.  Therefore, by design, return E_PENDING here.  */
			ret = E_PENDING;
			*RID205_Step = SSC_RID205_MACGENSTEP;
		}
		else
		{
			*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
		}
	}
	else
	{
		*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
	}
	return ret;
}

/***********************************************************************************
 Function name :   Ssc_KP_SecuredECUKeyPRovisionData_HandleMacGenStep
 Description   :   helper function to handle MacGen Step for Ssc_KP_SecuredECUKeyPRovisionData_Start_205
 ************************************************************************************/
static Std_ReturnType Ssc_KP_SecuredECUKeyPRovisionData_HandleMacGenStep(P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
												P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
												P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
												uint16 num_enabled_entries	)
{
	Std_ReturnType ret = E_NOT_OK;
    boolean success;
    uint32 i;
	/* Step 6 */
	SSC_WRITE_SECURE_RAM(MacResultLen, SSC_RID205_MACRESULT_LEN);
	(void)Rte_Enter_EA_Ssc_MacGen();	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
	success = Ssc_Csm_MacGenerate (Ssc_KP_RID_205_chipherbuff, locallen,
	SSC_UNLOCK_ECU_KEY, 0, MacBuff, &MacResultLen, SSC_C_KeyProvisionBusy_RetryCount);
	(void)Rte_Exit_EA_Ssc_MacGen();		/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
	if (success != FALSE)
	{
		/* Step 7 */
		DataOut_DcmDspStartRoutineOutSignal_0[0] = (uint8) (num_enabled_entries / 256u);
		DataOut_DcmDspStartRoutineOutSignal_0[1] = (uint8) num_enabled_entries;
		for (i = 0; i < locallen; i++)
		{
			DataOut_DcmDspStartRoutineOutSignal_0[2u+i] = Ssc_KP_RID_205_chipherbuff[i];
		}
		for (i = 0; i < (SSC_RID205_MACRESULT_LEN); i++)
		{
			DataOut_DcmDspStartRoutineOutSignal_0[2u + locallen + i] = MacBuff[i];
		}
		*currentDataLength =(uint16)( 2u + locallen + (SSC_RID205_MACRESULT_LEN));
		ret = E_OK;
	}
	else
	{
		*ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
	}
	return ret;
}

/***********************************************************************************

 Function name :   Ssc_KP_get_cal_table_response_204_205
 Description   :   Populate a buffer with the contents of the enabled MACT entries
                   in the format required by RIDs 204 and 205
 Parameter in  :
 Parameter out :   The output buffer
 Return value  :   Number of bytes written to the buffer
 ************************************************************************************/
/* PRQA S 3206 3*/ /* This function will be used in other functions */
#if SSC_NUM_OF_MACT_ENTRIES > 0
static FUNC(uint32, SUM_SSC_CODE) Ssc_KP_get_cal_table_response_204_205(
                                      CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) buff)
{
    uint32 buff_cursor = 0u;
    uint16 i;
    uint16 indexes[SSC_NUM_OF_MACT_ENTRIES] = {0u};
    uint16 indexes_len;

    /* Get enabled MACT entries */
    indexes_len = Ssc_KP_MACT_Select_Enabled_Entries(indexes, SSC_NUM_OF_MACT_ENTRIES);

    /* Populate the buffer with messages having the VERIFY_ONLY flag cleared first. [CYS-VMAf28a40_523] */
    for (i = 0u; i < indexes_len; i++)
    {
        if (0x00u == (Ssc_Message_Configuration_Table.Entries[indexes[i]].SecurityFlags & SSC_FID_VERIFY_ONLY_SET_BITMASK))
        {
        	Ssc_KP_PopulateBufferEntry(indexes[i], buff, &buff_cursor);
        }
    }
    for (i = 0u; i < indexes_len; i++)
    {
        if (0x00u != (Ssc_Message_Configuration_Table.Entries[indexes[i]].SecurityFlags & SSC_FID_VERIFY_ONLY_SET_BITMASK))
        {
			Ssc_KP_PopulateBufferEntry(indexes[i], buff, &buff_cursor);
        }
    }

    return buff_cursor;
}

/* **********************************************************************************
 Function name :   Ssc_KP_PopulateBufferEntry
 Description   :   helper function for populating a single entry into the buffer
 Parameter in  :   index - The index of the MACT entry to be processed.
                   buff - The pointer to the buffer where the entry data will be populated.
                   buff_cursor - The pointer to the current position in the buffer where
                                 the next entry data should be written.
 Parameter out :   buff - The updated buffer with the new entry data.
                   buff_cursor - The updated buffer cursor after the entry has been added.
 Return value  :   None
 *********************************************************************************** */
static void Ssc_KP_PopulateBufferEntry(uint16 index, CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) buff, P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) buff_cursor)
{
    uint8 Ssc_OutBuff[5];
    uint8 j;

    /* Converts the integer uint64 to 5-Byte Big Endian then store in Ssc_OutBuff array for internal processing */
    Ssc_Parse_Uint64ToUint8(Ssc_Message_Configuration_Table.Entries[index].AuthenticationId, Ssc_OutBuff);

    /* Populate buffer */
    buff[(*buff_cursor)] = Ssc_OutBuff[0];
    buff[(*buff_cursor)+1u] = Ssc_OutBuff[1];
    buff[(*buff_cursor)+2u] = Ssc_OutBuff[2];
    buff[(*buff_cursor)+3u] = Ssc_OutBuff[3];
    buff[(*buff_cursor)+4u] = Ssc_OutBuff[4];

    if(Ssc_MACT_MessageConfiguration[index].MessageTx) {
        buff[(*buff_cursor)+5u] = Ssc_Message_Configuration_Table.Entries[index].VariableFieldsCollection.VariableFields[0].KeySlotNo;
    } else {
        for(j=0u; j<Ssc_Message_Configuration_Table.Entries[index].VariableFieldsCollection.VariableFieldsNumber; j++) {
            if(Ssc_Message_Configuration_Table.Entries[index].VariableFieldsCollection.VariableFields[j].EntryEnabled()) {
                buff[(*buff_cursor)+5u] = Ssc_Message_Configuration_Table.Entries[index].VariableFieldsCollection.VariableFields[j].KeySlotNo;
                break;
            }
        }
    }

    buff[(*buff_cursor)+6u] = Ssc_Message_Configuration_Table.Entries[index].SecurityFlags;
    *buff_cursor += SSC_RID204_205_ENTRY_SIZE;
}
#endif

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/***********************************************************************************
 * Function name : Ssc_KP_Rid3D9_ProcessSingleKeySlot
 * Description   : Processes a single key slot for RID 0x03D9 and updates the internal buffer
 *                 to manage the key slot statuses and provisioning state.
 * Parameter in  : dataIn0 - Buffer containing the total number of keys to process
 * Parameter in/out : internalBuffer - Internal buffer for writing the general status
 *                     and statuses of processed key slots
 * Parameter in  : dataIn1 - Buffer containing data for the current key slot to process
 * Parameter in  : dataOut1 - Buffer containing the status of the current key slot
 * Parameter in/out : n_key - Pointer to the number of keys already processed (incremented)
 * Parameter in/out : r_key - Pointer to the number of remaining keys to process (decremented)
 * Parameter in  : ret_rid200 - Pointer to value of the RID 200 processing routine for the key
 * Return value  : E_PENDING - Processing not completed, more keys remain
 *                 E_OK - Processing completed successfully
 *                 Other - Error code from RID 200 processing
 ************************************************************************************/
/* PRQA S 3673 6*/ /*We can not change 'n_key and r_key' to the type of 'pointer to const' because the value of 'Data' can be changed*/
static Std_ReturnType Ssc_KP_Rid3D9_ProcessSingleKeySlot(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                        CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer,
										CONSTP2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn1,
										CONSTP2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut1,
                                        uint8* n_key,
                                        uint8* r_key,
										Std_ReturnType *ret_rid200)
{
    Std_ReturnType ret;
    const uint8 csm_start = 0;

	/*load single key using the RID 200 function is successful*/
    if (*ret_rid200 == E_OK)
    {
        /* Store results in internal buffer instead of direct dataOut0 */
        /* Starting from byte 1, load 2 bytes per key managed: first load Key Slot Number managed  and after load current Key Slot Routine Status Record */
        if (dataIn1[0] >= APSRKP_KEYSLOTNUMBER_THRESHOLD)
        {
            /* The encrypted record of Key slot nummbers to be returned in case APSRKP is supported */
            internalBuffer[1u + (*n_key * 2u)] = dataIn1[0] - 128u;
        }
        else
        {
            internalBuffer[1u + (*n_key * 2u)] = dataIn1[0];
        }
        /* Load current Key Slot Routine Status Record */
        internalBuffer[2u + (*n_key * 2u)] = dataOut1[0];
        /* PRQA S 3673 2*/ /*We can not change 'n_key and r_key' to the type of 'pointer to const' because the value of 'Data' can be changed*/
        ++*n_key;
        --*r_key;
        /* General return status (ORed for number of keys) stored in internal buffer */
        internalBuffer[0] |= dataOut1[0];
        /* Check if there are other keys to process */
        if (*n_key < dataIn0[0])
        {
            ret = E_PENDING;
            /* Set Active Key Provisioning flag to TRUE to prevent any MacGen/MacVerify. */
            Ssc_Key_Provision_Active_Flag = TRUE;
        }
        else
        {
            ret = E_OK;
            if(TRUE == Ssc_Key_Provision_Active_Flag)
            {
                /* Set Active Key Provisioning flag to FALSE: done */
                Ssc_Key_Provision_Active_Flag = FALSE;
                /* [$Satisfies $SDD_SSC 609] */
                (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
            }

	        /* Reset ret_rid200 for new diagnostic session */
	        *ret_rid200 = E_NOT_OK;
        }
    }
    else
    {
        ret = *ret_rid200;
    }
    return ret;
}

/***********************************************************************************
 * Function Name: Ssc_KP_Rid3D9_InitializationHandler
 * Description  : Performs initialization for RID 0x03D9 processing.
 * Parameter In : dataInput - Pointer to the input buffer containing key data.
 *                dataLength - Length of the input data buffer.
 * Parameter Out: dataOutput - Pointer to the output buffer for status information.
 *                errorCode - Pointer to store error codes (NRCs) if any.
 * Parameter In/Out: keyCount - Pointer to the current key count (initially 0).
 *                   remainingKeys - Pointer to remaining keys (initial value set).
 *                   buffer - Internal buffer for temporary results.
 * Return Value : E_NOT_OK or E_PENDING.
 ***********************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_KP_Rid3D9_InitializationHandler(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
    VAR(uint8, AUTOMATIC) * n_key,
    VAR(uint8, AUTOMATIC) * r_key,
    Std_ReturnType *ret_rid200,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer)
{
    uint8 i;

    /* Key Provisioning Timeout Timer is reset to 0 to start counting from first key */
    Ssc_Main_Counter_KP = 0;

    /* Initialize key count and remaining keys */
    *n_key = 0;
    *r_key = dataIn0[0] - 1u;
    /* Set the first byte of the output buffer to 0 */
    dataOut0[0] = 0;

    /* Initialize internal buffer */
    for (i = 0u; i < (1u + (dataIn0[0] * 2u)); i++)
    {
        internalBuffer[i] = 0u;
    }

    /* Initialize ret_rid200 to E_NOT_OK */
    *ret_rid200 = E_NOT_OK;
}

/***********************************************************************************
 * Function Name: Ssc_KP_Rid3D9_PrepareRid200Processing
 * Description  : Prepares input data for RID 200 processing.
 * Parameter In : dataIn0 - Input buffer containing keys data.
 *                n_key - Number of keys already processed.
 *                ret_rid200 - Return status of RID 200 processing.
 * Parameter Out: dataIn1 - Buffer for the current key data.
 *                OpStatus1 - Prepared operation status for RID 200 processing.
 * Return Value : None
 ***********************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_KP_Rid3D9_PrepareRid200Processing(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn1,
    VAR(uint8, AUTOMATIC) n_key,
    VAR(Std_ReturnType, AUTOMATIC) ret_rid200,
    CONSTP2VAR(Dcm_OpStatusType, AUTOMATIC, RTE_APPL_DATA) OpStatus1)
{
    uint8 i;

    if (ret_rid200 == E_PENDING)
    {
        *OpStatus1 = DCM_PENDING;
    }
    else
    {
        /* Prepare input buffer for RID 200 processing */
        /*  [$Satisfies $SDD_SSC 383] */
        for (i = 0; i < SSC_RID200_272_M1M2M3Key_LEN; i++)
        {
            dataIn1[i] = dataIn0[1u + i + (SSC_RID200_272_M1M2M3Key_LEN * n_key)];
        }
        *OpStatus1 = DCM_INITIAL;
    }
}

/***********************************************************************************
 * Function Name: Ssc_KP_Rid3D9_HandleKeyProcessingResult
 * Description  : Handles the result after processing a single key.
 * Parameter In : dataIn0 - Input buffer containing keys data.
 * Parameter In/Out: dataOut0 - Output buffer for the overall status.
 *                   internalBuffer - Intermediate results buffer.
 *                ret - Return status of single key processing.
 * Return Value : None
 ***********************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_KP_Rid3D9_HandleKeyProcessingResult(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer,
    VAR(Std_ReturnType, AUTOMATIC) ret)
{
    uint8 i;
    const uint8 csm_start = 0;

	  /* All keys have been successfully provisioned; copy results to output buffer */
    if (ret == E_OK)
    {
        /* Copy internal buffer to final dataOut0 */
        for (i = 0u; i < (1u + (dataIn0[0] * 2u)); i++)
        {
            dataOut0[i] = internalBuffer[i];
        }
    }
    else if (ret == E_NOT_OK)
    {
        /* Clear the internal buffer in case of error */
        for (i = 0u; i < (1u + (dataIn0[0] * 2u)); i++)
        {
            internalBuffer[i] = 0u;
        }
        if(TRUE == Ssc_Key_Provision_Active_Flag)
        {
            /* Reset key provisioning active flag */
            Ssc_Key_Provision_Active_Flag = FALSE;
            /* [$Satisfies $SDD_SSC 609] */
            (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
        }
    }
    else
    {
        /* Provisioning of a single key is in progress; it will be handled in the next cycle */
    }
}

/***********************************************************************************
 * Function name : Ssc_KP_Rid3D9Processing
 * Description   : Core routine for RID 0X03D9. Uses internal buffering to store
 *                 dataOut0 of each Key Slot during provisioning process. Only
 *                 updates final dataOut0 when all keys are successfully processed.
 * Parameter in  : dataIn0 - buffer containing the Routine Control Option Record
 * Parameter in  : OpStatus - status of current diagnostic operation
 * Parameter out : dataOut0 - buffer for writing the Routine Status Record
 *                 (updated only when E_OK is returned)
 * Parameter out : ErrorCode - parameter for sending NRCs
 * Return value  : E_PENDING, E_NOT_OK, or E_OK
 ************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid3D9Processing(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                                                  VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
																  P2CONST(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                  CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
                                                                  CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    Std_ReturnType ret = E_NOT_OK;

    /* bulkSHE peripheral "enable" operation status (E_OK, E_NOT_OK, E_PENDING) */
    Std_ReturnType bulkSHE_ret = E_NOT_OK;

    uint8 dataOut1[1] = {0};
    static Std_ReturnType ret_rid200;
    /* Number of remaining keys to process */
    static uint8 r_key;
    /* Number of keys processed: used by RID 3D9 */
    static uint8 n_key = 0u;
    /* Buffers for Rid 200 processing routine */
    static uint8 dataIn1[SSC_RID200_272_M1M2M3Key_LEN] = {0};
    /* Controls the bulkSHE enabling phase */
    static boolean bulkSHE_isEnabling;

    /* Internal buffer to store dataOut0 of each Key Slot being provisioned */
    /* Maximum buffer size: 1 byte (overall status) + (max 100 keys * 2 bytes per key) = 201 bytes */
    static uint8 internalBuffer[1u + (SSC_NUMBER_KEYSLOTS_SUPPORTED * 2u)];

    /* The First Byte of dataIn, dataIn0[0], contains the number of Keys to be processed */

    switch (OpStatus)
    {
    case DCM_INITIAL:

         /* Check enabled conditions */
        if (TRUE == Ssc_KP_Check_EnabledConditions_3D9(dataIn0, currentDataLength, ErrorCode))
        {
        	/* Check whether GHSM init successfully */
        	if ((boolean)SSC_GHSM_SP_INIT_RESULT_OK == Ssc_GetGHSMStatus())
        	{
        		if ((boolean)SSC_GHSM_SP_PROCESS_COMPLETION == Ssc_GetGHSMCheckFinish())
        		{
        			/* Try to enable the "bulk load" function */
                	/*  [$Satisfies $SDD_SSC 605] */
        			bulkSHE_ret = Ssc_BulkSHEKeyLoad_Start();
        		}
        	}
            /* Remember if the "bulk load" function has been enabled or not (if E_PENDING, assign FALSE) */
            Ssc_BulkSHEKeyLoad_isEnabled = (bulkSHE_ret == E_OK) ? TRUE : FALSE;
            /* If the peripheral is busy or processing the request */
            if (bulkSHE_ret == E_PENDING)
            {
                bulkSHE_isEnabling = TRUE;
            }
            else
            {
                /* Handle initialization logic */
                Ssc_KP_Rid3D9_InitializationHandler(dataIn0, dataOut0, &n_key, &r_key, &ret_rid200, internalBuffer);
            }
            ret = E_PENDING;
        }
        break;

    case DCM_PENDING:

        /* If the peripheral is not done enabling the "bulk" key load yet */
        if (bulkSHE_isEnabling == TRUE)
        {
            ret = E_PENDING;
            /* Poll the peripheral state */
            bulkSHE_ret = Ssc_BulkSHEKeyLoad_Start();
            /* Remember if the "bulk load" function has been enabled or not (if still E_PENDING, assigns FALSE) */
            Ssc_BulkSHEKeyLoad_isEnabled = (bulkSHE_ret == E_OK) ? TRUE : FALSE;
            /* If the peripheral is busy */
            if (bulkSHE_ret != E_PENDING)
            {
                /* Reset retry flag */
                bulkSHE_isEnabling = FALSE;
                /* Handle initialization logic */
                Ssc_KP_Rid3D9_InitializationHandler(dataIn0, dataOut0, &n_key, &r_key, &ret_rid200, internalBuffer);
            }
        }
        else
        {
            /* Execute complete single key processing sequence */
            ret = Ssc_KP_Rid3D9_ProcessSingleKeySequence(dataIn0, dataOut0, internalBuffer, dataIn1, dataOut1,
                                                        &n_key, &r_key, &ret_rid200, ErrorCode);
        }
        break;
    case DCM_CANCEL:
    case DCM_FORCE_RCRRP_OK:
    default:
        /* Nothing to do. */
        break;
    }

    return ret;
}

/***********************************************************************************
 * Function name : Ssc_BulkSHEKeyLoad_Start
 * Description   : Enables Bulk SHE Key Load functionality using RTE interface.
 *                 Implements retry logic as per requirement 2678949 and SDV-8002.
 *                 Called at the beginning of RID 0x3D9 after preconditions are met.
 * Return value  : E_OK - Bulk SHE enabled successfully (SP_COMMAND_STATE 0x03)
 *                 E_NOT_OK - Failed to enable Bulk SHE (max retries exceeded or error)
 *                 E_PENDING - Operation in progress (busy state or retrying)
 ************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_BulkSHEKeyLoad_Start(void)
{
    /* Enable Bulk SHE Key Load */
    uint8 enableValue = 0x1u;
    uint8 status;
    uint8 returnValue;
    static uint8 enableRetryCounter = SSC_BULK_ENABLE_RETRY_VALUE;

    /* Call GhsmCdd_OP_SetBulkSheKeyLoad */
    (void)Rte_Call_RP_GHSM_SSC_BulkSHE_Update_GhsmCdd_OP_SetBulkSheKeyLoad(enableValue, &status);

    /* Read SP_COMMAND_STATE from status */
    if(status ==  SSC_GHSM_SP_CMD_STATE_COMPLETE)
    {
        /* Bulk SHE Key Load successfully enabled */
        returnValue = E_OK;
    }
    else
    {
        /* Operation did not complete successfully */
        /* Check if all configured retry attempts have been exhausted */
        /* [$Satisfies $SDD_SSC 605] [$Satisfies $SDD_SSC 610]*/
        if (enableRetryCounter == 0u)
        {
            /* Max retries exceeded - Continue with normal key provisioning process */
            enableRetryCounter = SSC_BULK_ENABLE_RETRY_VALUE;
            returnValue = E_NOT_OK;
        }
        else
        {
            /* Still have retry attempts remaining, decrement retry counter */
            enableRetryCounter--;
            returnValue = E_PENDING;
        }
    }
    /* Return operation status to caller:
     * - E_OK: Bulk load enabled successfully, proceed with bulk key provisioning
     * - E_NOT_OK: Enable permanently failed, use normal key provisioning mode
     * - E_PENDING: Enable operation in progress, call again in next cycle */
    return returnValue;
}

/***********************************************************************************
 * Function name : Ssc_BulkSHEKeyLoad_Finalize
 * Description   : Finalizes Bulk SHE Key Load following the exact state machine per SDV-8002:
 *                 Phase 1: Update system image (with retry on failure)
 *                 Phase 2: Poll operation status (with timeout monitoring)
 *                 Phase 3: Disable bulk load feature (with retry on failure)
 *
 *                 Implements single-phase execution per call for proper DCM integration.
 *                 Returns E_PENDING when phase advances or retry needed, allowing DCM
 *                 to call again in next cycle. Only returns E_OK when fully complete.
 * Parameter in  : None
 * Parameter out : None
 * Return value  : E_OK - All finalization phases completed successfully
 *                 E_NOT_OK - Finalization failed (triggers 0x61 error in caller)
 *                 E_PENDING - Phase advanced or retry needed, call again in next cycle
 ************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_BulkSHEKeyLoad_Finalize(void)
{
    Std_ReturnType operationResult;
    static Ssc_FinalizeBulkSHE_StateType bulkShePhase = BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE;

    /* Execute finalization phases sequentially until completion or retry needed */
    switch (bulkShePhase)
    {
        case BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE:
            /* Update HSM system image with retry capability */
            operationResult = Ssc_BulkSHE_UpdateSystemImage(&bulkShePhase);
            break;

        case BULKSHE_FINALIZE_PHASE_POLL_STATUS:
            /* Poll update status with timeout monitoring */
            operationResult = Ssc_BulkSHE_PollStatus(&bulkShePhase);
            break;

        case BULKSHE_FINALIZE_PHASE_DISABLE_BULK_LOAD:
            /* Disable bulk load feature with retry capability */
            operationResult = Ssc_BulkSHE_DisableBulkLoad(&bulkShePhase);
            /* Only this phase can return E_OK to indicate full completion */
            /* If E_OK here, all phases are complete - return E_OK to caller */
            /* If E_PENDING, retry needed - return E_PENDING to DCM */
            /* If E_NOT_OK, failure - return E_NOT_OK to caller */
            break;

        default:
            /* Invalid phase - reset and fail */
            bulkShePhase = BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE;
            operationResult = E_NOT_OK;
            break;
    }
    /* Handle completion: reset phase on success or definitive failure */
    if(operationResult == E_NOT_OK)
    {
        /* Failure occurred - reset phase for next operation */
        bulkShePhase = BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE;
    }

    return operationResult;
}

/***********************************************************************************
 * Function name : Ssc_BulkSHE_UpdateSystemImage
 * Description   : Executes HSM system image update with automatic retry on failure.
 *
 * Parameter out : bulkShePhase - Updated to next phase on success, unchanged on retry
 * Return value  : E_PENDING : Command accepted and phase advanced to Poll Status, or
 *                             command not yet accepted and a retry has been scheduled.
 *                 E_NOT_OK - Update failed after all retries exhausted
 ************************************************************************************/
static Std_ReturnType Ssc_BulkSHE_UpdateSystemImage(Ssc_FinalizeBulkSHE_StateType* bulkShePhase)
{
    Std_ReturnType bulkShePhaseResult;
    ecy_hsm_GhsmCdd_PgrmgStatus Ssc_BulkSHE_PgrmgStatus;
    static uint8 updateSysImgRetryCounter = SSC_UPD_SYS_IMAGE_RETRY_VALUE;

    /* Initiate system image update via LLSI interface */
    (void)Rte_Call_RP_GHSM_SSC_BulkSHE_Update_GhsmCdd_OP_UpdateSystemImage(&Ssc_BulkSHE_PgrmgStatus);

    /* Pending response received(0x01)? */
    if (Ssc_BulkSHE_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_BUSY_OK)
    {
        /* Pending response received - Transition to polling phase to monitor completion */
        *bulkShePhase = BULKSHE_FINALIZE_PHASE_POLL_STATUS;
        updateSysImgRetryCounter = SSC_UPD_SYS_IMAGE_RETRY_VALUE;
        bulkShePhaseResult = E_PENDING;
    }
    else
    {
        /* Non-pending response - handle failure with retry logic */
        if (updateSysImgRetryCounter == 0u)
        {
            /* All retry attempts exhausted - permanent failure */
            updateSysImgRetryCounter = SSC_UPD_SYS_IMAGE_RETRY_VALUE;
            bulkShePhaseResult = E_NOT_OK;
        }
        else
        {
            /* Retry attempts remaining - decrement counter and retry */
            /* [$Satisfies $SDD_SSC 607]*/
            updateSysImgRetryCounter--;
            bulkShePhaseResult = E_PENDING;
        }
    }
    return bulkShePhaseResult;
}

/***********************************************************************************
 * Function name : Ssc_BulkSHE_PollStatus
 * Description   : Polls HSM update status with timeout monitoring
 *
 * Parameter out : bulkShePhase - Updated to disable phase on success, unchanged on polling
 * Return value  : E_PENDING : Update still in progress (command not complete) or update
 *                             completed successfully and phase advanced to Disable Bulk Load.
 *                 E_NOT_OK - Update failed or timeout occurred
 ************************************************************************************/
static Std_ReturnType Ssc_BulkSHE_PollStatus(Ssc_FinalizeBulkSHE_StateType* bulkShePhase)
{
    Std_ReturnType bulkShePhaseResult;
    ecy_hsm_GhsmCdd_PgrmgStatus Ssc_BulkSHE_PgrmgStatus;
    static boolean monitorTimerActive = FALSE;

    /* Initialize monitor timer on first entry to polling phase */
    /* [$Satisfies $SDD_SSC 604]*/
    if (!monitorTimerActive)
    {
        Ssc_HSM_MonitorTimer_Start();
        monitorTimerActive = TRUE;
    }

    /* Query HSM for current update status */
    (void)Rte_Call_RP_GHSM_SSC_BulkSHE_Update_GhsmCdd_OP_GetUpdateSystemImageStatus(&Ssc_BulkSHE_PgrmgStatus);

    /* Read SP_COMMAND_STATE, Returned Command State is complete(0x03)? */
    /* [$Satisfies $SDD_SSC 608]*/
    if (Ssc_BulkSHE_PgrmgStatus.cmdState == SSC_GHSM_SP_CMD_STATE_COMPLETE)
    {
        /* Command completed - stop monitoring and evaluate programming result */
        Ssc_HSM_MonitorTimer_Stop();
        monitorTimerActive = FALSE;

        /* Returned SPPROG_PROGRAMMING_STATUS = 0x0000? */
        if (Ssc_BulkSHE_PgrmgStatus.pgrmgStatus == 0x0000u)
        {
            /* Programming successful - proceed to disable phase */
            *bulkShePhase = BULKSHE_FINALIZE_PHASE_DISABLE_BULK_LOAD;
            bulkShePhaseResult = E_PENDING;
        }
        else
        {
            /* Programming failed - permanent failure */
            *bulkShePhase = BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE;
            bulkShePhaseResult = E_NOT_OK;
        }
    }
    else
    {
        /* Command not complete - check timeout status */
        if (Ssc_HSM_MonitorTimer_IsExpired())
        {
            /* Monitor timer elapsed - timeout failure */
            Ssc_HSM_MonitorTimer_Stop();
            monitorTimerActive = FALSE;
            *bulkShePhase = BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE;
            bulkShePhaseResult = E_NOT_OK;
        }
        else
        {
            /* Timer active - continue polling */
            bulkShePhaseResult = E_PENDING;
        }
    }
    return bulkShePhaseResult;
}

/***********************************************************************************
 * Function name : Ssc_BulkSHE_DisableBulkLoad
 * Description   : Disables bulk load feature with retry capability
 *
 * Parameter out : bulkShePhase - Updated to complete on success, unchanged on retry
 * Return value  : E_OK - Bulk load disabled successfully, finalization complete
 *                 E_NOT_OK - Disable failed after all retries exhausted
 *                 E_PENDING - Retry needed or busy state, call again in next cycle
 ************************************************************************************/
static Std_ReturnType Ssc_BulkSHE_DisableBulkLoad(Ssc_FinalizeBulkSHE_StateType* bulkShePhase)
{
    Std_ReturnType bulkShePhaseResult;
    uint8 commandStatus;
    uint8 disableValue = 0x0u;
    static uint8 disableRetryCounter = SSC_BULK_DISABLE_RETRY_VALUE;

    /* Send disable command to HSM via LLSI interface */
    (void)Rte_Call_RP_GHSM_SSC_BulkSHE_Update_GhsmCdd_OP_SetBulkSheKeyLoad(disableValue, &commandStatus);

    /* Read SP_COMMAND_STATE, Returned Command State is complete(0x03)? */
    if (commandStatus == SSC_GHSM_SP_CMD_STATE_COMPLETE)
    {
        /* Command completed successfully - finalization complete */
        *bulkShePhase = BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE;
        disableRetryCounter = SSC_BULK_DISABLE_RETRY_VALUE;
        bulkShePhaseResult = E_OK;
    }
    else
    {
        /* Command failed - apply retry logic */
        if (disableRetryCounter == 0u)
        {
            /* All retry attempts exhausted - permanent failure */
            disableRetryCounter = SSC_BULK_DISABLE_RETRY_VALUE;
            *bulkShePhase = BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE;
            bulkShePhaseResult = E_NOT_OK;
        }
        else
        {
            /* Retry attempts remaining - decrement counter and retry */
            /* [$Satisfies $SDD_SSC 606]*/
            disableRetryCounter--;
            bulkShePhaseResult = E_PENDING;
        }
    }
    return bulkShePhaseResult;
}

/***********************************************************************************
 * Function name : Ssc_HSM_MonitorTimer_Start
 * Description   : Starts and initializes the HSM monitor timer for tracking timeout
 *                 operations during bulk SHE finalization process.
 *                 Reads calibration parameter and applies 10ms/bit scaling factor.
 *                 Resets all timer state variables to initial values.
 * Parameter in  : None
 * Parameter out : None
 * Return value  : None
 ************************************************************************************/
/* PRQA S 3469 4*/ /* Macros defined by the RTE */
static FUNC(void, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_Start(void)
{
    Ssc_HSM_MonitorTimer_Context.currentValue = 0u;
    Ssc_HSM_MonitorTimer_Context.timeoutValue = Rte_CData_SUM_SSC_HSM_MonitorTmr() * 10u; /* 10ms/bit scaling */
    Ssc_HSM_MonitorTimer_Context.isRunning = TRUE;
    Ssc_HSM_MonitorTimer_Context.hasExpired = FALSE;
}

/***********************************************************************************
 * Function name : Ssc_HSM_MonitorTimer_Stop
 * Description   : Stops the HSM monitor timer by disabling the running state.
 * Parameter in  : None
 * Parameter out : None
 * Return value  : None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_Stop(void)
{
    /* Disable timer operation - stops responding to increment calls.
     * Timer must be restarted with Start() to resume operation. */
    Ssc_HSM_MonitorTimer_Context.isRunning = FALSE;
}

/***********************************************************************************
 * Function name : Ssc_HSM_MonitorTimer_Increment
 * Description   : Increments the HSM monitor timer by specified milliseconds.
 *                 Only operates when timer is running and not yet expired.
 *                 Automatically sets expired flag when timeout value is reached.
 *                 Called periodically from main cycle.
 * Parameter in  : incrementMs - Time increment in milliseconds to add to timer
 * Parameter out : None
 * Return value  : None
 ************************************************************************************/
/* PRQA S 1532 1 */ /*This is called by another function */
FUNC(void, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_Increment(uint16 incrementMs)
{
    /* Only increment timer if it's running and hasn't expired yet */
    if (Ssc_HSM_MonitorTimer_Context.isRunning && !Ssc_HSM_MonitorTimer_Context.hasExpired)
    {
         /* Add the time increment to current accumulated time */
        Ssc_HSM_MonitorTimer_Context.currentValue += incrementMs;

        /* Check if accumulated time has reached or exceeded the configured timeout */
        if (Ssc_HSM_MonitorTimer_Context.currentValue >= Ssc_HSM_MonitorTimer_Context.timeoutValue)
        {
            /* Timeout reached - mark timer as expired */
            Ssc_HSM_MonitorTimer_Context.hasExpired = TRUE;
        }
    }
}

/***********************************************************************************
 * Function name : Ssc_HSM_MonitorTimer_IsExpired
 * Description   : Checks if the HSM monitor timer has expired (reached timeout).
 * Parameter in  : None
 * Parameter out : None
 * Return value  : TRUE - Timer has expired (timeout occurred)
 *                 FALSE - Timer is still running within timeout period
 ************************************************************************************/
static FUNC(boolean, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_IsExpired(void)
{
    /* Return current expiration status */
    return Ssc_HSM_MonitorTimer_Context.hasExpired;
}

/***********************************************************************************
 * Function name : Ssc_HSM_MonitorTimer_IsRunning
 * Description   : Checks if the HSM monitor timer is currently running and active.
 * Parameter in  : None
 * Parameter out : None
 * Return value  : TRUE - Timer is currently running (started and not stopped)
 *                 FALSE - Timer is stopped or not yet started
 ************************************************************************************/
/* PRQA S 1532 1 */ /*This is called by another function */
FUNC(boolean, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_IsRunning(void)
{
    /* Return current running status of the timer */
    return Ssc_HSM_MonitorTimer_Context.isRunning;
}

/***********************************************************************************
 * Function Name: Ssc_KP_Rid3D9_ProcessSingleKeySequence
 * Description  : Orchestrates the complete processing sequence for a single key in
 *                RID 0x03D9. This helper function encapsulates the four-step process:
 *                1. Prepare input data for RID 200 processing
 *                2. Execute RID 200 key provisioning operation
 *                3. Process the single key slot result and update counters
 *                4. Handle the overall processing result and manage state transitions
 * Parameter In : dataIn0 - Input buffer containing all keys data for RID 3D9
 *                n_key - Current number of keys already processed
 *                r_key - Number of remaining keys to process
 *                ret_rid200 - Current return status of RID 200 processing
 * Parameter Out: dataOut0 - Output buffer for the overall routine status
 *                dataOut1 - Buffer for the current key slot processing status
 * Parameter In/Out: internalBuffer - Internal buffer for storing intermediate results
 *                   dataIn1 - Buffer for the current key data (prepared and used)
 * Parameter Out: ErrorCode - Pointer for storing Negative Response Codes (NRCs)
 * Return Value : E_PENDING - Key processing sequence in progress, more iterations needed
 *                E_OK - Single key processing completed successfully
 *                E_NOT_OK - Error occurred during key processing sequence
 ***********************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid3D9_ProcessSingleKeySequence(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) internalBuffer,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn1,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut1,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) n_key,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) r_key,
    P2VAR(Std_ReturnType, AUTOMATIC, RTE_APPL_DATA) ret_rid200,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    Dcm_OpStatusType OpStatus1;
    Std_ReturnType current_ret_rid200;

    /* Step 1: Prepare input data for RID 200 processing */
    /* Extract current key data from the input buffer and set appropriate OpStatus */
    Ssc_KP_Rid3D9_PrepareRid200Processing(dataIn0, dataIn1, *n_key, *ret_rid200, &OpStatus1);

    /* Step 2: Execute RID 200 key provisioning operation */
    /* Load a single key to HSM using RID 200 function */
    *ret_rid200 = Ssc_KP_Rid200Processing(dataIn1, OpStatus1, dataOut1, ErrorCode, *r_key);

    /* Step 3: Process the single key slot result and update internal state */
    /* Handle logic to check if single key load was successful and manage key counters */
    current_ret_rid200 = Ssc_KP_Rid3D9_ProcessSingleKeySlot(dataIn0, internalBuffer, dataIn1, dataOut1,
                                              n_key, r_key, ret_rid200);

    /* Step 4: Handle the overall processing result and manage final output */
    /* Update final output buffer and manage state transitions based on completion status */
    Ssc_KP_Rid3D9_HandleKeyProcessingResult(dataIn0, dataOut0, internalBuffer, current_ret_rid200);

    return current_ret_rid200;
}

/***********************************************************************************
 * Function name : Ssc_KP_Rid200Processing
 * Description   : Core routine for RID 0X0200.
 * Parameter in  : dataIn0 - buffer containing the Routine Control Option Record
 * Parameter in  : OpStatus - status of current diagnostic operation
 * Parameter in  : NumOfLeftKeys - number of keys left, to be provisioned
 * Parameter out : dataOut0 - buffer for writing the Routine Status Record
 * Parameter out : ErrorCode - parameter for sending NRCs
 * Return value  : E_PENDING, E_NOT_OK, or E_OK
 ************************************************************************************/
 /* [$Satisfies $SDD_SSC 352] */
 /* PRQA S 3205 14*/ /* These variables will be used when SSC_APSRKP_SUPPORT == STD_OFF*/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid200Processing(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                                                  VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
																  CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
																  VAR(uint8, AUTOMATIC) NumOfLeftKeys)
{
    Std_ReturnType ret = E_NOT_OK;
	static boolean Rid200ProcessProvisionKeyStart = FALSE;
    switch (OpStatus)
    {
        case DCM_INITIAL:
        case DCM_PENDING:
			if (!Rid200ProcessProvisionKeyStart)
			{
				ret = Ssc_KP_Rid200_ProvisionKeyStart(dataIn0, dataOut0, ErrorCode, NumOfLeftKeys);
				if(ret == E_PENDING)
				{
					Rid200ProcessProvisionKeyStart = TRUE;
				}
			}
			else
            {

					 ret = Ssc_KP_Rid200Processing_StatusResponse(
															dataOut0);

				if (ret != E_PENDING)
				{
					Rid200ProcessProvisionKeyStart = FALSE;
				}

				if ((ret == E_OK) && (dataOut0[0] == SSC_RID_200_272_LOAD_KEY_SUCCESS))
                {
                    /* [$Satisfies $SDD_SSC 414] */
                    /* Notify other SWCs about successful key provisioning */
                    (void)Rte_Write_PP_SSC_KeyProvisioned_KeySlotId(dataIn0[0]);
                }

			}
            break;
        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
        default:
            /* Nothing to do. */
            break;
    }

    return ret;
}
/***********************************************************************************
 * Function name : Ssc_KP_Rid200_ProvisionKeyStart
 * Description   : Initializes and starts key provisioning for RID 0x0200.
 * Parameter in  : dataIn0    - buffer containing the Routine Control Option Record
 * Parameter out : dataOut0   - buffer for writing the Routine Status Record
 * Parameter out : ErrorCode  - pointer for sending Negative Response Codes (NRCs)
 * Parameter in  : NumOfLeftKeys - number of keys left to be provisioned
 * Return value  : E_PENDING (operation ongoing), E_NOT_OK (error), or E_OK (success)
 ***********************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid200_ProvisionKeyStart(
										P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
										P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
										P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
										VAR(uint8, AUTOMATIC) NumOfLeftKeys)
{


    uint8 i;
    Std_ReturnType consistencyCheckResult;

	Std_ReturnType ret = E_NOT_OK;
    Rid200ProcessResultLength = SSC_RID200_272_M1M2M3Key_LEN - 1u;

	/* Key Provisioning Timeout Timer is reset to 0 */
	Ssc_Main_Counter_KP = 0;

	/* [$Satisfies $SDD_SSC 473] [$Satisfies $SDD_SSC 355] */
	/* PRQA S 2996 3 */ /*SSC_NUMBER_KEYSLOTS_SUPPORTED depend on the configuration, so this condition is not always false*/
	/* Key Slot Number range check. */
	if ((dataIn0[0] < SSC_MINIMUM_KEYID)
		|| ((dataIn0[0] > SSC_NUMBER_KEYSLOTS_SUPPORTED) && (dataIn0[0] < APSRKP_KEYSLOTNUMBER_THRESHOLD))
		)
	{
		*ErrorCode = DCM_E_REQUESTOUTOFRANGE;
	}
	/* [$Satisfies $SDD_SSC 474] */
	/* PRQA S 3415 1 *//* Ssc_Get_APSRKPC_flag() does not have any side effects. */
	else if ((dataIn0[0] >= APSRKP_KEYSLOTNUMBER_THRESHOLD) && (Ssc_Get_APSRKPC_flag()==FALSE))
	{
		dataOut0[0] = SSC_RID_200_ENCRYPTED_RECORD_WHEN_ECU_NOT_REGIONALIZED;
		ret = E_OK;
	}
	else /* Here in two cases: if dataOut0[0] in [2, 100]; or in [130,+), SSC_APSRKP_SUPPORT and APSRKPC_flag. */
	{
		/* [$Satisfies $SDD_SSC 356] */
		for (i = 0; i < SSC_RID200_272_M1M2M3Key_LEN; i++)
		{
			m1m2m3[i] = dataIn0[i];
		}

			/* If KP Key encryption is used, decrypt the SHE Memory Update Messages M1-M3 (Control Options 2-4)
			 * with the ECU regional KP Key.
			 */
			 if(E_NOT_OK == Ssc_KP_DecryptSheKeyEnable(dataOut0, &Rid200ProcessResultLength, Rid200ProcessResultBuffer))
			{
                /* Check Key Slot ID consistency (AuthId vs UpdateId) */
                consistencyCheckResult = Ssc_Key_Slot_IdConsistency_Check(dataOut0);

				/* NOTE: Inverted logic due to requirement to return error details to tester:
				 * - If consistencyCheckResult == E_OK: No mismatch, proceed with key provisioning
				 * - If consistencyCheckResult == E_NOT_OK: Mismatch detected, error written to dataOut0[0]
				 *   In mismatch case, return E_OK to DCM so it sends dataOut0 content back to tester
				 */
				if(E_OK == consistencyCheckResult)
				{
					/* No mismatch detected: proceed with key provisioning */
					/* Set Active Key Provisioning flag to TRUE to prevent any MacGen/MacVerify */
					ret = Ssc_Provision_Key_Slot(dataOut0, NumOfLeftKeys, &Rid200ProcessCountersErrorStatus, &Rid200ProcessKspsFlagsErrorStatus, &Rid200ProcessEkpsFlagErrorStatus);
				}
                else
                {
                    /* Mismatch detected: dataOut0[0] already contains error code from consistency check.
                     * Return E_OK to DCM to allow transmission of error code to tester.
                     * This prevents key provisioning while still providing diagnostic feedback. */
                    ret = E_OK;
                }
			}

	}
	return ret;
}
/***********************************************************************************
 * Function name : Ssc_Ssc_DecryptSheKeyEnable
 * Description   : Handles APSRKP Key decryption.
 * Parameter in  :
 * Parameter out : dataOut0 - output data
 * Return value  : Std_ReturnType - standard return type (E_OK or E_NOT_OK)
 ************************************************************************************/
/* PRQA S 2889 3*/ /* This function need more return path because it have more one condition check*/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_DecryptSheKeyEnable(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
                                                                   P2VAR(uint32, AUTOMATIC,RTE_APPL_DATA) resultLength,
                                                                   P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) resultBuffer)
{
    uint8 i;
    Std_ReturnType ret = E_NOT_OK;
    uint8 const * ptr_APSRKP_KP_Key_M1M3;
    const uint8 csm_start = 0;
    if(m1m2m3[0] >= 130u)
    {
        ptr_APSRKP_KP_Key_M1M3 = Ssc_Get_APSRKP_KP_Key_M1M3();
        SSC_UNLOCK_RAM();
        keyBuffer[0] = SSC_RAM_KEY;
        for(i=0; i<(SSC_RID200_272_M1M2M3Key_LEN-1u); i++)
        {
            keyBuffer[i+1u] = ptr_APSRKP_KP_Key_M1M3[i];
        }
        SSC_LOCK_RAM();
        SSC_WRITE_SECURE_RAM(Ssc_KP_M4M5BufferLength, SSC_CSM_M4M5_LENGTH);
        /* [$Satisfies $SDD_SSC 475] */
        if (FALSE == Ssc_Csm_RbSheLoadKeySlotRamKey(keyBuffer,
                    SSC_RID200_272_M1M2M3Key_LEN,
                    SSC_C_KeyProvisionBusy_RetryCount))
        {
            dataOut0[0] = SSC_RID_200_KP_KEY_FAILED_TO_LOAD;
            ret = E_OK;

            if(TRUE == Ssc_Key_Provision_Active_Flag)
            {
                Ssc_Key_Provision_Active_Flag = FALSE;
                /* [$Satisfies $SDD_SSC 609] */
                (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
            }
            return ret;
        }

        /* What should happen if decryption fails? */
        if(FALSE == Ssc_Csm_Decrypt(m1m2m3+1u, /* The Key Slot Number in m1m2m3[0] doesn't need decryption */
                SSC_RID200_272_M1M2M3Key_LEN-1u, resultBuffer, resultLength, SSC_C_KeyProvisionBusy_RetryCount))
        {
            /* Generic and temporary management of a decryption failure. */
            dataOut0[0] = Ssc_GetSECP_Error();
            ret = E_OK;

            if(TRUE == Ssc_Key_Provision_Active_Flag)
            {
                Ssc_Key_Provision_Active_Flag = FALSE;
                /* [$Satisfies $SDD_SSC 609] */
                (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
            }

            return ret;
        }


	    m1m2m3[0] = m1m2m3[0]-128u;
	    for (i = 1u; i < SSC_RID200_272_M1M2M3Key_LEN; i++)
	    {
	        m1m2m3[i] = resultBuffer[i-1u];
	    }
    }
    return ret;
}
/*********************************************************************************************************
 * Function name : Ssc_Key_Slot_IdConsistency_Check
 * Description   : Performs key slot ID and consistency check. [$Satisfies $SDD_SSC 357]
 *                 NOTE: This function has INVERTED return logic:
 *                 - E_OK = Check passed, no mismatch detected (proceed with provisioning)
 *                 - E_NOT_OK = Mismatch detected, error code written to dataOut0[0]
 *                              (caller should return E_OK to DCM to send error to tester)
 * Parameter in  : None
 * Parameter out : dataOut0 - output data (dataOut0[0] set to error code if mismatch found)
 * Return value  : Std_ReturnType - E_OK (check passed) or E_NOT_OK (mismatch detected)
 **********************************************************************************************************/
/* PRQA S 2889 3*/ /* This function need more return path because it have more one condition check*/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Key_Slot_IdConsistency_Check(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0)
{
    Std_ReturnType ret = E_OK;
    uint8 updateId = (m1m2m3[SSC_RID_200_272_AUTH_ID_DATA_INDEX] & SSC_UPDATE_ID_BITMASK) >> 4u;
    uint8 authId = m1m2m3[SSC_RID_200_272_AUTH_ID_DATA_INDEX] & SSC_AUTH_ID_BITMASK;

    /* M1 Key Slot ID check */
    if ((SSC_MASTER_ECU_KEY_ID != authId) && (updateId != authId))
    {
        dataOut0[0] = SSC_RID_200_272_AUTH_ID_NOT_MATCH;
        ret = E_NOT_OK;
    }
    else if (FALSE == Ssc_KP_Check_KeySlotNumberM1_Consistency(m1m2m3[0], m1m2m3[SSC_RID_200_272_AUTH_ID_DATA_INDEX], FALSE))
    {
        dataOut0[0] = SSC_RID_200_272_AUTH_ID_NOT_MATCH;
        ret = E_NOT_OK;
    }
    else
    {
        /*do nothing*/
    }

    return ret;
}

/***********************************************************************************
 * Function name : Ssc_Provision_Key_Slot
 * Description   : Provisions the key slot. [$Satisfies $SDD_SSC 358]
 * Parameter in  : NumOfLeftKeys - number of remaining keys
 * Parameter out : dataOut0 - output data
 * Return value  : Std_ReturnType - standard return type (E_OK or E_NOT_OK)
 ************************************************************************************/
 /* PRQA S 2980, 2983 5*/ /* these parameters will be change if the condition met*/
static FUNC(Std_ReturnType, SUM_SSC_CODE)Ssc_Provision_Key_Slot(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0,
                                                                VAR(uint8, AUTOMATIC) NumOfLeftKeys,
                                                                P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) countersErrorStatus,
                                                                P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) kspsFlagsErrorStatus,
                                                                P2VAR(uint8, AUTOMATIC,RTE_APPL_DATA) ekpsFlagErrorStatus
                                                                )
{
    /* PRQA S 2981 4*/ /*The initialization is nessesary because it will help the logic more clear.*/
    Std_ReturnType ret = E_NOT_OK;
    Std_ReturnType writeCountersResult;
    Std_ReturnType writeFlagsResult;
    uint8 csm_start;


    if(FALSE == Ssc_Key_Provision_Active_Flag)
    {
        /* [$Satisfies $SDD_SSC 609] */
        csm_start = 1;
        (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
        Ssc_Key_Provision_Active_Flag = TRUE;
    }

    /* Part 1*/
    /* Part 2*/
    /* Part 3*/
    /* Part 4*/
    /* Part 5*/
    SSC_WRITE_SECURE_RAM(Ssc_KP_M4M5BufferLength, SSC_CSM_M4M5_LENGTH);

    /* Part 6. [$Satisfies $SDD_SSC 359] */

    if (FALSE == Ssc_Csm_RbSheLoadKeySlot(m1m2m3,
                                          SSC_RID200_272_M1M2M3Key_LEN,
                                          Ssc_KP_M4M5Buffer,
                                          &Ssc_KP_M4M5BufferLength,
                                          SSC_C_KeyProvisionBusy_RetryCount))
    {
        /* Check the BswM for SECP error status. */
        dataOut0[0] = Ssc_GetSECP_Error();
        ret = E_OK;
        Ssc_Key_Provision_Active_Flag = FALSE;
        csm_start = 0;
        /* [$Satisfies $SDD_SSC 609] */
        (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);

        /* update the flags if the last key is failing */
        if (NumOfLeftKeys == 0u)
        {
            (void)Ssc_Main_NvmWrite_KspsFlags(Ssc_KP_KeySlotProvisionStateFlags);
        }
    }
    else
    {
        /* Reset counters. Part 7.*/
        writeCountersResult = Ssc_Counter_key_has_changed(m1m2m3[0]);
        /* Set KSPS flag and EKPSF flag. */
        writeFlagsResult = SSC_Check_WriteFlagResult(NumOfLeftKeys, m1m2m3[0]);

		/* [$Satisfies $SDD_SSC 365] */
        if ((E_NOT_OK == writeCountersResult) || (E_NOT_OK == writeFlagsResult))
        {
            /* An error occurred during any NvM WriteBlock request. */
            dataOut0[0] = SSC_RID_200_272_NVM_WRITE_ERROR;
            ret = E_OK;
            if(TRUE == Ssc_Key_Provision_Active_Flag)
            {
                /* Key Provisioning terminated. */
                Ssc_Key_Provision_Active_Flag = FALSE;
                csm_start = 0;
                /* [$Satisfies $SDD_SSC 609] */
                (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
            }
        }
        else
        {
        	/* [$Satisfies $SDD_SSC 366] */
            /* Wait for NvM WriteBlock result. */
            ret = E_PENDING;
            /* Reset error status variables. */
            *countersErrorStatus = E_OK;
            *kspsFlagsErrorStatus = E_OK;
            *ekpsFlagErrorStatus = E_OK;
        }
    }
    return ret;
}
#endif
/***********************************************************************************
 * Function name : Ssc_KP_Rid200Processing_StatusResponse
 * Description   : This is a helper function for Ssc_KP_Rid200Processing, it handles Status Response
 ************************************************************************************/
static Std_ReturnType Ssc_KP_Rid200Processing_StatusResponse(
    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0
)
{
    Std_ReturnType ret;
    static Std_ReturnType countersErrorStatus;
    static Std_ReturnType kspsFlagsErrorStatus;
    static Std_ReturnType ekpsFlagErrorStatus;
    const uint8 csm_start = 0;
    /* Check NvM WriteBlock result. */
    Ssc_Main_GetCountersErrorStatus(&countersErrorStatus);
    Ssc_Main_GetKspsFlagsErrorStatus(&kspsFlagsErrorStatus);
    Ssc_Main_GetEkpsFlagsErrorStatus(&ekpsFlagErrorStatus);
    if ((E_OK == countersErrorStatus)
        && (E_OK == kspsFlagsErrorStatus)
        && (E_OK == ekpsFlagErrorStatus))
    {
        /* All NvM writes completed successfully. */
        dataOut0[0] = SSC_RID_200_272_LOAD_KEY_SUCCESS;
        ret = E_OK;
        if (Ssc_Main_Counter_KP > (Ssc_Average_Time_To_Provision_Key_Slot*1000u))
        {
            /* Timeout error: KP took longer than expected/configured [$Satisfies $SDD_SSC 409][$Satisfies $SDD_SSC 411] */
            dataOut0[0] = SSC_RID_200_272_TIMEOUT_ERROR;
            if(TRUE == Ssc_Key_Provision_Active_Flag)
            {
                /* Key Provisioning terminated. */
                Ssc_Key_Provision_Active_Flag = FALSE;
                /* [$Satisfies $SDD_SSC 609] */
                (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
            }
        }


    }
    else if ((E_NOT_OK == countersErrorStatus)
                || (E_NOT_OK == kspsFlagsErrorStatus)
                || (E_NOT_OK == ekpsFlagErrorStatus))
    {
        /* An error occurred during any NvM GetErrorStatus request. */
        dataOut0[0] = SSC_RID_200_272_NVM_WRITE_ERROR;
        ret = E_OK;
        if(TRUE == Ssc_Key_Provision_Active_Flag)
        {
            /* Key Provisioning terminated. */
            Ssc_Key_Provision_Active_Flag = FALSE;
            /* [$Satisfies $SDD_SSC 609] */
            (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
        }
    }
    else
    {
        /* Some NvM WriteBlock is still pending. */
        ret = E_PENDING;
    }
    return ret;
}
/***********************************************************************************
 * Function name : Ssc_KP_Rid272_ResetBuffers
 * Description   : Resets the RID 0x0272 output buffers to zero to prevent
 *                 transmission of invalid or stale data.
 * Parameter in  : dataOut0 - pointer to the output buffer for the Routine Status Record
 * Parameter in  : ssc_rid272_dataOut - pointer to the static buffer used to store
 *                                      persistent RID 0x0272 response data
 * Parameter out : None
 * Return value  : None
 ***********************************************************************************/
static void Ssc_KP_Rid272_ResetBuffers(uint8 *dataOut0, uint8 *ssc_rid272_dataOut)
{
    uint8 i;
    for (i = 0; i < SSC_RID272_LEN; i++)
    {
        dataOut0[i] = 0u;
        ssc_rid272_dataOut[i] = 0u;
    }
}

/***********************************************************************************
 * Function name : Ssc_KP_Rid272_CopyOutputData
 * Description   : Copies the content of the internal RID 0x0272 static buffer into
 *                 the provided output buffer when the routine processing has completed
 *                 successfully (E_OK).
 * Parameter in  : ssc_rid272_dataOut - pointer to the static buffer containing the
 *                                      Routine Status Record data
 * Parameter out : dataOut0 - pointer to the output buffer for the Routine Status Record
 * Return value  : None
 ***********************************************************************************/
static void Ssc_KP_Rid272_CopyOutputData(const uint8 *ssc_rid272_dataOut,
                                         uint8 *dataOut0)
{
    uint8 j;
    for (j = 0; j < SSC_RID272_LEN; j++)
    {
        dataOut0[j] = ssc_rid272_dataOut[j];
    }
}

/***********************************************************************************
 * Function name : Ssc_KP_Rid272Processing
 * Description   : Core routine for RID 0X0272.
 * Parameter in  : dataIn0 - buffer containing the Routine Control Option Record
 * Parameter in  : OpStatus - status of current diagnostic operation
 * Parameter out : dataOut0 - buffer for writing the Routine Status Record
 * Return value  : E_PENDING, E_NOT_OK, or E_OK
 ************************************************************************************/

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid272Processing(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                                                  VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0)
{
    Std_ReturnType ret = E_NOT_OK;
    /* Static buffer to persist output data across RTE calls */
    static uint8 ssc_rid272_dataOut[SSC_RID272_LEN];

    switch (OpStatus)
    {
        case DCM_INITIAL:
            ret = Ssc_KP_Rid272Processing_Init(dataIn0, ssc_rid272_dataOut, dataOut0);
            break;
        case DCM_PENDING:
            ret = Ssc_KP_Rid272Processing_StatusResponse(ssc_rid272_dataOut);
            if ((ret == E_OK) && (ssc_rid272_dataOut[0] == SSC_RID_200_272_LOAD_KEY_SUCCESS))
            {
                /* [$Satisfies $SDD_SSC 414] */
                /* Notify other SWCs about successful key provisioning */
                (void)Rte_Write_PP_SSC_KeyProvisioned_KeySlotId(dataIn0[0]);
            }

            break;
        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
        default:
            /* Nothing to do. */
            break;
    }

    /* Final copy to dataOut0 ONLY if return is E_OK */
    if (ret == E_OK)
    {
        Ssc_KP_Rid272_CopyOutputData(ssc_rid272_dataOut,dataOut0);
    }

    return ret;
}

/***********************************************************************************
 * Function name    : Ssc_KP_Rid272Processing_Init
 * Description      : Init routine for RID 0X0272.
 * Parameter in     : dataIn0 - buffer containing the Routine Control Option Record
 * Parameter inout  : rid272_dataOut - pointer to static buffer to persist output data across RTE calls
 * Parameter out    : dataOut0 - buffer for writing the Routine Status Record
 * Return value     : E_PENDING, E_NOT_OK, or E_OK
 ************************************************************************************/

static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_Rid272Processing_Init (
                                            P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) dataIn0,
                                            CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) rid272_dataOut,
                                            CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0)
{
	/*PRQA S 2981 1*//* The initialization in this case is useful in order to avoid undesired returned values */
    Std_ReturnType ret = E_NOT_OK;
    uint8 updateId;
    uint8 authId;
    uint8 i;
    Std_ReturnType writeCountersResult;
    static Std_ReturnType countersErrorStatus;
    uint8 csm_start;

    /* Key Provisioning Timeout Timer is reset to 0 */
    Ssc_Main_Counter_KP = 0;
    /* Clear the output buffer to make sure bad data is not sent out. */
    Ssc_KP_Rid272_ResetBuffers(rid272_dataOut, dataOut0);
    /* M1 Key Slot ID check. */
    updateId = (dataIn0[SSC_RID_200_272_AUTH_ID_DATA_INDEX] & SSC_UPDATE_ID_BITMASK) >> 4u;
    authId = dataIn0[SSC_RID_200_272_AUTH_ID_DATA_INDEX] & SSC_AUTH_ID_BITMASK;
    if ((SSC_MASTER_ECU_KEY_ID != authId)
        && (updateId != authId))
    {
        rid272_dataOut[0] = SSC_RID_200_272_AUTH_ID_NOT_MATCH;
        ret = E_OK;
    }
    else if(FALSE == Ssc_KP_Check_KeySlotNumberM1_Consistency(dataIn0[0],dataIn0[SSC_RID_200_272_AUTH_ID_DATA_INDEX], TRUE))
    {
        rid272_dataOut[0] = SSC_RID_200_272_AUTH_ID_NOT_MATCH;
        ret = E_OK;
    }
    else
    {
        /* Set Active Key Provisioning flag to TRUE and call Csm_CustomSync to prevent any MacGen/MacVerify ad. */
        /* [$Satisfies $SDD_SSC 609] */
        csm_start = 1;
        (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
        Ssc_Key_Provision_Active_Flag = TRUE;
        /* Part 1*/
        /* Part 2*/
        /* Part 3*/
        /* Part 4*/
        /* Part 5*/
        /* Prepare input data for SHE Key Load service. */
        for (i = 0; i < SSC_RID200_272_M1M2M3Key_LEN; i++)
        {
            m1m2m3[i] = dataIn0[i];
        }
        SSC_WRITE_SECURE_RAM(Ssc_KP_M4M5BufferLength, SSC_CSM_M4M5_LENGTH);
        /* Part 6.*/
        if (FALSE == Ssc_Csm_RbSheLoadKeySlot(m1m2m3,
                                                SSC_RID200_272_M1M2M3Key_LEN,
                                                Ssc_KP_M4M5Buffer,
                                                &Ssc_KP_M4M5BufferLength,
                                                SSC_C_KeyProvisionBusy_RetryCount))
        {
            /* Check the BswM for SECP error status. */
            rid272_dataOut[0] = Ssc_GetSECP_Error();
            ret = E_OK;
            /* Key Provisioning terminated. */
            /* [$Satisfies $SDD_SSC 609] */
            csm_start = 0;
            (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
            Ssc_Key_Provision_Active_Flag = FALSE;
        }
        else
        {
            /* Status with M4, M5 in RID 272. */
            /* Returned data is set to Status[1], M4[32], M5[16] */
            for (i = 0; i < Ssc_KP_M4M5BufferLength; i++)
            {
                rid272_dataOut[i+1u] = Ssc_KP_M4M5Buffer[i];
            }
            /* Reset counters. Part 7.*/
            writeCountersResult = Ssc_Counter_key_has_changed(dataIn0[0]);
            if (E_NOT_OK == writeCountersResult)
            {
                /* An error occurred during any NvM WriteBlock request. */
                rid272_dataOut[0] = SSC_RID_200_272_NVM_WRITE_ERROR;
                ret = E_OK;

                /* Key Provisioning terminated. */
                /* [$Satisfies $SDD_SSC 609] */
                Ssc_Key_Provision_Active_Flag = FALSE;
                csm_start = 0;
                (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
            }
            else
            {
                /* Wait for NvM WriteBlock result. */
                ret = E_PENDING;
                /* Reset error status variables. */
                countersErrorStatus = E_OK;
            }
        }
    }

    return ret;
}


/***********************************************************************************
 * Function name : Ssc_KP_Rid272Processing_StatusResponse
 * Description   : This is a helper function for Ssc_KP_Rid272Processing, it handles when respond status
 ************************************************************************************/
static Std_ReturnType Ssc_KP_Rid272Processing_StatusResponse(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) dataOut0)
{
    Std_ReturnType ret;
    static Std_ReturnType countersErrorStatus;
    const uint8 csm_start = 0;
    /* Check NvM WriteBlock result. */
    Ssc_Main_GetCountersErrorStatus(&countersErrorStatus);
    if (E_OK == countersErrorStatus)
    {
        /* All NvM writes completed successfully. */
        dataOut0[0] = SSC_RID_200_272_LOAD_KEY_SUCCESS;
        ret = E_OK;
        if (Ssc_Main_Counter_KP > (Ssc_Average_Time_To_Provision_Key_Slot*1000u))
        {
            /* Timeout error: KP took longer than expected/configured [$Satisfies $SDD_SSC 410] */
            dataOut0[0] = SSC_RID_200_272_TIMEOUT_ERROR;
        }

        /* Key Provisioning terminated. */
        /* [$Satisfies $SDD_SSC 609] */
        Ssc_Key_Provision_Active_Flag = FALSE;
        (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
    }
    else if (E_NOT_OK == countersErrorStatus)
    {
        /* An error occurred during any NvM WriteBlock request. */
        dataOut0[0] = SSC_RID_200_272_NVM_WRITE_ERROR;
        ret = E_OK;
        if(TRUE == Ssc_Key_Provision_Active_Flag)
        {
            /* Key Provisioning terminated. */
            /* [$Satisfies $SDD_SSC 609] */
            Ssc_Key_Provision_Active_Flag = FALSE;
            (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
        }
    }
    else
    {
        /* Some NvM WriteBlock is still pending. */
        ret = E_PENDING;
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
* Ssc_KP_PeripheralAllKeys_Start_272 implementation.
*
*  This runnable implements the RID 0x0272 Provision Security Peripheral All Keys provided to the Dcm module through a C/S interface.
*
*
*@param[in]  P2CONST(uint8)
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(uint8)
*@param[in]  VAR(uint16)
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/

/* PRQA S 1503 10*/ /* This function will be called by DCM */
/* PRQA S 3673 10 */ /* The footprint is generated by RTE. */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_KP_PeripheralAllKeys_Start_272(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
                                                                           VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                           P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
                                                                           P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    Std_ReturnType ret = E_NOT_OK;
    uint8 mecValue;
    const uint8 csm_start = 0;
    /* Enable Conditions check */
    /* PRQA S 3415 3 */ /* Ssc_KP_RidEnableConditions() checks input ports and does not generate any side effect. */
    if ((RTE_E_OK != Rte_Read_RP_MECData_GetMec(&mecValue))
        || (0u == mecValue)
        || (FALSE == Ssc_KP_RidEnableConditions()))
    {
        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
        if(TRUE == Ssc_Key_Provision_Active_Flag)
        {
            /* Clear the flag in case KP already started. */
            Ssc_Key_Provision_Active_Flag = FALSE;
            /* [$Satisfies $SDD_SSC 609] */
            (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
        }
    }
    else
    {
        /* Continue request processing */
        ret = Ssc_KP_Rid272Processing(DataIn_DcmDspStartRoutineInSignal_0, OpStatus, (uint8 *)DataOut_DcmDspStartRoutineOutSignal_0);
    }

    return ret;
}
/**
* @}
* @}
*/

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/***********************************************************************************
 * Function name   : Ssc_KP_PeripheralMultipleKey_Start_3D9
 * Description     : Handler of RID 0x3D9 Provision Security Peripheral Multiple Keys.
 * Parameter in    : dataIn0 - buffer containing the Routine Control Option Record
 * Parameter in    : OpStatus - status of current diagnostic operation
 * Parameter out   : dataOut0 - buffer for writing the Routine Status Record
 * Parameter inout : currentDataLength - Byte length of the Routine Status Record
 * Parameter out   : ErrorCode - parameter for sending NRCs
 * Return value    : E_PENDING, E_NOT_OK, or E_OK
 ************************************************************************************/
/* [$Satisfies $SDD_SSC 379] [$Satisfies $SDD_SSC 351] */
/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Ssc_KP_PeripheralMultipleKey_Start_3D9(P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
                                                                               VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                               P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
                                                                               P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
                                                                               P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
    /* General return type (accounts for the non-synchronous bulkSHE peripheral disabling operation) */
    Std_ReturnType ret;
    /* RID 0x03D9 actual result (must be preserved for the bulk SHE disabling operation) */
    static Std_ReturnType Rid3d9_ret;
    /* bulkSHE peripheral disable operation status (E_OK, E_NOT_OK, E_PENDING) */
    static boolean bulkSHE_FinalizeRequested;
    /* static buffer in order to preserve output data between calls */
    static uint8 Rid3d9_outputBuffer[1u + (SSC_NUMBER_KEYSLOTS_SUPPORTED * 2u)];
    static uint16 Rid3d9_outputLength;

    /* If RID 0x03D9 processing is complete and the bulk SHE feature is being disabled */
    /*  [$Satisfies $SDD_SSC 603] */
    if (bulkSHE_FinalizeRequested == TRUE)
    {
         /* Handle bulk SHE finalization phase */
        ret = Ssc_KP_3D9_HandleBulkSHEDisabling(DataIn_DcmDspStartRoutineInSignal_0,
                                               DataOut_DcmDspStartRoutineOutSignal_0,
                                               currentDataLength,
                                               &Rid3d9_ret,
                                               &bulkSHE_FinalizeRequested,
                                               Rid3d9_outputBuffer,
                                               Rid3d9_outputLength);
    }
    else
    {
        /* Handle regular RID 0x03D9 processing */
        ret = Ssc_KP_3D9_HandleRegularProcessing(DataIn_DcmDspStartRoutineInSignal_0,
                                                OpStatus,
                                                DataOut_DcmDspStartRoutineOutSignal_0,
                                                currentDataLength,
                                                ErrorCode,
                                                &Rid3d9_ret,
                                                &bulkSHE_FinalizeRequested,
                                                Rid3d9_outputBuffer,
                                                &Rid3d9_outputLength);
    }

    return ret;
}

/***********************************************************************************
 * Function name : Ssc_KP_3D9_HandleBulkSHEDisabling
 * Description   : Handles the bulk SHE finalization phase for RID 0x3D9 processing.
 *                 This function manages the asynchronous finalization of bulk SHE
 *                 operations, including polling the disable operation status, handling
 *                 failure scenarios, and restoring output data from static buffer.
 * Parameter in  : DataIn_DcmDspStartRoutineInSignal_0 - Input buffer containing key data
 *                 Rid3d9_outputLength - Length of preserved output data
 * Parameter out : DataOut_DcmDspStartRoutineOutSignal_0 - Final output buffer
 *                 currentDataLength - Updated response data length
 * Parameter inout: Rid3d9_ret - Previously established RID 3D9 processing result
 *                  bulkSHE_FinalizeRequested - Flag indicating finalization in progress
 *                  Rid3d9_outputBuffer - Static buffer preserving output data
 * Return value  : E_OK - Finalization completed successfully
 *                 E_NOT_OK - Finalization failed (with error handling applied)
 *                 E_PENDING - Finalization operation still in progress
 ************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_3D9_HandleBulkSHEDisabling(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
    P2CONST(Std_ReturnType, AUTOMATIC, RTE_APPL_DATA) Rid3d9_ret,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) bulkSHE_FinalizeRequested,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Rid3d9_outputBuffer,
    VAR(uint16, AUTOMATIC) Rid3d9_outputLength)
{
    Std_ReturnType ret;
    /* bulkSHE peripheral "disable" operation status (E_OK, E_NOT_OK, E_PENDING) */
    Std_ReturnType bulkSHE_ret;
    uint16 localOutputLength = Rid3d9_outputLength;

    /* Try to disable the "bulk load" function */
    bulkSHE_ret = Ssc_BulkSHEKeyLoad_Finalize();

    /* Poll the peripheral state (keep retrying as long as E_PENDING is returned) */
    if (bulkSHE_ret != E_PENDING)
    {
        /* Return the previously established RID 0x03D9 processing state */
        ret = *Rid3d9_ret;
        /* Reset retry flag */
        *bulkSHE_FinalizeRequested = FALSE;
        /* Reset bulk-SHE state flag */
        Ssc_BulkSHEKeyLoad_isEnabled = FALSE;

        /* Handle failure case from Bulk SHE finalization */
        if (bulkSHE_ret == E_NOT_OK)
        {
            /* Perform failure action and return 0x61 key slot status to 0x3D9 request */
            Ssc_BulkSHE_HandleFinalizationFailure(DataIn_DcmDspStartRoutineInSignal_0,
                                                 Rid3d9_outputBuffer,
                                                 &localOutputLength);
        }

        /* Copy the data from the static buffer to the final output */
        Ssc_KP_3D9_CopyBuffer(Rid3d9_outputBuffer,
                            localOutputLength,
                            DataOut_DcmDspStartRoutineOutSignal_0);
        *currentDataLength = localOutputLength;
    }
    else
    {
        ret = E_PENDING;
    }

    return ret;
}

/***********************************************************************************
 * Function name : Ssc_KP_3D9_HandleRegularProcessing
 * Description   : Handles the regular RID 0x3D9 key provisioning processing phase.
 *                 This function executes the core key provisioning logic, manages
 *                 bulk SHE enable operations, preserves output data in static buffer
 *                 when bulk mode is active, and initiates finalization process.
 * Parameter in  : DataIn_DcmDspStartRoutineInSignal_0 - Input buffer containing key data
 *                 OpStatus - Current DCM operation status (INITIAL/PENDING)
 * Parameter out : DataOut_DcmDspStartRoutineOutSignal_0 - Output buffer for response
 *                 currentDataLength - Response data length
 *                 ErrorCode - Negative Response Code for error conditions
 * Parameter inout: Rid3d9_ret - RID 3D9 processing result status
 *                  bulkSHE_FinalizeRequested - Flag to initiate finalization phase
 *                  Rid3d9_outputBuffer - Static buffer for data preservation
 *                  Rid3d9_outputLength - Length of preserved data
 * Return value  : E_OK - Processing completed successfully
 *                 E_NOT_OK - Processing failed with error
 *                 E_PENDING - Processing continues or finalization initiated
 ************************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_KP_3D9_HandleRegularProcessing(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
    VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength,
    P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
    P2VAR(Std_ReturnType, AUTOMATIC, RTE_APPL_DATA) Rid3d9_ret,
    P2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) bulkSHE_FinalizeRequested,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Rid3d9_outputBuffer,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) Rid3d9_outputLength)
{
    Std_ReturnType ret;
    uint16 out_length;

    if (Ssc_Get_Ivmas() == TRUE)
    {
        /* Continue request processing */
        *Rid3d9_ret = Ssc_KP_Rid3D9Processing(DataIn_DcmDspStartRoutineInSignal_0,
                                             OpStatus,
                                             currentDataLength,
                                             DataOut_DcmDspStartRoutineOutSignal_0,
                                             ErrorCode);

        /* Update Output data Length according to key slots actually provisioned */
        if (E_OK == *Rid3d9_ret)
        {
            /* General return status according to specification [$Satisfies $SDD_SSC 394] */
            if (DataOut_DcmDspStartRoutineOutSignal_0[0] != E_OK)
            {
                DataOut_DcmDspStartRoutineOutSignal_0[0] = E_NOT_OK;
            }
            /* Data length of the response is 2 bytes per key slot managed + 1 byte status */
            out_length = (((uint16)DataIn_DcmDspStartRoutineInSignal_0[0] * 2u) + 1u);
            *currentDataLength = out_length;

            /* Save data in static buffer ONLY if bulk SHE is enabled */
            if (Ssc_BulkSHEKeyLoad_isEnabled == TRUE)
            {
                Ssc_KP_3D9_CopyBuffer(DataOut_DcmDspStartRoutineOutSignal_0,
                                    out_length,
                                    Rid3d9_outputBuffer);
                *Rid3d9_outputLength = out_length;
            }
        }
    }
    else
    {
        *ErrorCode = DCM_E_REQUESTOUTOFRANGE;
        *Rid3d9_ret = E_NOT_OK;
    }

    ret = *Rid3d9_ret;

    /* If the full RID 0x03D9 processing is complete and the bulkSHE feature was enabled */
    if ((*Rid3d9_ret != E_PENDING) && (Ssc_BulkSHEKeyLoad_isEnabled == TRUE))
    {
        /* Start disabling Bulk SHE Keyload on next call */
        *bulkSHE_FinalizeRequested = TRUE;
        /* Not to be confused with the actual RID 0x03D9 return value */
        ret = E_PENDING;
    }

    return ret;
}

/***********************************************************************************
 * Function name : Ssc_KP_3D9_CopyBuffer
 * Description   : Generic function to copy data between buffers (bidirectional)
 * Parameter in  : srcBuffer - Source buffer to copy from
 * Parameter in  : length - Number of bytes to copy
 * Parameter out : destBuffer - Destination buffer to copy to
 * Return value  : None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_KP_3D9_CopyBuffer(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) srcBuffer,
    VAR(uint16, AUTOMATIC) length,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) destBuffer)
{
    uint16 i;

    for (i = 0; i < length; i++)
    {
        destBuffer[i] = srcBuffer[i];
    }
}

/***********************************************************************************
 * Function name : Ssc_BulkSHE_HandleFinalizationFailure
 * Description   : Handles failure case when Ssc_BulkSHEKeyLoad_Finalize returns E_NOT_OK.
 *                 Performs failure action and sets 0x61 key slot status for all keys
 *                 in the 0x3D9 request.
 * Parameter in  : DataIn - Input buffer containing number of keys and key data
 * Parameter out : DataOut - Output buffer to update with 0x61 error codes
 * Parameter out : currentDataLength - Updated data length for response
 * Return value  : None
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_BulkSHE_HandleFinalizationFailure(
    P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) DataIn_DcmDspStartRoutineInSignal_0,
    P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) DataOut_DcmDspStartRoutineOutSignal_0,
    P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) currentDataLength)
{
    uint8 numKeys;
    uint8 i;
    uint16 out_length;
    uint8 keySlotIndex;
    uint8 statusIndex;
    uint8 originalKeySlot;
    const uint8 csm_start = 0;

    /* Extract number of keys from input */
    numKeys = DataIn_DcmDspStartRoutineInSignal_0[0];

    /* Set overall status to failure (0x01) */
    DataOut_DcmDspStartRoutineOutSignal_0[0] = 0x01u; /* At least one key slot provisioning failed */

    /* Set 0x61 (SSC_RID_200_272_NVM_WRITE_ERROR) status for all key slots */
    for (i = 0; i < numKeys; i++)
    {
        keySlotIndex = 1u + (i * 2u);          /* Key slot number position */
        statusIndex = keySlotIndex + 1u;        /* Status position */

        /* Extract original key slot number from input data */
        originalKeySlot = DataIn_DcmDspStartRoutineInSignal_0[1u + (SSC_RID200_272_M1M2M3Key_LEN * i)];

        /* Handle APSRKP key slot numbers (encrypted records) */
        if (originalKeySlot >= APSRKP_KEYSLOTNUMBER_THRESHOLD)
        {
            DataOut_DcmDspStartRoutineOutSignal_0[keySlotIndex] = originalKeySlot - 128u;
        }
        else
        {
            DataOut_DcmDspStartRoutineOutSignal_0[keySlotIndex] = originalKeySlot;
        }

        /* Set failure status: 0x61 = SSC_RID_200_272_NVM_WRITE_ERROR */
        DataOut_DcmDspStartRoutineOutSignal_0[statusIndex] = SSC_RID_200_272_NVM_WRITE_ERROR;
    }

    /* Calculate and set the response data length */
    out_length = 1u + ((uint16)numKeys * 2u);
    *currentDataLength = out_length;

    if(TRUE == Ssc_Key_Provision_Active_Flag)
    {
        /* Set Active Key Provisioning flag to FALSE since operation failed */
        Ssc_Key_Provision_Active_Flag = FALSE;
        /* [$Satisfies $SDD_SSC 609] */
        (void)Csm_CustomSync((uint32)CSM_SYNC_DISPATCH_ID,0,0,0,0,&csm_start, (uint32)1u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR);
    }

}

#endif
/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
* KP_ConditionChk_F084_Data implementation.
*
* This runnable implements the ConditionCheckRead service for the DID 0xF084 Message Authentication Anti Replay Counters.
* This runnable is executed through any of the C/S ports generated for each separate signal of DID 0xF084.
*
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(Dcm_NegativeResponseCodeType)
*@return Std_ReturnType
*/

/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) KP_ConditionChk_F084_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                  P2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode)
{
	Std_ReturnType ret;
    SUM_PARAM_UNUSED(OpStatus);
    /* No specific condition to be checked. */
    *ErrorCode = 0;
    ret=E_OK;

	return ret;
}
/**
* @}
* @}
*/

/* Max messages defined in GB6001 */
#define SSC_F084_MAX_MESSAGES (255u)
#define SSC_F084_BYTES_PER_MESSAGE (13u)
/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
* KP_ReadDataLength_F084_Data implementation.
*
* This runnable implements the ReadDataLength service for the DID 0xF084 Message Authentication Anti Replay Counters.
* This runnable is executed through any of the C/S ports generated for each separate signal of DID 0xF084 that has no fixed data length.
*
*@param[in]  Dcm_OpStatusType
*@param[out] CONSTP2VAR(uint16)
*@return Std_ReturnType
*/

/* PRQA S 1503 3*/ /* This function will be called by DCM */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) KP_ReadDataLength_F084_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
	                                                                P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) DataLength)
{
    /* OpStatus argument ignored in this case. Following cast to avoid compiler warning. */
    (void)OpStatus;

    /* Calculate DataLength based on the number of MACT entries */
#if ((SSC_NUM_OF_MACT_ENTRIES) > SSC_F084_MAX_MESSAGES)
    if (Ssc_Get_Ivmas() == FALSE) {
        /* 1 byte for the number of entries */
        *DataLength = 1u;
    } else {
        /* 1 byte for the number of entries plus the maximum number of messages times the bytes per message */
        *DataLength = 1u + SSC_F084_MAX_MESSAGES * SSC_F084_BYTES_PER_MESSAGE;
    }
#elif ((SSC_NUM_OF_MACT_ENTRIES) == 0u)
    /* 1 byte for the number of entries */
    *DataLength = 1u;
#else
    if (Ssc_Get_Ivmas() == FALSE) {
        /* 1 byte for the number of entries */
        *DataLength = 1u;
    } else {
        /* 1 byte for the number of entries plus the number of enabled entries times the bytes per message */
        *DataLength = 1u + (Ssc_KP_MACT_Select_Enabled_Entries(NULL_PTR, 0) * SSC_F084_BYTES_PER_MESSAGE);
    }
#endif

    return (E_OK);
}
/**
* @}
* @}
*/

/***********************************************************************************
 Function name :   KP_Read_F084_Data
 Description   :   F084 Did data server
 Parameter in  :   OpStatus
 Parameter out :   Data
 Return value  :   pending, not_ok, or ok
 ************************************************************************************/

/* PRQA S 3206 3*/ /* PRQA S 1532 1*/ /* This function will be called by the runnable that implements the ReadData service for the DID 0xF084 */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) KP_Read_F084_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                          CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data)
{
    static uint16 indexes[SSC_NUM_OF_MACT_ENTRIES] = {0u};
    static uint16 indexes_len;
    Std_ReturnType ret = E_OK;

    switch (OpStatus)
    {
        case DCM_INITIAL:
        case DCM_PENDING:
            /* Read the number of entries */
            KP_Read_F084_NumEntries(Data, indexes, &indexes_len);

            /* Only call KP_Read_F084_Msg_ID_Counter if indexes_len > 0 */
            if (indexes_len > 0u)
            {
                KP_Read_F084_Msg_ID_Counter(Data, indexes, indexes_len);
            }
            break;

        case DCM_CANCEL:
        case DCM_FORCE_RCRRP_OK:
        default:
            /* Nothing to do */
            break;
    }

    return (ret);
}

/***********************************************************************************
 Function name :   KP_Read_F084_NumEntries
 Description   :   Helper function for reading the number of entries for F084
 Parameter in  :   indexes, indexes_len
 Parameter out :   Data, indexes_len
 Return value  :
 ************************************************************************************/
static FUNC(void, SUM_SSC_IVNA_CODE) KP_Read_F084_NumEntries(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data, uint16* indexes, uint16 *indexes_len)
{
    /* For ECUs that do not support in-vehicle message authentication (IVMAS = 0)
     * the first byte Number of Entries shall report 00 and no other data is returned.
     */
    if (Ssc_Get_Ivmas() == FALSE)
    {
        *indexes_len = 0;
    }
    else
    {
         /*  Byte0 is the number of messages being returned. Since it's an 8 bit value,
         *  check to make sure there aren't more than 255 messages.
         */
#if (SSC_NUM_OF_MACT_ENTRIES > 0) /* Because the below function only enable when SSC_NUM_OF_MACT_ENTRIES > 0 */
		*indexes_len = Ssc_KP_MACT_Select_Enabled_Entries(indexes, SSC_NUM_OF_MACT_ENTRIES);
#else
		*indexes_len = 0u;
#endif
        /* Ensure the number of messages does not exceed the maximum allowed */
        if (*indexes_len > SSC_F084_MAX_MESSAGES)
        {
            *indexes_len = SSC_F084_MAX_MESSAGES;
        }
    }

    /* Set the number of entries in the Data array */
    Data[0] = (uint8)(*indexes_len);
}

/***********************************************************************************
 Function name :   KP_Read_F084_Msg_ID_Counter
 Description   :   helper function for reading Message ID and Counter for F084
 Parameter in  :   indexes, indexes_len
 Parameter out :   Data, indexes
 Return value  :
 ************************************************************************************/
static FUNC(void, SUM_SSC_IVNA_CODE) KP_Read_F084_Msg_ID_Counter(CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data,const uint16* indexes, uint16 indexes_len)
{
    uint32 cursor = 1u; /* Start at 1 to skip the Number of Entries byte */
    uint16 i, j;
    uint64 counter;
    uint8 Ssc_OutBuff[5];
    /* Authentication ID and Counters for the remaining messages.
     * The first Authentication ID and counter are sent in cases 1 and 2 */
    for(i = 0u; i < indexes_len; i++)
    {
        /* PRQA S 3200 3 */ /* The output as Ssc_OutBuff is being used to update Data[] buffer below */
        /* Converts the integer uint64 to 5-Byte Big Endian then store in Ssc_OutBuff array for internal processing */
        Ssc_Parse_Uint64ToUint8(Ssc_Message_Configuration_Table.Entries[indexes[i]].AuthenticationId, Ssc_OutBuff);
        /* Write the Authentication ID */
        for (j = 0u; j < SSC_SIZE_OF_MSGID; j++)
        {
            Data[cursor + j] = Ssc_OutBuff[j];
        }
        cursor += SSC_SIZE_OF_MSGID;

        /* Obtain the counter */
        if (Ssc_MACT_MessageConfiguration[indexes[i]].MessageTx == TRUE)
        {
            counter = Ssc_Counter_GetAuthCounter(Ssc_MACT_MessageConfiguration[indexes[i]].MessageIndex);
        }
        else
        {
        	counter = Ssc_Counter_GetActiveCounter(Ssc_MACT_MessageConfiguration[indexes[i]].MessageIndex);
        }

        /* Write the counter */
        for (j = 0u; j < SSC_SIZE_OF_COUNTER; j++)
        {
            Data[cursor + SSC_SIZE_OF_COUNTER - 1u - j] = (uint8) counter;
            counter /= 256u; /* Let compiler optimize */
        }
        cursor += SSC_SIZE_OF_COUNTER;
    }
}


/***********************************************************************************
 * Function name : Ssc_Prv_GetDataLength_KSPS_21to50
 * Description   : This internal function get the data length in byte for Key Slot Provision State Flags_21to50
 * Parameter in  : none
 * Parameter out : Pointer to Data Length
 * Return value  : none
 ************************************************************************************/
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_21to50(uint16* DataLength)
{
#if ( (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 45u) && (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 255u))
	*DataLength = 4u;
#elif ( (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 37u) && (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 44u))
	*DataLength = 3u;
#elif ( (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 29u) && (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 36u))
	*DataLength = 2u;
#elif ( (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 21u) && (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 28u))
	*DataLength = 1u;
#else
		*DataLength = 0u;
#endif
}

/***********************************************************************************
 * Function name : Ssc_Prv_GetDataLength_KSPS_51to100
 * Description   : This internal function get the data length in byte for Key Slot Provision State Flags_51to100
 * Parameter in  : none
 * Parameter out : Pointer to Data Length
 * Return value  : none
 ************************************************************************************/
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_51to100(uint16* DataLength)
{
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 93u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 255u)
	*DataLength = 6u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 85u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 92u)
	*DataLength = 5u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 77u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 84u)
	*DataLength = 4u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 69u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 76u)
	*DataLength = 3u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 61u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 68u)
	*DataLength = 2u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 53u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 60u)
	*DataLength = 1u;
#else
	*DataLength = 0u;
#endif
}

/***********************************************************************************
 * Function name : Ssc_Prv_GetDataLength_KSPS_101to150
 * Description   : This internal function gets the data length in bytes for Key Slot Provision State Flags_101to150
 * Parameter in  : none
 * Parameter out : Pointer to Data Length
 * Return value  : none
 ************************************************************************************/
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_101to150(uint16* DataLength)
{
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 149u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 255u)
	*DataLength = 7u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 141u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 148u)
	*DataLength = 6u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 133u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 140u)
	*DataLength = 5u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 125u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 132u)
	*DataLength = 4u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 117u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 124u)
	*DataLength = 3u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 109u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 116u)
	*DataLength = 2u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 101u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 108u)
	*DataLength = 1u;
#else
	*DataLength = 0u;
#endif
}

/***********************************************************************************
 * Function name : Ssc_Prv_GetDataLength_KSPS_151to200
 * Description   : This internal function gets the data length in bytes for Key Slot Provision State Flags_151to200
 * Parameter in  : none
 * Parameter out : Pointer to Data Length
 * Return value  : none
 ************************************************************************************/
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_151to200(uint16* DataLength)
{
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 197u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 255u)
	*DataLength = 6u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 189u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 196u)
	*DataLength = 5u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 181u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 188u)
	*DataLength = 4u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 173u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 180u)
	*DataLength = 3u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 165u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 172u)
	*DataLength = 2u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 157u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 164u)
	*DataLength = 1u;
#else
	*DataLength = 0u;
#endif
}

/***********************************************************************************
 * Function name : Ssc_Prv_GetDataLength_KSPS_201to255
 * Description   : This internal function gets the data length in bytes for Key Slot Provision State Flags_201to255
 * Parameter in  : none
 * Parameter out : Pointer to Data Length
 * Return value  : none
 ************************************************************************************/
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_GetDataLength_KSPS_201to255(uint16* DataLength)
{
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 253u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 255u)
	*DataLength = 7u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 245u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 252u)
	*DataLength = 6u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 237u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 244u)
	*DataLength = 5u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 229u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 236u)
	*DataLength = 4u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 221u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 228u)
	*DataLength = 3u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 213u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 220u)
	*DataLength = 2u;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED >= 205u && SSC_NUMBER_KEYSLOTS_SUPPORTED <= 212u)
	*DataLength = 1u;
#else
	*DataLength = 0u;
#endif
}

/***********************************************************************************
 * Function name : UpdateDataSplitIndicator
 * Description   : This internal function updates the data split indicator for Key Slot
 *                 Provision State Flags.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 ************************************************************************************/
static FUNC(void,SUM_SSC_CODE) Ssc_Prv_UpdateDataSplitIndicator(void)
{
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED > 50u)
    Ssc_DataSplitDifDIDSig_21to50 = TRUE;
#endif
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED > 150u)
    Ssc_DataSplitDifDIDSig_101to150 = TRUE;
#endif
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED > 200u)
    Ssc_DataSplitDifDIDSig_151to200 = TRUE;
#endif
}

static FUNC(boolean,SUM_SSC_CODE) Ssc_KP_Check_KeySlotNumberM1_Consistency(uint8 KeySlotNumber, uint8 M1LastByte, boolean Rid272_Flag)
{
	boolean ret = FALSE;
	uint8 mappedIndex;

	static const uint8 Ssc_KeySlotNumber_M1LastByte_Mapping[10][2] = {
		    /* Valid values for last byte of M1 - from GB4007 */
			{0x41, 0x44}, /* Key Slot Number: 1, 11, 21, 31, 41 */
			{0x51, 0x55}, /* Key Slot Number: 2, 12, 22, 32, 42 */
			{0x61, 0x66}, /* Key Slot Number: 3, 13, 23, 33, 43 */
			{0x71, 0x77}, /* Key Slot Number: 4, 14, 24, 34, 44 */
			{0x81, 0x88}, /* Key Slot Number: 5, 15, 25, 35, 45 */
			{0x91, 0x99}, /* Key Slot Number: 6, 16, 26, 36, 46 */
			{0xA1, 0xAA}, /* Key Slot Number: 7, 17, 27, 37, 47 */
			{0xB1, 0xBB}, /* Key Slot Number: 8, 18, 28, 38, 48 */
			{0xC1, 0xCC}, /* Key Slot Number: 9, 19, 29, 39, 49 */
			{0xD1, 0xDD}, /* Key Slot Number: 10, 20, 30, 40, 50 */
	};

	/* Master Key is only provision-able via RID272 */
	if((Rid272_Flag == TRUE)&&(KeySlotNumber==0xffu)&&(M1LastByte==0x11u))
	{
		ret = TRUE;
	}
	else if((Rid272_Flag == TRUE)&&(KeySlotNumber==0xffu))
	{
		ret = FALSE;
	}
	else if((M1LastByte & 0xF0u) != 0u) // not allowed to provision key slot 0 (SECRET KEY)
	{
		if((KeySlotNumber%10u) == 0u){
			mappedIndex = 9u;
		}else {
			mappedIndex = (KeySlotNumber%10u) - 1u;
		}

		if((M1LastByte == Ssc_KeySlotNumber_M1LastByte_Mapping[mappedIndex][0])||
		   (M1LastByte == Ssc_KeySlotNumber_M1LastByte_Mapping[mappedIndex][1]))
		{
			ret = TRUE;
		}
	}
	else
	{
		ret = FALSE;
	}
	return ret;
}


/***********************************************************************************
 * Function name : ReadDataLength_F081_Data
 * Description   : Implementation of the ReadDataLength operation for DID 0xF081
 * Parameter in  : OpStatus - status of current diagnostic operation
 * Parameter in  : index - DID byte index
 * Parameter out : Data - buffer for passing the DID content
 * Return value  : E_OK
 ************************************************************************************/
/**
* \defgroup Runnables
* @{
* \addtogroup OperationInvokedEvent
* @{
*/
/*!
 *
 * ReadDataLength_F081_Data implementation.
 *
 * This runnable implements the ReadDataLength service for the DID 0xF081 ECU Key Configuration Data.
 * This runnable is executed through any of the C/S port generated for each separate signal of DID 0xF081 that has no fixed data length.
 * \note This Parameters are for AUTOSAR version lower than 4.2.XX
 *
 * @param[out] DataLength
 *
 * \note This parameters are for AUTOSAR version 4.2.XX or higher
 * @param [in] OpStatus
 * @param [in] DataLength
 * @return Std_ReturnType
 */
/* PRQA S 1503 3*/ /* This function will be called by OS */
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) ReadDataLength_F081_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                             P2VAR(uint16, AUTOMATIC, RTE_APPL_DATA) DataLength)
{
	/* OpStatus argument ignored in this case. Following cast to avoid compiler warning. */
	(void)OpStatus;

    // Determine DataLength based on SSC_NUMBER_KEYSLOTS_SUPPORTED
    /* PRQA S 2742 */
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 20)
    *DataLength = 6;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 50)
    *DataLength = 10;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 100)
    *DataLength = 16;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 150)
    *DataLength = 23;
#elif (SSC_NUMBER_KEYSLOTS_SUPPORTED <= 200)
    *DataLength = 29;
#else // SSC_NUMBER_KEYSLOTS_SUPPORTED <= 255
    *DataLength = 36;
#endif

    return E_OK;
}
/**
* @}
* @}
*/
/***********************************************************************************
 * Function name : Read_F081_Data_CheckRead
 * Description   : Implementation of the ConditionCheckRead operation for DID 0xF081
 * Parameter in  : OpStatus - status of current diagnostic operation
 * Parameter in  : index - DID byte index
 * Parameter out : ErrorCode - parameter for sending NRCs
 * Return value  : E_OK
 ************************************************************************************/
/* PRQA S 1532 3 */ //Here for modularity
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F081_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                 CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                                                 uint8 index)
{
/* PRQA S 3469 3 */ //Unused variables but still needed to compatible with RTE API
    SUM_PARAM_UNUSED(OpStatus);
    SUM_PARAM_UNUSED(index);
    /* No specific condition to be checked. */
    *ErrorCode = 0;
    return E_OK;
}

/***********************************************************************************
 * Function name : Read_F081_Data
 * Description   : Implementation of the ReadData operation for DID 0xF081
 * Parameter in  : OpStatus - status of current diagnostic operation
 * Parameter in  : index - DID byte index
 * Parameter out : Data - buffer for passing the DID content
 * Return value  : E_OK
 ************************************************************************************/
/* PRQA S 1532 3 */ //Here for modularity
/* PRQA S 3206 3 */ //OpStatus and index are used only when SecP integrated
FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F081_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                       CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data,
                                                       uint8 index)
{
	uint8 i;

	/* Array of function pointers */
	/* Note: If ISPKSP is set to 0x00, only the function pointers from index 0 to index 5 will be invoked.*/
	static const Read_F081_Data_Func F081_Index_table[] = {
        Read_F081_Data_Index0,
        Read_F081_Data_Index1,
        Read_F081_Data_Index2,
        Read_F081_Data_Index3,
        Read_F081_Data_Index4,
        Read_F081_Data_Index5,
#if(SSC_NUMBER_KEYSLOTS_SUPPORTED >= 21u)
        Read_F081_Data_Index6,
#endif
#if(SSC_NUMBER_KEYSLOTS_SUPPORTED >= 53u)
        Read_F081_Data_Index7,
#endif
#if(SSC_NUMBER_KEYSLOTS_SUPPORTED >= 101u)
        Read_F081_Data_Index8,
#endif
#if(SSC_NUMBER_KEYSLOTS_SUPPORTED >= 157u)
        Read_F081_Data_Index9,
#endif
#if(SSC_NUMBER_KEYSLOTS_SUPPORTED >= 205u)
        Read_F081_Data_Index10
#endif
    };

    SUM_PARAM_UNUSED(index);

    switch (OpStatus)
    {
        case DCM_INITIAL:
        case DCM_PENDING:
            /* This DID is based on GB4002/GB6001, runs all functions in F081_Index_table */

            for (i = 0u; i < (sizeof(F081_Index_table) / sizeof(F081_Index_table[0])); i++)
            {
                F081_Index_table[i](Data); // Call each function
            }
            break;
        default:
            /* Nothing to do */
            break;
    }
    return E_OK;
}
