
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
 * Description : Utilities function for SSC
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
*/
/*
 ***************************************************************************************************
 * Includes
 ***************************************************************************************************
 */
#include "Sum_Ssc_Utilities.h"

/*
 ***************************************************************************************************
 * Global variables
 ***************************************************************************************************
 */
/* File-scope statics shared between generateRID_04DB_PlainText and readDID_data */
static boolean s_RID04DB_in_progress = FALSE;
static uint16  s_RID04DB_current_signal = 0x0000u;

/*
 ***************************************************************************************************
 * Static Functions Declaration
 ***************************************************************************************************
 */
#if Ssc_RID_04DB_Support == STD_ON
static FUNC(uint32, SUM_SSC_CODE) getDID_dataSize(uint16 did);
static FUNC(Std_ReturnType, SUM_SSC_CODE) readDID_data(uint16 did, uint8 * const buffer, uint32 * current_position_in_bytes_resp_buffer);
static FUNC(void, SUM_SSC_CODE) init_DidIndexArray(uint16 *dids, uint8 number_of_dids);
#endif

#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON)
static FUNC(void, SUM_SSC_CODE) paddRID_04DB_PlainText(uint8 * buffer, uint32 * current_position_in_bytes_resp_buffer);
#endif

/******************************************************************************
 * Function name : Ssc_Convert_CounterSync_Buffer_to_U64
 * Description   : Converts from a Big Endian array of 8 bytes to uint64
 * Parameter in  : ptr -  Big Endian array of 8 byte
 * Parameter out : none
 * Return value  : the computed uint64.
 *****************************************************************************/
/* PRQA S 1532 3 */ /*This is called by another function */
/* PRQA S 1503 3 */ /*This is called by another function */
FUNC(uint64, SUM_SSC_CODE)Ssc_Convert_CounterSync_Buffer_to_U64(const uint8 * ptr){
	uint8 i;
	uint64 local_counter = 0;

	for(i = 0u; i < 8u; i++){
		local_counter += ((uint64)(ptr[7u - i]) << (8u * i));
	}

  return local_counter;
}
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
FUNC(void, SUM_SSC_CODE) Ssc_NvmGetErrorStatus(const Ssc_GenericNvmAccessType * blockNvmConfig,
                                                           const uint32 errorCode,
                                                           Std_ReturnType * lastRequestResult)
{
    NvM_RequestResultType nvmRequestResult = 0x00;

    if (E_PENDING == *lastRequestResult)
    {
        /* Check last request result. */
        if (RTE_E_OK != blockNvmConfig->Ssc_RteCallNvmGetErrorStatus_fp(&nvmRequestResult))
        {
            /* An error occurred. No reasons to retry, so cancel the request and notify user app. */
            *lastRequestResult = E_NOT_OK;
            Ssc_Internal_ErrorHook(errorCode, 0U);
        }
        else
        {
            if (NVM_REQ_OK == nvmRequestResult)
            {
                /* Last request finished successfully. Save request result.*/
                *lastRequestResult = E_OK;
            }
            else if (NVM_REQ_PENDING == nvmRequestResult)
            {
                /* A request is currently pending. Retry on next cycle. */
            }
            else
            {
                /* Last request finished unsuccessfully or other error occurred.
                 * Save request result and notify user app. */
                *lastRequestResult = E_NOT_OK;
                Ssc_Internal_ErrorHook(errorCode, 0U);
            }
        }
    }
    else
    {
        /* Nothing to do for this block */
    }
}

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
 *                 E_NOT_OK if the request can not be accepted.
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 567] */
FUNC(void, SUM_SSC_CODE) Ssc_NvmWriteBlock(const Ssc_GenericNvmAccessType * blockNvmConfig,
                                                       const uint32 errorCode,
                                                       Std_ReturnType * lastRequestResult) 
{
    Std_ReturnType ret;
	DisableWrite DisableWriteData;

	/* Read Voltage operation range from SUM_SUSD to determine whether Voltage in range*/
	(void)Rte_Read_RP_SUSD_SSC_BatteryVoltage_DisableNVMWrite_DisableWriteData(&DisableWriteData);

	/* If Battery Voltage Operating in range */
	if(DisableWriteData == FALSE)
	{

		/* Request to store RAM block value into NVM. */
		ret = blockNvmConfig->Ssc_RteCallNvmWriteBlock_fp(blockNvmConfig->NvmRamBlock);
		if (RTE_E_OK != ret)
		{
			/* Request not accepted. So update last request result and notify user app. */
			*lastRequestResult = E_NOT_OK;
			Ssc_Internal_ErrorHook(errorCode, 0U);
		}
		else
		{
			/* Successfully accepted for write. Result pending. */
			*lastRequestResult = E_PENDING;
		}
	}
	else
	{
			/* Battery Voltage Operating not in range, not accepted for write. Result not ok. */
			*lastRequestResult = E_NOT_OK;
	}
 }

