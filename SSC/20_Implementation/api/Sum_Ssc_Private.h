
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
 * Description : Private header for global internal functions
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#ifndef SSC_PRIVATE_H
#define SSC_PRIVATE_H

/*
 ******************************************************************************
 * Includes
 ******************************************************************************
 */
#include "SUM_Common_Types.h"
#include "Rte_SUM_SSC_IVNA.h"
#include "Rte_SUM_SSC_IVNA_Type.h"
#include "Sum_Ssc_Cfg.h"
#include "Sum_Ssc.h"
#include "ComStack_Types.h"

/*
 ******************************************************************************
 * Helper Macros
 ******************************************************************************
 */
/* This macro converts the bitpos from net order to true position or vice versa. */
#define SSC_CALC_TRUE_BIT_POS(bitpos) \
    (7u - ((bitpos) % 8u) + (((bitpos) / 8u) * 8u))

/* This macro converts the bitpos into the LSB, taking into account the offset caused by the MAC+FNC */
#define SSC_CALC_LSB_WITH_NEGATIVE_OFFSET(bitpos, bitsize, offset) \
        SSC_CALC_TRUE_BIT_POS((SSC_CALC_TRUE_BIT_POS(bitpos) + (bitsize) - (offset) - 1u))

/* This macro converts the bitpos into the LSB, taking into account the offset caused by the previous burst frames*/
#define SSC_CALC_LSB_WITH_POSITIVE_OFFSET(bitpos, bitsize, offset) \
        SSC_CALC_TRUE_BIT_POS((SSC_CALC_TRUE_BIT_POS(bitpos) + (bitsize) + (offset) - 1u))

/* This macro finds the number of shifts required to get the oddsized mac into the left/right most position */
#define SSC_CALC_MAC_SHIFT_VALUE(maclen) \
        ((((maclen)+7)/8)*8 - (maclen))

/* The RTE will generate a E_PENDING for every service, instead, we want a generic one.  They
*  are all 10, so just define as 10 */
#ifndef E_PENDING
#define E_PENDING   (10u)
#endif

/* The RTE will generate a E_COMPARE_KEY_FAILED for every service, instead, we want a generic one.  They
*  are all 10, so just define as 10 */
#ifndef E_COMPARE_KEY_FAILED
#define E_COMPARE_KEY_FAILED (11u)
#endif

#define SSC_MINIMUM_KEYID (2u)

/* AR Csm 4.3 CRYPTO_E_BUSY definition */
#define SSC_CRYPTO_E_BUSY ((Std_ReturnType)2)

#ifndef E_BUSY
#define E_BUSY 0x02u
#endif
/* AR Csm 4.3 Key element index definitions */
//Cipher/AEAD
//Initialization Vector
#define SSC_CRYPTO_KE_CIPHER_IV                     5U

/* Length of M4M5 buffer returned by Csm_RbSheLoadKeySlot */
#define SSC_CSM_M4M5_LENGTH (48u)

/* Values indicate that the Encrypted Session Key written or not */
#define ENCRYPTED_SESSION_KEY_WRITTEN		(uint8)1u
#define ENCRYPTED_SESSION_KEY_NOT_WRITTEN	(uint8)0u

/*define macro for the Set and Reset value*/
#define RESET_VALUE			(uint8)0x00u
#define SET_VALUE			(uint8)0x01u
/*
 ******************************************************************************
 * TypeDefinitions and Externed Variables
 ******************************************************************************
 */

extern CONST(uint64, SSC_CONST) Ssc_LSB_BitMaskTable[65];
typedef uint32 Ssc_message_index;

#if SSC_NUM_RX_SECURED_MESSAGES
extern uint8 Ssc_RxMSG_MAC_STATUS[SSC_NUM_RX_SECURED_MESSAGES];
#endif
#if SSC_NUM_TX_SECURED_MESSAGES
extern uint8 Ssc_TxMSG_MAC_STATUS[SSC_NUM_TX_SECURED_MESSAGES];
#endif

