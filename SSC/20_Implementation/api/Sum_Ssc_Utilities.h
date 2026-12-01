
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
 * Description : Module header for public module functions
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */
#ifndef SUM_SSC_UTILITIES_H
#define SUM_SSC_UTILITIES_H
/*
 ***************************************************************************************************
 * Includes
 ***************************************************************************************************
 */

#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Counters.h"
#include "ComStack_Cfg.h"

/******************************************************************************
 * Function name : Ssc_NvmWriteBlock
 * Description   : This function handles the request for storing into NVM the
 *                 RAM block value of the given NvM block.
 * Parameter in  : blockNvmConfig - struct with all configuration items of the
 *                 NVM block.
 * Parameter in  : errorCode - error code to be passed to the internal Error
 *                 Hook in case any error occurs.
 * Parameter out : lastRequestResult - result of the NVM write request:
 *                 E_PENDING if the NvM_WriteBlock request is accepted,
 *                 E_OK/E_NOT_OK otherwise
 * Return value  : none
 *****************************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_NvmWriteBlock(const Ssc_GenericNvmAccessType * blockNvmConfig,
                                                       const uint32 errorCode,
                                                       Std_ReturnType * lastRequestResult);


/******************************************************************************
 * Function name : Ssc_NvmGetErrorStatus
 * Description   : This function checks the status of the last write request of
 *                 the given NVM block.
 * Parameter in  : blockNvmConfig - struct with all configuration items of the
 *                 NVM block.
 * Parameter in  : errorCode - error code to be passed to the internal Error
 *                 Hook in case any error occurs.
 * Parameter out : lastRequestResult - result of the NVM write request:
 *                 E_PENDING if it's still pending, E_NOT_OK if failed,
 *                 E_OK if completed successfully.
 * Return value  : none
 *****************************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_NvmGetErrorStatus(const Ssc_GenericNvmAccessType * blockNvmConfig,
                                                           const uint32 errorCode,
                                                           Std_ReturnType * lastRequestResult);

#if (Ssc_RID_04DB_Support == STD_ON || Ssc_RID_04DC_Support == STD_ON)

typedef enum SSC_RID_4DB_4DC_RidStepType {
	SSC_RID_4DB_4DC_PlainTextGeneration = 0x00,
	SSC_RID_4DB_4DC_GenerateKey,
	SSC_RID_4DB_4DC_ExtractKey,
	SSC_RID_4DB_4DC_Encryption,
	SSC_RID_4DB_4DC_MAC_Gen,
	SSC_RID_4DB_4DC_RoutineOk,
	SSC_RID_4DB_4DC_Error = 0xFFu
}SSC_RID_4DB_4DC_RidStep;

extern FUNC(void, SUM_SSC_CODE) Sum_Ssc_ClearBuffer(uint8 *buffer, uint32 size);
#endif

#if Ssc_RID_04DB_Support == STD_ON
extern FUNC(boolean, SUM_SSC_CODE) Ssc_RID04DB_CheckDIDList(uint8 number_of_dids, const uint8 * list_of_did, uint16 dids[], uint16 maxSizeAllowed);
extern FUNC(SSC_RID_4DB_4DC_RidStep, SUM_SSC_CODE) generateRID_04DB_PlainText(uint8 * const buffer,
	     const uint16 dids[],
		 uint8 number_of_dids,
		 uint32 * length_of_data_in_bytes,
		 uint8 *current_did,
		 Std_ReturnType *retVal,
		 Dcm_NegativeResponseCodeType *errorCode);
extern FUNC(void, SUM_SSC_CODE) Ssc_RID04DB_PlainText_Reset(void);
#endif
#if Ssc_RID_04DC_Support == STD_ON
extern FUNC(void, SUM_SSC_CODE) GenerateRID_04DC_PlainText(uint8 * buffer,
											     const uint8 * Memorystart,
												 const uint16  MemorySize,
												 uint32* const length_of_data_in_bytes);


extern FUNC(uint32, SUM_SSC_CODE) Ssc_ConvertPointerBigEndianToCurrentEndianness(const uint8* input);
#endif

extern FUNC(uint64, SUM_SSC_CODE)Ssc_Convert_CounterSync_Buffer_to_U64(const uint8 * ptr);

/**
 * @brief define enumerate for tracking the common current state
 *        for cyber operations
 */