/*
 * Start section for 04DB
 */
#if Ssc_RID_04DB_Support == STD_ON

/******************************************************************************
 * Function name : Ssc_RID04DB_CheckDIDList
 * Description   : This function checks if the required DIDs for encryption read
 * 				   are known to SSC, so that it can recovery DIDs information
 * Parameter in  : number_of_dids - number of requiring DIDs
 * Parameter in  : list_of_dids - list of requiring dids
 * Parameter in  : maxSizeAllowed - maximum number of DIDs tha can be supported
 *                 by Service
 * Parameter Out : dids - Array stores indexes for Array Ssc_DID_Configured with
 * 				   respect to all required DIDs
 * Return value  : TRUE - checks got ok, FALSE - check fails
 *****************************************************************************/
/* PRQA S 1532 5*/ /* This is an Utility function */
/*[$Satisfies $SDD_SSC 459][$Satisfies $SDD_SSC 452]*/
FUNC(boolean, SUM_SSC_CODE) Ssc_RID04DB_CheckDIDList(uint8 number_of_dids,
													 const uint8 * list_of_did,
													 uint16 dids[],
													 uint16 maxSizeAllowed) {
	boolean retVal = TRUE;
	uint16 i, didID;
	uint16 j;
	uint16 cont_found_dids = 0;
	uint16 number_of_dids_16;

	if((number_of_dids == 0x00u) || (number_of_dids > maxSizeAllowed))
	{
		retVal = FALSE;
	}
	else
	{
		/* clear static dids array with indexes */
		init_DidIndexArray(dids, number_of_dids);

		number_of_dids_16 = (uint16)(number_of_dids * ((uint16)2u));

		for(i = 0; (i < number_of_dids_16) && (retVal); i += 2u) {
			/* Take value for the DID identifier */
			didID = ((uint16)list_of_did[i]) << 8u;
			didID |= ((uint16)list_of_did[i + 1u]);

			retVal = FALSE;

			/* Check the existence of required DID in configured One for SSc by DID Identifier */
			for(j = 0; (j < Ssc_DID_CONFIGURED_IN_DCM_SIZE) && (!retVal); j++) {
				if(Ssc_DID_Configured[j].id == didID) {
					retVal = TRUE;
					dids[cont_found_dids] = j;
					cont_found_dids ++;
				}
			}
		}
	}

	return retVal;
}

/******************************************************************************
 * Function name    : Ssc_RID04DB_PlainText_Reset
 * Description      : Resets all static state of generateRID_04DB_PlainText and
 *                    readDID_data. Must be called on DCM_INITIAL and DCM_CANCEL
 *                    to prevent state leaking across RID 0x04DB transactions.
 * Return value     : None
 *****************************************************************************/
/* PRQA S 1532 1 */ /* This is an Utility function */
FUNC(void, SUM_SSC_CODE) Ssc_RID04DB_PlainText_Reset(void) {
	s_RID04DB_in_progress    = FALSE;
	s_RID04DB_current_signal = 0x0000u;
}

/******************************************************************************
 * Function name    : generateRID_04DB_PlainText
 * Description      : This function generates the plaintext to be encrypted for
 * 				      RID 04DB
 * Parameter in     : number_of_dids - number of requiring DIDs
 * Parameter in     : dids - Array stores indexes for Array Ssc_DID_Configured with
 * 				      respect to all required DIDs
 * Parameter inOut  : buffer - location to store the plaintext
 * Parameter inOut  : length_of_data_in_bytes - length in Bytes of plainText
 * Parameter inOut  : current_did - store  the last executed bit (consider in case
 * 					  of pending operation on a did signal reading)
 * Parameter inOut  : retVal - Return value from nested RTE functions called in
 * 					  This utility function (pointer)
 * Parameter inOut  : errorCode - error returned from internal execution of this
 * 					  routine to main RID execution flow (pointer)
 * Return value     : SSC_RID_4DB_4DC_RidStep - next status of RID 04DB FSM
 *****************************************************************************/