#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON)
/*
 * Functions for Key Derivation Management
 */
FUNC(boolean, SUM_SSC_CODE) Ssc_KeyDerivationFunction(void);
FUNC(void, SUM_SSC_CODE) Ssc_EraseEncryptionKey(void);
/*
 *	Functions Encryption and Mac Generation
 */
FUNC(boolean, SUM_SSC_CODE) Ssc_SymEncrypt(uint8 retrytimes);
FUNC(boolean, SUM_SSC_CODE) Ssc_MacGenerate(uint8 RetryTimes);
/*
 *	Functions for the Encrypted Read Services
 */
FUNC(boolean, SUM_SSC_CODE) Ssc_EncryptedReadServices_GenerateKey(void);
FUNC(boolean, SUM_SSC_CODE) Ssc_EncryptedReadServices_PopulateRoutineStatusRecords(uint8 *DataOut_EcuId, uint8 *DataOut_EncryptedDataAndMAC);

#endif

FUNC(boolean, SUM_SSC_CODE) Ssc_SymKeyExtract(uint8 retrytimes, boolean* pending, const uint8_a4 * const Input_Key, uint32 KeyBufferLength);
/*
 ******************************************************************************
 * Externed Functions - For SSC Internal Use
 ******************************************************************************
 */
FUNC(void, SUM_SSC_CODE) Ssc_PackSignal(VAR(uint8, AUTOMATIC) ByteEndianess,
                                        VAR(uint16, AUTOMATIC) Bit_Pos,
                                        VAR(uint16, AUTOMATIC) Bitsize,
                                        VAR(uint32, AUTOMATIC) Src_Buf,
                                        P2VAR(uint8, AUTOMATIC, SSC_APPL_DATA) Dest_Buf);

FUNC(uint8, SUM_SSC_CODE) Ssc_UnPackSignal_uint8(VAR(uint16, AUTOMATIC) Bit_Pos,
		                                         CONSTP2CONST(uint8, AUTOMATIC, SSC_APPL_DATA) Src_Buf);

FUNC(void, SUM_SSC_CODE) Ssc_Prv_PackMsgForMAC(uint8 * dest,
                                               const uint8 * msgId,
                                               uint32 msgIdLen,
                                               uint64 counter,
                                               const uint8 * payload,
                                               uint32 payloadLen);

FUNC(uint32, SUM_SSC_CODE) Ssc_Prv_ZeroPadBuffer(uint8 *buffer, uint32 len, uint32 buffer_len, uint32 alignment);

/*
 * This must be called when a new message arrives.
 * The mac_bits and counter_bits must be simple values (no endianness issues).
 * The number of bits in each must match that configured for the message.
 */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_new_message(Ssc_message_index rx_message_index, const uint8 *mac, Ssc_FNC_Type counter_bits, const uint8 *payload);
#endif

#if (Ssc_RID_04DC_Support == STD_ON)
extern FUNC(Std_ReturnType, SUM_SSC_CODE) RID_04DC_CheckMemoryBoundaries(const uint8 *StartMemory,
																	const uint8 *EndMemory,
																	Dcm_NegativeResponseCodeType *ErrorCode);
#endif
/*
 ******************************************************************************
 * Ssc Main Functions
 ******************************************************************************
 */
extern FUNC(void, SUM_SSC_CODE) Ssc_Main(void);

/* The schedule routines are required if NVM_Writeblock MUST be called. i.e. KeyProvisioning or one hour write. */
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_RamWrite_AuthoritativeCounter(Ssc_message_index index, uint64 authCounterValue);
extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Main_NvmWrite_Counters(void);
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_GetCountersErrorStatus(Std_ReturnType * result);