typedef enum SSC_CyberService_StepType {
	SSC_Service_GenerateKey = 0x00,
	SSC_Service_ExtractKey,
	SSC_Service_MAC_Gen,
}SSC_CyberService_Step;

typedef enum SSC_Diagnostic_RequestType {
	Ssc_DID_0BE3,
	Ssc_RID_0614
}SSC_Diagnostic_Request;


/**
 * @brief define enumerate for selecting routine or diagnostic request
 */

typedef enum SSC_RID_0613_StepType {
	SSC_RID_0613_ECUID_Verification,
	SSC_RID_0613_Host_MAC_Authentication,
	SSC_RID_0613_RPuK_NvMUpdate,
}SSC_RID_0613_AllSteps;

typedef enum SSC_RID_0613_HostMACVerify_StepType {
	SSC_RID_0613_GenerateMAC_UseUnlockKey,
	SSC_RID_0613_LoadMAC_ToRAMKey,
	SSC_RID_0613_GenerateAndVerify_HostMAC,
}SSC_RID_0613_HostMACVerifyStep;


/* Define RID_0614 internal Finite State Machine Steps */
typedef enum RID_0614_StepsType{
	RID_0614_CryptoOp       = 0x00,
	RID_0614_VerificationAndUpdate   = 0x01u,
	RID_0614_MemCheck    = 0x02u
}RID_0614_Steps;

/* Define RID_0614 Routine response codes */
/* [$Satisfies $SDD_SSC 520] */
typedef enum RID_0614_ResponseStatusType{
	BOSC_UPDATE    = 0x00,
	BOSC_OBSOLATE  = 0x01u,
	BOSC_VER_FAIL  = 0x02u,
	BOSC_MEM_FAIL  = 0x13u,
	BOSC_UNDEF_ERR = 0xFE
}RID_0614_ResponseStatus;

typedef enum SSC_SecurityAccess_StepType {
	SSC_SA_GenerateSessionKey,
	SSC_SA_LoadKey,
	SSC_SA_CompareKey,
	SSC_SA_WriteAdditionalAuthFlag,
}SSC_SecurityAccess_Steps;

/* PRQA S 3205 3 */ /* Defined for future use */
/** Define memory block position for SBATv2 flags */
typedef enum APSRKP_SBATv2FlagEnumType{
	Ssc_AdditionalAuthFlag_pos = 0x00,
	Ssc_BOSecCounterValidFlag_pos
}APSRKP_SBATv2FlagEnum;
/******************************************************************************
 * Function name : Ssc_CopyRAMBuffer
 * Description   : This function is used to copy data from source RAM buffer to destination RAM buffer.
 * Parameter in  : length - length of RAM buffer
 * Parameter in  : DestBuff - pointer to destination buffer
 * Parameter in  : SrcBuff - pointer to source buffer
 * Parameter in  : isSecuredRAM - is the RAM buffer located in secured RAM area.
 * Return value  : None
 *****************************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_CopyRAMBuffer(uint16 length, uint8 * DestBuff, const uint8 * SrcBuff, boolean isSecuredRAM);

/******************************************************************************
 * Function name : Ssc_SetRAMBufferByConstant
 * Description   : This function is used to assign the same value for all elements of a RAM buffer.
 * Parameter in  : length - length of RAM buffer
 * Parameter in  : DestBuff - pointer to destination buffer
 * Parameter in  : Value - value will be assigned to all elements.
 * Parameter in  : isSecuredRAM - is the RAM buffer located in secured RAM area.
 * Return value  : None
 *****************************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_SetRAMBufferByConstant(uint8 length, uint8 * DestBuff, uint8 Value, boolean isSecuredRAM);

/******************************************************************************
 * Function name : Ssc_Find_SecOC_FVId
 * Description   : This function compares SecOC_FreshnessValueId with the SecOC_FreshnessValueIds configured for Tx and Rx.
 * Parameter in  : SecOC_FreshnessValueId - FreshnessValueId to compare.
 * Parameter in  : isRx - TRUE if SecOC_FreshnessValueId refers to an Rx message, FALSE if it refers to a Tx message.
 * Return value  : boolean - TRUE if SecOC_FreshnessValueId has been found, FALSE otherwise.
 *****************************************************************************/
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Find_SecOC_FVId(const uint8* SecOC_FreshnessValueId, boolean isRx, uint32* MsgIndex);