/* PRQA S 1532 11 */ /* This is an Utility function */
/*[$Satisfies $SDD_SSC 460]*/
FUNC(SSC_RID_4DB_4DC_RidStep, SUM_SSC_CODE) generateRID_04DB_PlainText(uint8 * const buffer,
																	  const uint16 dids[],
																	  uint8 number_of_dids,
																	  uint32 * length_of_data_in_bytes,
																	  uint8 *current_did,
																	  Std_ReturnType *retVal,
																	  Dcm_NegativeResponseCodeType *errorCode)
{
	uint8 i;
	static uint32 current_position_in_bytes_resp_buffer = 0x00u;
	static boolean s_did_header_written = FALSE;
	uint32 did_data_size;
	uint16 did_id;
	SSC_RID_4DB_4DC_RidStep status = SSC_RID_4DB_4DC_PlainTextGeneration;
	Std_ReturnType readResult;

	/* Reset serialization cursor and header flag when starting from the beginning */
	if (!s_RID04DB_in_progress) {
		current_position_in_bytes_resp_buffer = 0x00u;
		s_did_header_written = FALSE;
		s_RID04DB_in_progress = TRUE;
	}

	/* Store response code in buffer - 1 Bytes */
	buffer[0] = (uint8)0x62u;

	/* Read DID Data signals for each dids, scanning them by id in Ssc_DID_Configured */
	for(i = *(current_did); (i < number_of_dids) && (*retVal == E_OK); i++) {
		did_id = dids[i];

		/* Write DID header only when not resuming a partially-serialized DID */
		if (s_did_header_written == FALSE) {
			/* Store DID Identifier in buffer - 2 Bytes */
			current_position_in_bytes_resp_buffer ++;
			buffer[current_position_in_bytes_resp_buffer] = ((uint8)(Ssc_DID_Configured[did_id].id >> 0x08u));
			current_position_in_bytes_resp_buffer ++;
			buffer[current_position_in_bytes_resp_buffer] = (uint8)(Ssc_DID_Configured[did_id].id & 0x00FFu);
			/* Obtain DID data size in bytes */
			did_data_size = getDID_dataSize(did_id);
			/* Store DID info in response buffer - 3 Bytes */
			current_position_in_bytes_resp_buffer ++;
			buffer[current_position_in_bytes_resp_buffer] = ((uint8)(did_data_size >> 0x10u));
			current_position_in_bytes_resp_buffer ++;
			buffer[current_position_in_bytes_resp_buffer] = ((uint8)(did_data_size >> 0x08u));
			current_position_in_bytes_resp_buffer ++;
			buffer[current_position_in_bytes_resp_buffer] = (uint8)(did_data_size & 0x000000FFu);
			s_did_header_written = TRUE;
		}

		/* Reads data and store in buffer */
		readResult = readDID_data(did_id, buffer, &current_position_in_bytes_resp_buffer);
		if(readResult != E_OK) {
			*(current_did) = i;
			*retVal = readResult; /* propagate E_PENDING or E_NOT_OK */
			*length_of_data_in_bytes = 0;
		} else {
			/* DID read complete: clear flag so header is written for the next DID */
			s_did_header_written = FALSE;
		}
	}

	if(*retVal == E_OK)
	{
		paddRID_04DB_PlainText(buffer, &current_position_in_bytes_resp_buffer);
		*length_of_data_in_bytes = current_position_in_bytes_resp_buffer;
		status = SSC_RID_4DB_4DC_GenerateKey;
		*retVal = E_PENDING;
		/* Reset all state after successful plaintext generation */
		current_position_in_bytes_resp_buffer = 0x00u;
		s_did_header_written = FALSE;
		s_RID04DB_in_progress = FALSE;
	}
	else
	{
		if(*retVal != E_PENDING)
		{
			*errorCode = DCM_E_CONDITIONSNOTCORRECT;
			*retVal = E_NOT_OK;
			/* Reset all state on hard fail */
			current_position_in_bytes_resp_buffer = 0x00u;
			s_did_header_written = FALSE;
			s_RID04DB_in_progress = FALSE;
			*(current_did) = 0x00u;
		}
	}

	return status;

}

/******************************************************************************
 * Function name : getDID_dataSize
 * Description   : This function gets the data size of entire signals set for
 * 				   a DID
 * Parameter in  : did - index of wishing DID in Ssc_DID_Configured Array
 *                 (look Sum_Ssc_Dcm_Cfg.c)
 * Return value  : size of data
 *****************************************************************************/
static FUNC(uint32, SUM_SSC_CODE) getDID_dataSize(uint16 did) {
	uint32 did_data_size = 0;
	uint16 j;

	for(j = 0; j < Ssc_DID_Configured[did].sigDataNum; j++) {
		/* Read length of dynamic data */
		if(Ssc_DID_Configured[did].list[j].dataReadMode == READ_FROM_RTE){
			if(Ssc_DID_Configured[did].list[j].dataLengthRead.RTEFunction != NULL_PTR){
				/* Read Data by RTE API function */
				(void)Ssc_DID_Configured[did].list[j].dataLengthRead.RTEFunction(0x00, &(Ssc_DID_Configured[did].list[j].dataLen));
			}
		} else {
			if(Ssc_DID_Configured[did].list[j].dataLengthRead.StaticFunction != NULL_PTR){
				/* Read Data by static function */
				(void)Ssc_DID_Configured[did].list[j].dataLengthRead.StaticFunction(&(Ssc_DID_Configured[did].list[j].dataLen));
			}
		}
		did_data_size += (uint32)Ssc_DID_Configured[did].list[j].dataLen;
	}

	return did_data_size;
}

