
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
 * Description : Header for SBAT Validation
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#ifndef SSC_SBAT_VALIDATION_H
#define SSC_SBAT_VALIDATION_H

#include "Sum_Ssc_Utilities.h"
#include "Sum_Ssc_Dcm_Cfg.h"
#include "Sum_Ssc_Cfg.h"
#include "Crypto_GeneralDefines.h"

typedef enum SSC_SBAT_Validation_StateType {

	/* Steps Init and RegioInfo are before SBAT validation */
	SSC_PreSBATValidation_RegionInfo = 0x00,
	SSC_SBAT_Validation_Init,
	SSC_SBAT_Validation_GetSignerInfo,
	SSC_SBAT_Validation_ValidateSignature,
	SSC_SBAT_Validation_Done
} SSC_SBAT_Validation_StateType;
/**
 * @brief SBAT write state machine enumeration
 * @details Defines the states for SBAT write operation state machine
 */
typedef enum {
    SSC_SBAT_WRITE_SBAT_DID,
    SSC_SBAT_WRITE_NEW_SBAT_FLAG,/*Just use for SBAT V2*/
	 SSC_SBAT_WRITE_ERROR,
    SSC_SBAT_WRITE_COMPLETED
} SSC_SBAT_WriteState_t;

typedef struct {
  SSC_SBAT_WriteState_t currentState;
  uint8 sbatDIDWriteFailCount;
  boolean isSbatDIDWritesuccessful;
  uint8 newSBATFlagWriteFailCount;
  boolean isNewSbatFlagWriteSuccessful;
} SSC_SBAT_WriteContext_t;
typedef struct {
    uint8 *requestResult;        // Pointer to an unsigned integer
    void (*writeBlock)(void);      // Function pointer
} SSC_SBAT_WriteNvm;

#define Ssc_SBAT_DataType_StartByte                         0u
#define Ssc_SBAT_ModuleID_StartByte                         2u
#define Ssc_SBAT_EcuName_StartByte                          4u
#define Ssc_SBAT_EcuID_StartByte                            12u
#define Ssc_SBAT_EcuIDExt_StartByte                         28u
#define Ssc_SBAT_CreationCount_StartByte                    44u
#define Ssc_SBAT_ExpirationCount_StartByte                  48u
#define Ssc_SBAT_AppNBID_StartByte                          52u
#define Ssc_SBAT_HSMNBID_StartByte                          54u
#define Ssc_SBAT_BCID_StartByte                             56u
#define Ssc_SBAT_SecControl_StartByte                       58u
#define Ssc_SBAT_UnlockLevel_StartByte                      60u
#define Ssc_SBAT_ModuleIDEnabled_StartByte                  62u
#define Ssc_SBAT_UseOption_StartByte                        68u
#define Ssc_SBAT_EraseIgnitionCount_StartByte               70u
#define Ssc_SBAT_SignerInfo_StartByte                       104u
#define Ssc_SBAT_Signature_StartByte                        642u
#define Ssc_SBAT_DSA_StartByte                  17u
#define Ssc_SBAT_KeyNBID_StartByte              24u
#define Ssc_SBAT_RootSignature_StartByte        310u
#define Ssc_SBAT_MAC_StartByte                              898u

#define Ssc_SBAT_MAC_Data_Part_1_StartByte                  Ssc_SBAT_ModuleID_StartByte
#define Ssc_SBAT_MAC_Data_Part_2_StartByte                  Ssc_SBAT_SignerInfo_StartByte


#define Ssc_SBAT_SubjectName_Length                         16u
#define Ssc_SBAT_DataType_Length                            2u
#define Ssc_SBAT_ModuleID_Length                            2u
#define Ssc_SBAT_EcuName_Length                             8u
#define Ssc_SBAT_EcuID_Length                               16u
#define Ssc_SBAT_EcuIDExt_Length                            16u
#define Ssc_SBAT_CreationCount_Length                       4u
#define Ssc_SBAT_ExpirationCount_Length                     4u
#define Ssc_SBAT_AppNBID_Length                             2u
#define Ssc_SBAT_HSMNBID_Length                             2u
#define Ssc_SBAT_BCID_Length                                2u
#define Ssc_SBAT_SecControl_Length                          2u
#define Ssc_SBAT_UnlockLevel_Length                         2u
#define Ssc_SBAT_ModuleIDEnabled_Length                     6u
#define Ssc_SBAT_UseOption_Length                           2u
#define Ssc_SBAT_EraseIgnitionCount_Length                  2u
#define Ssc_SBAT_SignerInfo_Length                          538u
#define Ssc_SBAT_Signature_Length                           256u
#define Ssc_SBAT_SubjectName_Length          16u
#define Ssc_SBAT_KeyNBID_Length              2u
#define Ssc_SBAT_SignerInfo_Validate_Length  282u
#define Ssc_SBAT_Signature_Length_WithoutPadding            64u
#define Ssc_SBAT_MAC_Length                                 32u

#define Ssc_SBAT_MAC_Data_Part_1_Length                 	(Ssc_SBAT_ModuleID_Length + Ssc_SBAT_EcuName_Length + Ssc_SBAT_EcuID_Length + Ssc_SBAT_EcuIDExt_Length +\
															Ssc_SBAT_CreationCount_Length + Ssc_SBAT_ExpirationCount_Length + Ssc_SBAT_AppNBID_Length + Ssc_SBAT_HSMNBID_Length+\
															Ssc_SBAT_BCID_Length + Ssc_SBAT_SecControl_Length + Ssc_SBAT_UnlockLevel_Length + Ssc_SBAT_ModuleIDEnabled_Length +\
															Ssc_SBAT_UseOption_Length + Ssc_SBAT_EraseIgnitionCount_Length)