/******************************************************************************
 * Function name : Ssc_FVId_nonSOMEIP_Compare
 * Description   : This function compares SecOC_FreshnessValueId with the SecOC_FreshnessValueIds configured for Tx and Rx in case non-SOMEIP traffic.
 * Parameter in  : isRx - TRUE if SecOC_FreshnessValueId refers to an Rx message, FALSE if it refers to a Tx message.
 * Parameter in  : SecOC_FreshnessValueId - FreshnessValueId to compare.
 * Parameter inout  : MsgIndex - Out the index of matched message.
 * Return value  : boolean - TRUE if SecOC_FreshnessValueId has been found, FALSE otherwise.
 *****************************************************************************/
extern FUNC(boolean, SUM_SSC_CODE) Ssc_FVId_nonSOMEIP_Compare (boolean isRx, const uint8* SecOC_FreshnessValueId, uint32* MsgIndex);

/******************************************************************************
 * Function name : Ssc_FVId_SOMEIP_Compare
 * Description   : This function compares SecOC_FreshnessValueId with the SecOC_FreshnessValueIds configured for Tx and Rx in case SOMEIP traffic.
 * Parameter in  : isRx - TRUE if SecOC_FreshnessValueId refers to an Rx message, FALSE if it refers to a Tx message.
 * Parameter in  : SecOC_FreshnessValueId - FreshnessValueId to compare.
 * Parameter inout  : MsgIndex - Out the index of matched message.
 * Return value  : boolean - TRUE if SecOC_FreshnessValueId has been found, FALSE otherwise.
 *****************************************************************************/
extern FUNC(boolean, SUM_SSC_CODE) Ssc_FVId_SOMEIP_Compare (boolean isRx, const uint8* SecOC_FreshnessValueId, uint32* MsgIndex);

/******************************************************************************
 * Function name : Ssc_Parse_Uint64ToUint8
 * Description   : This function converts the integer uint64 to 5-Byte Big Endian array for internal processing.
 * Parameter in  : Val_Input - Input value in uint64 format taken from SecOC configuration.
 * Parameter out : Val_Output - Output values in 5-Byte Big Endian format.
 * Return value  : void
 *****************************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_Parse_Uint64ToUint8(uint64 Input_u64, uint8* Output_u8);

/**********************************************************************
* Helper functions for SBAT NvM read/write with endianness control.
* These functions ensure consistent serialization of uint16, uint32, and uint64
* values to/from NvM RAM blocks, independent of ECU endianness.
*
* Parameters:
*   ramblock - Pointer to the RAM block buffer for NvM storage.
*   value    - Value to write (for set functions).
*
* Returns:
*   For get functions: the deserialized value from the RAM block.
*
* Usage:
*   Use these functions for all SBAT uintX NvM accesses.
**********************************************************************/
/**********************************************************************
* Writes a uint16 value to NvM RAM block in configured endianness.
**********************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_sbat_set_16bit_ramblock(uint8 *ramblock, uint16 value, const boolean isExpectedInBigEndn);
/**********************************************************************
* Reads a uint16 value from NvM RAM block in configured endianness.
**********************************************************************/
extern FUNC(uint16, SUM_SSC_CODE)Ssc_sbat_get_16bit_ramblock(const uint8 *ramblock, const boolean isExpectedInBigEndn);
/**********************************************************************
* Writes a uint32 value to NvM RAM block in configured endianness.
**********************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_sbat_set_32bit_ramblock(uint8 *ramblock, uint32 value, const boolean isExpectedInBigEndn);
/**********************************************************************
* Reads a uint32 value from NvM RAM block in configured endianness.
**********************************************************************/
extern FUNC(uint32, SUM_SSC_CODE)Ssc_sbat_get_32bit_ramblock(const uint8 *ramblock, const boolean isExpectedInBigEndn);
/**********************************************************************
* Writes a uint64 value to NvM RAM block in configured endianness.
**********************************************************************/
extern FUNC(void, SUM_SSC_CODE) Ssc_sbat_set_64bit_ramblock(uint8 *ramblock, uint64 value, const boolean isExpectedInBigEndn);
/**********************************************************************
* Reads a uint64 value from NvM RAM block in configured endianness.
**********************************************************************/
extern FUNC(uint64, SUM_SSC_CODE) Ssc_sbat_get_64bit_ramblock(const uint8 *ramblock, const boolean isExpectedInBigEndn);


/********************************** END OF FILE ******************************************************/
#endif // SUM_SSC_UTILITIES_H