/******************************************************************************
 * Function name    : readDID_data
 * Description      : This function reads all data for signals build the DID
 * Parameter in     : did - index of wishing DID in Ssc_DID_Configured Array
 *                    (look Sum_Ssc_Dcm_Cfg.c)
 * Parameter inOut  : buffer - storage for plaintext
 * Parameter inOut  : current_position_in_bytes_resp_buffer - index for storage
 *                    data in buffer
 * Return value     : RTE value - Std_ReturnType
 *****************************************************************************/
static FUNC(Std_ReturnType, SUM_SSC_CODE) readDID_data(uint16 did, uint8 * const buffer, uint32 * current_position_in_bytes_resp_buffer) {
	uint16 j, data_pos;
	uint16 data_len;
	uint8 data[Ssc_MAX_DATA_SIGNAL_LEN];
	Std_ReturnType retVal = E_OK;
	Std_ReturnType readRetVal;

	/* Scan all signal data that build the DID */
	for(j = s_RID04DB_current_signal; (j < Ssc_DID_Configured[did].sigDataNum) && (retVal == E_OK); j++) {
		/* Obtain Dcm DID data length in bytes */
		data_len = (Ssc_DID_Configured[did].list[j].dataLen);

		if(Ssc_DID_Configured[did].list[j].dataReadMode == READ_FROM_RTE){
			/* Read Data by RTE API function */
			readRetVal = Ssc_DID_Configured[did].list[j].dataRead.RTEFunction(0x00, data);
		} else {
			/* Read Data by static function */
			readRetVal = Ssc_DID_Configured[did].list[j].dataRead.StaticFunction(data);
		}
		if(readRetVal == E_OK)
		{
			for(data_pos = 0; data_pos < data_len; data_pos++)
			{
				/* Store data in buffer */
				*(current_position_in_bytes_resp_buffer) += 1u;
				buffer[(*current_position_in_bytes_resp_buffer)] = data[data_pos];
			}
		}
		else {
			retVal = (readRetVal == E_PENDING) ? E_PENDING : E_NOT_OK;
			s_RID04DB_current_signal = j;
		}
	}

	/* Reset signal index unless resuming a pending read */
	if(retVal != E_PENDING) {
		s_RID04DB_current_signal = 0x0000;
	}

	return retVal;
}

/******************************************************************************
 * Function name : init_DidIndexArray
 * Description   : This function clears the static dids index array before usage
 * Parameter in  : dids - Array
 * Parameter in  : number_of_dids - size of the buffer
 * Return value  : None
 *****************************************************************************/
static FUNC(void, SUM_SSC_CODE) init_DidIndexArray(uint16 *dids, uint8 number_of_dids) {
	uint8 i;

	for(i = 0; i < number_of_dids; i++) {
		dids[i] = 0xFFFFu;
	}
}

#endif

#if (Ssc_RID_04DB_Support == STD_ON || Ssc_RID_04DC_Support == STD_ON)
/******************************************************************************
 * Function name : Sum_Ssc_ClearBuffer
 * Description   : This function clears the static buffer where plaintext is
 * 				   stored
 * Parameter in  : buffer - plaintext storage
 * Parameter in  : size - size of the buffer
 * Return value  : None
 *****************************************************************************/
/* PRQA S 1532 1*/ /* This is an Utility function */
FUNC(void, SUM_SSC_CODE) Sum_Ssc_ClearBuffer(uint8 *buffer, uint32 size) {
	uint32 i;

	for(i = 0; i < size; i++)
	{
		buffer[i] = 0;
	}
}
#endif

/*
 * Start section for 04DC
 */
#if (Ssc_RID_04DC_Support == STD_ON)

/*
 *Internal function: Ssc_ConvertPointerBigEndianToCurrentEndianness implementation.
 *
* It interprets the 4-byte RID 0x04DC memoryAddress in big-endian order (MSB first).

 *@return uint32
 */
/* PRQA S 1532 1*/ /* This is an Utility function */
FUNC(uint32, SUM_SSC_CODE) Ssc_ConvertPointerBigEndianToCurrentEndianness(const uint8* input )
{
    uint32 temp;
    /* CPU-dependent conversion handling was removed to satisfy GM requirements: RID 04DC input is always interpreted as big-endian. */
    temp = (((uint32)input[0]) << 24u) |
	      	(((uint32)input[1u]) << 16u) |
			(((uint32)input[2u]) << 8u) |
			((uint32)(input[3u]));

    return  temp;
}