extern FUNC(void, SUM_SSC_CODE) Ssc_Main_RamWrite_ActiveCounter(Ssc_message_index index, uint64 activeCounterValue);

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Main_GetNvm_EkpsFlag(void);
extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Main_NvmWrite_EkpsFlag(uint8 ekpsFlag);
#endif
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_GetEkpsFlagsErrorStatus(Std_ReturnType * result);
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_GetNvm_KspsFlags(uint8 kspsFlags[SSC_KSPS_FLAGS_BYTE_SIZE]);
extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Main_NvmWrite_KspsFlags(const uint8 kspsFlags[SSC_KSPS_FLAGS_BYTE_SIZE]);
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_GetKspsFlagsErrorStatus(Std_ReturnType * result);
extern FUNC (boolean, SUM_SSC_CODE) Ssc_Main_GetNvm_InitialReflashFlag(void);
extern FUNC (void, SUM_SSC_CODE) Ssc_main_set_nvm_InitialReflashFlag(uint8 initialflag);
extern FUNC (void, SUM_SSC_CODE) Ssc_main_set_nvm_InitialSecurityLevelFlag(uint8 securitylevel);
extern FUNC (uint8, SUM_SSC_CODE) Ssc_Main_GetNvm_InitialSecurityAccessLevelPassed(void);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_main_check_Rx_calibration_bypass(Ssc_message_index rx_message_index);
extern FUNC(void, SUM_SSC_CODE) Ssc_Internal_ErrorHook(uint32 code, uint32 data);