#define Ssc_SBAT_MAC_Data_Part_2_Length                  	(Ssc_SBAT_SignerInfo_Length + Ssc_SBAT_Signature_Length)

#define Ssc_SBAT_Length 930u
#define Ssc_SBAT_PublicKey_StartByte                    Ssc_SBAT_SignerInfo_StartByte + 26u
#define Ssc_SBAT_PayloadToCheck_StartByte               Ssc_SBAT_ModuleID_StartByte
#define Ssc_SBAT_PayloadToCheck_Length                  Ssc_SBAT_Signature_StartByte - Ssc_SBAT_DataType_Length
#define Ssc_SBAT_KeyElementId                           CRYPTO_KE_SIGNATURE_KEY
#define SSC_SBAT_V2_BOOTLOADER_PART_AB							(128U)
#define SSC_SBAT_V2_VERIF_COMPLETED								(255U)
#define SSC_SBAT_V2_VERIF_BOOL_TRUE								(1U)
#define SSC_SBAT_V2_VERIF_BOOL_FALSE							(0U)

#define SSC_SBAT_V2_SECVER_BIS_000A								(0U)
#define SSC_SBAT_V2_SECVER_BIS_000B								(1U)
#define SSC_SBAT_V2_SECVER_BIS_000C								(2U)
#define SSC_SBAT_V2_SECVER_BIS_000D								(3U)
#define SSC_SBAT_V2_SECVER_BIS_000E								(4U)

#define SSC_SBAT_V2_STORED_VAR                                	 (3u)

#define SSC_SBAT_DSA_RSA2048_PKCS                                (0u)
#define SSC_SBAT_DSA_EDSA25519                                	 (3u)

#define SSC_SBAT_DCM_ASYNCH
#define SSC_SBAT_DCM_CONDITIONCHECK_USED
/**
 * @brief Maximum retry attempts for SBAT write operations
 */
#define SSC_SBAT_MAX_WRITE_RETRIES    3u

typedef struct{
 uint16 pgrmgStatus;
 uint8 cmdState;
} Ssc_ecy_hsm_GhsmCdd_PgrmgStatusType;

 typedef struct {
 uint16 sbatStatus;
 uint8  cmdState;
} Ssc_ecy_hsm_GhsmCdd_SbatStatusType;
typedef struct {
/* EOB5 info */
	uint32 SBAT_CreateCount_u32;
	uint32 SBAT_ExpirationCount_u32;
	uint8 Option_OneTime_u8;
	uint8 Option_EqMEC_u8;
	uint8 Option_LgrMEC_u8;
	uint16 SBAT_Erase_IgnitionCount_u16;
/* BootLoader Info - NvM shared data */
	boolean SBI_NewSBAT_b;
	uint32 SBI_StoreCount_u32;
	uint32 SBI_BoCount_u32;
	boolean BOSecCounterValidFlag_b;
	uint16 SBI_Ignition_Count_u16;
/* Rte info */
	uint8 MEC_u8;
	Std_ReturnType rtn_mec_en;
} Ssc_SBAT_V2_DataType;

typedef enum {
	SBAT_NO_ERROR = 0,                // No error occurred
	SBAT_CONDITION_CHECK_FAILED,      // A condition check has failed
	SBAT_VALID,                       // The status is valid
	SBAT_INVALID                      // The status is invalid
} Ssc_SBAT_V2_StatusType;
typedef uint8 (*Ssc_SBATv2_ver_stp)(const Ssc_SBAT_V2_DataType *);

extern const Ssc_GenericNvmAccessType SSC_NVM_SBIIgnitionCount_Block_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_SBIStoreCount_Block_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_SBINewSBAT_Block_FP;
extern const Ssc_GenericNvmAccessType ssc_NVM_SBIBO_Counter_Block_FP;
extern void SSC_ValidationProcess(void);
extern void Ssc_SBAT_Reset_SBI_MAC_Flag(boolean Init_SBI_MAC_Flag);
extern boolean Ssc_SBAT_Get_SBI_MAC_Flag(void);
extern void Ssc_SBAT_Reset_SBI_Unlock_Flag(boolean Init_SBI_Unlock_Flag);
extern boolean Ssc_SBAT_Get_SBI_Unlock_Flag(void);
extern boolean Ssc_SBAT_Get_Validation_InProgress(void);
extern boolean Ssc_SBAT_Is_Status_Valid(void);
extern void SSC_Populate_SBAT_Image_Buffer_at_Init(void);
extern boolean Ssc_GetSBATValidationTriggered(void);
extern void Ssc_SetSBATValidationTriggered(boolean status);
boolean Ssc_SBAT_Get_SBI_Service_Unlock_Flag(void);
boolean Ssc_SBAT_Get_SBI_Plant_Unlock_Flag(void);
boolean Ssc_SBAT_Get_SBI_OTA_Unlock_Flag(void);
boolean Ssc_SBAT_Get_SBI_Eng_Unlock_Flag(void);
boolean Ssc_SBAT_Get_SBI_RemDiag_Unlock_Flag(void);
boolean Ssc_SBAT_Get_SBI_Supplier_Unlock_Flag(void);
#endif /* SSC_SBAT_VALIDATION_H  */