/* PRQA S 1532 5*/ /* This is an Utility function */
/*[$Satisfies $SDD_SSC 465]*/
FUNC(void, SUM_SSC_CODE) GenerateRID_04DC_PlainText(uint8 * buffer,
											     const uint8 *Memorystart,
												 const uint16  MemorySize,
												 uint32* const length_of_data_in_bytes)
{
	uint16 i ;
	uint32 current_position	= 0x00;
	/* PRQA S 0306 1*/ /* Cast is safe since we know the address is 4 bytes, and we'll store only 4bytes  */
	uint32 MemoryAddress = (uint32)Memorystart;

	/* Store response code in buffer - 1 Bytes */
	buffer[0] = (uint8)0x63;

	/* Store Memory address - 4 Bytes */
	current_position ++;
	buffer[current_position] = ((uint8)(MemoryAddress >> 24u));
	current_position ++;
	buffer[current_position] = ((uint8)(MemoryAddress >> 16u));
	current_position ++;
	buffer[current_position] = ((uint8)(MemoryAddress >> 8u));
	current_position ++;
	buffer[current_position] = (uint8)(MemoryAddress);

	/* Store Memory Size - 2 Bytes */
	current_position ++;
	buffer[current_position] = ((uint8)(MemorySize >> 0x08u));
	current_position ++;
	buffer[current_position] = (uint8)(MemorySize);

	current_position ++;
	/* Store Memory data - n Bytes */
	for (i = 0;i<MemorySize;i++)
	{
		buffer[current_position] = Memorystart[i];
		current_position++;
	}
	paddRID_04DB_PlainText(buffer, &current_position);
	*length_of_data_in_bytes = current_position;

}
#endif

#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON)
static FUNC(void, SUM_SSC_CODE) paddRID_04DB_PlainText(uint8 * buffer, uint32 * current_position_in_bytes_resp_buffer) {
	uint32 loc_currentLen = *(current_position_in_bytes_resp_buffer);

	while((loc_currentLen % 16u) != 0u) {
		loc_currentLen ++;
		buffer[loc_currentLen] = 0x00;
	}

	*(current_position_in_bytes_resp_buffer) = loc_currentLen;
}
#endif

/******************************************************************************
 * Function name : Ssc_CopyRAMBuffer
 * Description   : This function is used to copy data from source RAM buffer to destination RAM buffer.
 * Parameter in  : length - length of RAM buffer
 * Parameter in  : DestBuff - pointer to destination buffer
 * Parameter in  : SrcBuff - pointer to source buffer
 * Parameter in  : isSecuredRAM - is the RAM buffer located in secured RAM area.
 * Return value  : None
 *****************************************************************************/
/* PRQA S 1532 1 */ /*This function is called by another functions which consider the updates related to secured RAM  or not */
FUNC(void, SUM_SSC_CODE) Ssc_CopyRAMBuffer(uint16 length, uint8 * DestBuff, const uint8 * SrcBuff, boolean isSecuredRAM)
{
	uint16 i;
	for (i = 0u; i < length; i++)
	{
		if (FALSE == isSecuredRAM)
		{
			DestBuff[i] = SrcBuff[i];
		}
		else
		{
			SSC_WRITE_SECURE_RAM(DestBuff[i], SrcBuff[i]);
		}
	}
}

/******************************************************************************
 * Function name : Ssc_SetRAMBufferByConstant
 * Description   : This function is used to assign the same value for all elements of a RAM buffer.
 * Parameter in  : length - length of RAM buffer
 * Parameter in  : DestBuff - pointer to destination buffer
 * Parameter in  : Value - value will be assigned to all elements.
 * Parameter in  : isSecuredRAM - is the RAM buffer located in secured RAM area.
 * Return value  : None
 *****************************************************************************/
/* PRQA S 1532 1 */ /*This function is called by another functions which consider the updates related to secured RAM  or not */
FUNC(void, SUM_SSC_CODE) Ssc_SetRAMBufferByConstant(uint8 length, uint8 * DestBuff, uint8 Value, boolean isSecuredRAM)
{
	uint8 i;
	for (i = 0; i < length; i++)
	{
		if (FALSE == isSecuredRAM)
		{
			DestBuff[i] = Value;
		}
		else
		{
			SSC_WRITE_SECURE_RAM(DestBuff[i], Value);
		}
	}
}

/******************************************************************************
 * Function name : Ssc_Find_SecOC_FVId
 * Description   : This function compares SecOC_FreshnessValueId with the SecOC_FreshnessValueIds configured for Tx and Rx.
 * Parameter in  : SecOC_FreshnessValueId - FreshnessValueId to compare.
 * Parameter in  : isRx - TRUE if SecOC_FreshnessValueId refers to an Rx message, FALSE if it refers to a Tx message.
 * Parameter inout  : MsgIndex - Out the index of matched message.
 * Return value  : boolean - TRUE if SecOC_FreshnessValueId has been found, FALSE otherwise.
 *****************************************************************************/
  /*[$Satisfies $SDD_SSC 536] [$Satisfies $SDD_SSC 527]*/
 /* PRQA S 1503 3 *//* It's called in another functions in the future */
 /* PRQA S 1532 3 *//* It's called in another functions in the future */
 /* PRQA S 3673 2 *//* Parameter value is not modified */