#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
/* The following functions will return TRUE when the related KeyProvisioning operation is ongoing. */
extern FUNC(boolean, SUM_SSC_CODE) Ssc_KeyProvisioning_IsActive(void);
#endif
extern FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_DiagSession_Status(uint8 diagsession);
extern FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_PowerMode_Status(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_SBAT_Get_SBI_MAC_Flag(void);
extern FUNC(void, SUM_SSC_CODE) Ssc_SBAT_Reset_SBI_MAC_Flag(boolean Init_SBI_MAC_Flag);

extern FUNC(void, SUM_SSC_CODE) Ssc_Main_NotifyOverrideVerificationSts(void);
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Convert_SECP_Errors(uint8 BswM_Error);

extern FUNC(void, SUM_SSC_CODE) Ssc_Tx_MsgProc_Init(void);
extern FUNC(void, SUM_SSC_CODE) Ssc_Tx_MsgProc_set_counter_pending_flag(Ssc_message_index index);

extern FUNC(uint8, SUM_SSC_CODE) Ssc_GetSECP_Error(void);
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
extern FUNC(boolean,SUM_SSC_CODE) Ssc_CheckPNsDTCAllowed(Ssc_message_index index);
#endif
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Get_Ivmas(void);

extern FUNC(void, SUM_SSC_CODE) Ssc_Set_Ivmas(boolean set_Ivmas);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_check_IVMAS_init(void);
extern FUNC(boolean, SUM_SSC_CODE) check_second_condition_Ivmas(void);
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_GetInitialReflashFlagErrorStatus(Std_ReturnType * result);

extern FUNC(void, SUM_SSC_CODE) Ssc_update_verification_status(Ssc_message_index rx_message_index, SecOC_VerificationResultType verification_status);
extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetRxFreshness(Ssc_message_index i,
                                               const SecOC_FreshnessArrayType *truncatedFreshnessValue,
                                               uint32 truncatedFreshnessValueLength,
                                               uint16 authVerifyAttempts,
                                               SecOC_FreshnessArrayType *freshnessValue,
                                               uint32 *freshnessValueLength);


extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetTxFreshness(Ssc_message_index i,
                                               SecOC_FreshnessArrayType *freshnessValue,
                                               uint32 *freshnessValueLength);

extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetTxFreshnessTruncData(Ssc_message_index i,
                                                                      SecOC_FreshnessArrayType *FreshnessValue,
                                                                      SecOC_FreshnessArrayType *truncatedFreshnessValue,
                                                                      uint32 *truncatedFreshnessValueLength);


extern FUNC(void, SUM_SSC_CODE) Ssc_FVM_Init(void);
extern FUNC(void, SUM_SSC_CODE) Ssc_SecOCSetDefaultAuthInfo(void);
/* Phase enumeration for Bulk SHE Finalize lifecycle */
typedef enum {
    BULKSHE_FINALIZE_PHASE_UPDATE_SYSTEM_IMAGE = 0,   /* Update system image */
    BULKSHE_FINALIZE_PHASE_POLL_STATUS,               /* Poll status */
    BULKSHE_FINALIZE_PHASE_DISABLE_BULK_LOAD          /* Disable bulk load */
} Ssc_FinalizeBulkSHE_StateType;

extern FUNC(boolean, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_IsRunning(void);
extern FUNC(void, SUM_SSC_CODE) Ssc_HSM_MonitorTimer_Increment(uint16 incrementMs);
/*
 ******************************************************************************
 * User Defined Identifiers
 ******************************************************************************
 */

/*
 ******************************************************************************
 * CSM Related Functions and typedefs
 ******************************************************************************
 */

#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON) || ((SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)&&(SSC_NUM_OF_MACT_ENTRIES > 0))
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_KeyElementManagement(uint32 keyElementId,
                                                                const uint8* keyPtr,
                                                                uint32 keyLength);
#endif

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_Encrypt(const uint8* dataBuffer,
                                                   uint32 dataLength,
                                                   uint8 *const result,
                                                   uint32 *const resultLength,
                                                   uint8 retrytimes);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_Decrypt(const uint8* dataBuffer, /* Csm_DecryptDataType_{Crypto} */
                                            uint32 dataLength,
											uint8* const resultBuffer, /* Csm_DecryptResultType_{Crypto} */
                                            uint32 * const resultLength,
                                            uint8 retrytimes);


extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheLoadKeySlot(const uint8_a4* keyBuffer,
                                                            uint32 keyBufferLength,
                                                            uint8_a4* const resultBuffer,
                                                            uint32* const resultLength,
                                                            uint8 retryTimes);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheLoadKeySlotRamKey(const uint8_a4* keyBuffer,
                                                            uint32 keyBufferLength,
                                                            uint8 retryTimes);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheLoadPlainKey(const uint8_a4* keyBuffer,
                                                             uint32 keyBufferLength,
                                                             uint8 retryTimes);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheExportRamKey(uint8_a4* const resultBuffer,
                                                             uint32* const resultLength,
                                                             uint8 retryTimes);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RandomGenerate(uint8* const resultBuffer,
                                                          uint32* const resultLength,
                                                          uint8 retryTimes);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_MacGenerate(const uint8_a4* buff,
                                                       uint32 length,
                                                       uint8 KeyID,
                                                       Ssc_message_index index,
                                                       uint8_a4* macbuff,
                                                       uint32* resultlength,
                                                       uint8 retrytimes);

extern FUNC(uint8, SUM_SSC_CODE) Ssc_Csm_MacVerify(const uint8_a4* buff,
                                                     uint32 length,
                                                     uint8 KeyID,
                                                     Ssc_message_index index,
                                                     const uint8_a4* macbuff,
                                                     uint32 resultlength,
                                                     uint8 retrytimes);

/*
 ******************************************************************************
 * Key Provision Related Functions
 ******************************************************************************
 */
#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
extern FUNC(void, SUM_SSC_CODE) Ssc_KP_Init(void);
#endif
extern FUNC(void, SUM_SSC_CODE) Ssc_KP_TimerIncrement(uint32 increment);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F081_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                              CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data,
                                                              uint8 index);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_F081_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                        CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode,
                                                                        uint8 index);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) KP_Read_F084_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                 CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);

extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0C6_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                          CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0C6_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
extern FUNC(uint16, SUM_SSC_IVNA_CODE) Ssc_KP_MACT_Select_Enabled_Entries(uint16 *indexes, uint16 indexes_len);