FUNC(boolean, SUM_SSC_CODE) Ssc_Find_SecOC_FVId(const uint8* SecOC_FreshnessValueId, boolean isRx, uint32* MsgIndex)
{
	boolean result = FALSE;

	/* Valid SecOC_FreshnessValueId not SOME/IP. */
	if(SecOC_FreshnessValueId[0] < 0x06u)
	{
		result = Ssc_FVId_nonSOMEIP_Compare(isRx, SecOC_FreshnessValueId, MsgIndex);
	}
	/* Valid SecOC_FreshnessValueId SOME/IP. */
	else if(SecOC_FreshnessValueId[0] == 0x06u)
	{
		result = Ssc_FVId_SOMEIP_Compare(isRx, SecOC_FreshnessValueId, MsgIndex);
	}
	else
	{
		/* Invalid entry - return FALSE */
	}

	return result;
}

/******************************************************************************
 * Function name : Ssc_FVId_nonSOMEIP_Compare
 * Description   : This function compares SecOC_FreshnessValueId with the SecOC_FreshnessValueIds configured for Tx and Rx in case non-SOMEIP traffic.
 * Parameter in  : isRx - TRUE if SecOC_FreshnessValueId refers to an Rx message, FALSE if it refers to a Tx message.
 * Parameter in  : SecOC_FreshnessValueId - FreshnessValueId to compare.
 * Parameter inout  : MsgIndex - Out the index of matched message.
 * Return value  : boolean - TRUE if SecOC_FreshnessValueId has been found, FALSE otherwise.
 *****************************************************************************/
 /* PRQA S 3673 2 *//* Parameter value is not modified */
 /* PRQA S 1505 1 *//* It can be called in another functions in the future */
FUNC(boolean, SUM_SSC_CODE) Ssc_FVId_nonSOMEIP_Compare (boolean isRx, const uint8* SecOC_FreshnessValueId, uint32* MsgIndex)
{
  boolean result = FALSE;
  uint32 i;
  uint8 j;
  uint8 Ssc_SecOC_FVID[5];

  if (isRx)
  {
    /* PRQA S 2877 2 */ /* The number of iterations depends on the configuration*/
    for(i = 0; (i < SSC_NUM_RX_SECURED_MESSAGES) && (!result); i++)
    {
      result = TRUE;

      Ssc_Parse_Uint64ToUint8(Ssc_RxMessage_Configuration[i].SecOC_FreshnessValueId, Ssc_SecOC_FVID);

      /* Loop to check 5 bytes of FV_ID */
      for(j = 0; j < SSC_SIZE_OF_MSGID; j++)
      {
        if(Ssc_SecOC_FVID[j] != SecOC_FreshnessValueId[j])
        {
          result = FALSE;
          break;
        }
      }
    }
  }
  else
  {
    /* PRQA S 2877 2 */ /* The number of iterations depends on the configuration*/
    for(i = 0; (i < SSC_NUM_TX_SECURED_MESSAGES) && (!result); i++)
    {
      result = TRUE;

      Ssc_Parse_Uint64ToUint8(Ssc_TxMessage_Configuration[i].SecOC_FreshnessValueId, Ssc_SecOC_FVID);

      /* Loop to check 5 bytes of FV_ID */
      for(j = 0; j < SSC_SIZE_OF_MSGID; j++)
      {
        if(Ssc_SecOC_FVID[j] != SecOC_FreshnessValueId[j])
        {
          result = FALSE;
          break;
        }
      }
    }
  }

  if(result)
  {
    /* PRQA S 3387 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
    /* PRQA S 3440 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
    * MsgIndex = --i;
  }

  return result;
}

/******************************************************************************
 * Function name : Ssc_FVId_SOMEIP_Compare
 * Description   : This function compares SecOC_FreshnessValueId with the SecOC_FreshnessValueIds configured for Tx and Rx in case SOMEIP traffic.
 * Parameter in  : isRx - TRUE if SecOC_FreshnessValueId refers to an Rx message, FALSE if it refers to a Tx message.
 * Parameter in  : SecOC_FreshnessValueId - FreshnessValueId to compare.
 * Parameter inout  : MsgIndex - Out the index of matched message.
 * Return value  : boolean - TRUE if SecOC_FreshnessValueId has been found, FALSE otherwise.
 *****************************************************************************/
 /* PRQA S 3673 2 *//* Parameter value is not modified */
 /* PRQA S 1505 1 *//* It can be called in another functions in the future */
FUNC(boolean, SUM_SSC_CODE) Ssc_FVId_SOMEIP_Compare (boolean isRx, const uint8* SecOC_FreshnessValueId, uint32* MsgIndex)
{
  boolean result = FALSE;
  uint32 i;
  uint8 Ssc_AuthID[5];

  if (isRx)
  {
    /* PRQA S 2877 2 */ /* The number of iterations depends on the configuration*/
    for(i = 0; (i < SSC_NUM_RX_SECURED_MESSAGES) && (!result); i++)
    {
    	/* Converts the integer uint64 to 5-Byte Big Endian then store in Ssc_OutBuff array for internal processing */
    	Ssc_Parse_Uint64ToUint8(Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId, Ssc_AuthID);

        /* The Byte 3 and 4 of the FV_ID (MSB is MsgType 0x06) will correspond to the KSN which are the 2 of LSB of the configured
           SecOCDataId to find the corresponding message configured in MACT (Authentication_ID). */

      result = ((Ssc_AuthID[3u] != SecOC_FreshnessValueId[3u]) || (Ssc_AuthID[4u] != SecOC_FreshnessValueId[4u])) ? FALSE : TRUE ;
    }
  }
  else
  {
    /* PRQA S 2877 2 */ /* The number of iterations depends on the configuration*/
    for(i = 0; (i < SSC_NUM_TX_SECURED_MESSAGES) && (!result); i++)
    {
        /* Converts the integer uint64 to 5-Byte Big Endian then store in Ssc_OutBuff array for internal processing */
    	Ssc_Parse_Uint64ToUint8(Ssc_TxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId, Ssc_AuthID);

        /* The Byte 3 and 4 of the FV_ID (MSB is MsgType 0x06) will correspond to the KSN which are the 2 of LSB of the configured
        SecOCDataId to find the corresponding message configured in MACT (Authentication_ID). */

      result = ((Ssc_AuthID[3u] != SecOC_FreshnessValueId[3u]) || (Ssc_AuthID[4u] != SecOC_FreshnessValueId[4u])) ? FALSE : TRUE ;
    }
  }

  if(result)
  {
    /* PRQA S 3387 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
    /* PRQA S 3440 3 */ /* The index of message that matched and ensure the i always greater than 0x00 */
    * MsgIndex = --i;
  }

  return result;
}

/******************************************************************************
 * Function name : Ssc_Parse_Uint64ToUint8
 * Description   : This function converts the integer uint64 to 5-Byte Big Endian array for internal processing.
 * Parameter in  : Val_Input - Input value in uint64 format taken from SecOC configuration.
 * Parameter out : Val_Output - Output values in 5-Byte Big Endian format.
 * Return value  : void
 *****************************************************************************/
/* PRQA S 1505 1 *//* It can be called in another functions in the future */
FUNC(void, SUM_SSC_CODE) Ssc_Parse_Uint64ToUint8(uint64 Input_u64, uint8* Output_u8)
{
  Output_u8[0] = (uint8)(Input_u64 >> 32u);
  Output_u8[1] = (uint8)(Input_u64 >> 24u);
  Output_u8[2] = (uint8)(Input_u64 >> 16u);
  Output_u8[3] = (uint8)(Input_u64 >> 8u);
  Output_u8[4] = (uint8) Input_u64;
}
/******************************************************************************
 * Function name : Ssc_sbat_set_16bit_ramblock
 * Description   : Helper functions for SBAT NvM read/write with endianness control,
 *                Writes a uint16 value to NvM RAM block.
 *
 * Parameters in : value    		   - Value to write (for set functions).
 *                 isExpectedInBigEndn - Flag to support the operation in BIG ENDIAN
 * Parameters out: ramblock            - Pointer to the RAM block buffer for NvM storage.
 *
 * Return value  : void
 *****************************************************************************/
/* PRQA S 1532 1 *//* It can be called in another functions in the future */
FUNC(void, SUM_SSC_CODE) Ssc_sbat_set_16bit_ramblock(
	uint8 *ramblock,
	uint16 value,
	const boolean isExpectedInBigEndn
) {

	if (isExpectedInBigEndn) {
		ramblock[0U] = (uint8)(value >> 8U);
		ramblock[1U] = (uint8)(value);
	} else {
		ramblock[0U] = (uint8)(value);
		ramblock[1U] = (uint8)(value >> 8U);
	} /* endif */
}
/******************************************************************************
 * Function name : Ssc_sbat_get_16bit_ramblock
 * Description   : Helper functions for SBAT NvM read/write with endianness control,
 *                Reads a uint16 value from NvM RAM block.
 *
 * Parameters in : ramblock            - Pointer to the RAM block buffer for NvM storage.
 *                 isExpectedInBigEndn - Flag to support the operation in BIG ENDIAN
 *
 * Return value : uint16.
 *****************************************************************************/
/* PRQA S 1532 1 *//* It can be called in another functions in the future */
FUNC(uint16, SUM_SSC_CODE) Ssc_sbat_get_16bit_ramblock(
	const uint8 *ramblock,
	const boolean isExpectedInBigEndn
) {
	uint16 rtn_u16;

	if (isExpectedInBigEndn) {
		rtn_u16 = ((uint16)ramblock[0U] << 8U) | ((uint16)ramblock[1U]);
	} else {
		rtn_u16 = ((uint16)ramblock[1U] << 8U) | ((uint16)ramblock[0U]);
	} /* endif */

    return rtn_u16;
}
/******************************************************************************
 * Function name : Ssc_sbat_set_32bit_ramblock
 * Description   : Helper functions for SBAT NvM read/write with endianness control,
 *                Writes a uint32 value to NvM RAM block.
 *
 * Parameters in : value    		   - Value to write (for set functions).
 *                 isExpectedInBigEndn - Flag to support the operation in BIG ENDIAN
 * Parameters out: ramblock            - Pointer to the RAM block buffer for NvM storage.
 *
 * Return value  : void
 *****************************************************************************/
/* PRQA S 1532 1 *//* It can be called in another functions in the future */
FUNC(void, SUM_SSC_CODE) Ssc_sbat_set_32bit_ramblock(
	uint8 *ramblock,
	uint32 value,
	const boolean isExpectedInBigEndn
) {
    uint8 rb_offset_u8;

    for (rb_offset_u8 = 0U; rb_offset_u8 < 4U; rb_offset_u8++) {
    	if (isExpectedInBigEndn) {
			ramblock[rb_offset_u8] = (uint8)(value >> ((3U - rb_offset_u8) * 8U));
		} else {
			ramblock[rb_offset_u8] = (uint8)(value >> (rb_offset_u8 * 8U));
		} /* endif */
    }

}
/******************************************************************************
 * Function name : Ssc_sbat_get_32bit_ramblock
 * Description   : Helper functions for SBAT NvM read/write with endianness control,
 *                Reads a uint32 value from NvM RAM block.
 *
 * Parameters in : ramblock            - Pointer to the RAM block buffer for NvM storage.
 *                 isExpectedInBigEndn - Flag to support the operation in BIG ENDIAN
 *
 * Return vlaue  : uint32.
 *****************************************************************************/
/* PRQA S 1532 1 *//* It can be called in another functions in the future */
FUNC(uint32, SUM_SSC_CODE) Ssc_sbat_get_32bit_ramblock(
	const uint8 *ramblock,
	const boolean isExpectedInBigEndn
) {
    uint32 rtn_u32 = 0x00000000U;
    uint8 rb_offset_u8;

	for (rb_offset_u8 = 0U; rb_offset_u8 < 4U; rb_offset_u8++) {
		if (isExpectedInBigEndn) {
			rtn_u32 |= ((uint32)ramblock[rb_offset_u8] << ((3U - rb_offset_u8) * 8U));
		} else {
			rtn_u32 |= ((uint32)ramblock[rb_offset_u8] << (rb_offset_u8 * 8U));
		} /* endif */
	}

    return rtn_u32;
}
/******************************************************************************
 * Function name : Ssc_sbat_set_64bit_ramblock
 * Description   : Helper functions for SBAT NvM read/write with endianness control,
 *                Writes a uint64 value from NvM RAM block.
 *
 * Parameters in : value    		   - Value to write (for set functions).
 *                 isExpectedInBigEndn - Flag to support the operation in BIG ENDIAN
 * Parameters out: ramblock            - Pointer to the RAM block buffer for NvM storage.
 *
 * Return value  : void
 *****************************************************************************/
/* PRQA S 1503 1 *//* It can be called in another functions in the future */
FUNC(void, SUM_SSC_CODE) Ssc_sbat_set_64bit_ramblock(
	uint8 *ramblock,
	uint64 value,
	const boolean isExpectedInBigEndn
) {
    uint8 rb_offset_u8;

    for (rb_offset_u8 = 0U; rb_offset_u8 < 8U; rb_offset_u8++) {
    	if (isExpectedInBigEndn) {
			ramblock[rb_offset_u8] = (uint8)(value >> ((7U - rb_offset_u8) * 8U));
		} else {
			ramblock[rb_offset_u8] = (uint8)(value >> (rb_offset_u8 * 8U));
		} /* endif */
    }
}
/******************************************************************************
 * Function name : Ssc_sbat_get_64bit_ramblock
 * Description   : Helper functions for SBAT NvM read/write with endianness control,
 *                Reads a uint64 value from NvM RAM block.
 *
 * Parameters in : ramblock            - Pointer to the RAM block buffer for NvM storage.
 *                 isExpectedInBigEndn - Flag to support the operation in BIG ENDIAN
 *
 * Return value  : uint64.
 *****************************************************************************/
/* PRQA S 1503 1 *//* It can be called in another functions in the future */
FUNC(uint64, SUM_SSC_CODE) Ssc_sbat_get_64bit_ramblock(
	const uint8 *ramblock,
	const boolean isExpectedInBigEndn
) {
    uint64 rtn_u64 = 0x0000000000000000ULL;
    uint8 rb_offset_u8;

	for (rb_offset_u8 = 0U; rb_offset_u8 < 8U; rb_offset_u8++) {
		if (isExpectedInBigEndn) {
			rtn_u64 |= ((uint64)ramblock[rb_offset_u8] << ((7U - rb_offset_u8) * 8U));
		} else {
			rtn_u64 |= ((uint64)ramblock[rb_offset_u8] << (rb_offset_u8 * 8U));
		} /* endif */
	}


    return rtn_u64;
}
/* END OF CODE */

/********************************** END OF FILE ******************************************************/