#if (SSC_NUM_OF_MACT_ENTRIES > 0)
extern FUNC(boolean, SUM_SSC_IVNA_CODE) Ssc_Key_Slot_Numbers_Validity(void);
#endif

/*
 ******************************************************************************
 * ECU Unlock Related Functions
 ******************************************************************************
 */
#if (SSC_ECUID_FROM_NVM != STD_OFF)
extern FUNC(const uint8*, SUM_SSC_CODE) Ssc_Main_GetNvm_ECUID(void);
#endif
extern FUNC(void, SUM_SSC_CODE) Ssc_EcuUnlock_Init(void);
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Get_RMEC_Value(void);

/*
 ******************************************************************************
 * Counter Sync Management Functions.
 ******************************************************************************
 */
extern FUNC(void, SUM_SSC_CODE) Ssc_PCSM_Protected_Message_Processed(Ssc_message_index index);

#if ((SSC_PN_ACTIVE_COUNTER_RESYNC == STD_ON) && (SSC_NUM_RX_SECURED_MESSAGES > 0))
extern FUNC(void, SUM_SSC_CODE) Ssc_RxCounter_Resync_Init(void);
extern FUNC(void, SUM_SSC_CODE) Ssc_RxCounter_Resync_Process(void);
#endif

/*
 ******************************************************************************
 * APSRKP Functions and typedefs.
 ******************************************************************************
 */
FUNC(uint8*, SUM_SSC_CODE) Ssc_Get_APSRKP_ECU_ID_Extension(void);

FUNC(uint8, SUM_SSC_CODE) Ssc_Get_APSRKP_Region(void);


extern FUNC(boolean, SUM_SSC_CODE) Ssc_Get_APSRKPC_flag(void);
extern FUNC(uint8*, SUM_SSC_CODE) Ssc_Get_APSRKP_KP_Key_M1M3(void);

extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Initialize_APSRKP_Info(void);

extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Update_SSFM_KPKeysProvisioned_flag(void);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Main_Get_APSRKP_CysInfoBlock_valid(void);

extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0B1_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                 CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0B1_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                 CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0B2_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
        														 CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0B2_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
        														 CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0B3_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                       CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) APSRKP_Read_E0B3_HashRootPublicKey_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                    CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) APSRKP_Read_E0B3_MessageAuthenticationCode_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                                     CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data);

extern FUNC(void, SUM_SSC_CODE) Ssc_TestEnableCriteria_DTC_U198C_8A(void);

extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Get_Vehicle_APSRKP_Region(uint8* vehregion);

extern FUNC(void, SUM_SSC_CODE) Ssc_ReadSBI_BO_Count(const uint32 errorCode);

extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0B4_Data(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                 CONSTP2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) Data, uint8 index);
extern FUNC(Std_ReturnType, SUM_SSC_IVNA_CODE) Read_0xE0B4_Data_CheckRead(VAR(Dcm_OpStatusType, AUTOMATIC) OpStatus,
                                                                 CONSTP2VAR(Dcm_NegativeResponseCodeType, AUTOMATIC, RTE_APPL_DATA) ErrorCode);
extern FUNC(const uint8*, SUM_SSC_CODE) Ssc_GetRootPublicKeyHash(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_GetGHSMStatus(void);

extern FUNC(void, SUM_SSC_CODE) Ssc_SetGHSMStatus(boolean GHSM_Status);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_GetGHSMCheckFinish(void);

extern FUNC(void, SUM_SSC_CODE) Ssc_SetGHSMCheckFinish(boolean isGHSMCheckFinish);

extern FUNC(void, SUM_SSC_CODE) Ssc_VerifyGHSMStatus(void);

extern FUNC(void, SUM_SSC_CODE) Ssc_GetInitializeHWIO_SP_Status(void);
#endif
