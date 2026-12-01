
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
 * Description : Private file for global internal functions
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#include "Sum_Ssc_Private.h"

#define SSC_NUMBER_SECP_ERRORCODES    (13u)
#define SSC_ERC_NO_ERROR            (0x00u)
#define SSC_ERC_SEQUENCE_ERROR      (0x01u)
#define SSC_ERC_BUSY                (0x02u)
#define SSC_ERC_KEY_NOT_AVAILABLE   (0x10u)
#define SSC_ERC_KEY_INVALID         (0x11u)
#define SSC_ERC_KEY_EMPTY           (0x12u)
#define SSC_ERC_NO_SECURE_BOOT      (0x20u)
#define SSC_ERC_KEY_WRITE_PROTECTED (0x30u)
#define SSC_ERC_KEY_UPDATE_ERROR    (0x31u)
#define SSC_ERC_RNG_SEED            (0x40u)
#define SSC_ERC_MEMORY_FAILURE      (0x50u)
#define SSC_ERC_NO_DEBUGGING        (0x60u)
#define SSC_ERC_GENERAL_FAILURE     (0xFFu)

/* PRQA S 3218 1*/ /* It is up to project configuration */
static const uint8 Ssc_Prv_SecpErrorCodeModeMapping[SSC_NUMBER_SECP_ERRORCODES] =
{
   SSC_ERC_BUSY,
   SSC_ERC_GENERAL_FAILURE,
   SSC_ERC_KEY_EMPTY,
   SSC_ERC_KEY_INVALID,
   SSC_ERC_KEY_NOT_AVAILABLE,
   SSC_ERC_KEY_UPDATE_ERROR,
   SSC_ERC_KEY_WRITE_PROTECTED,
   SSC_ERC_MEMORY_FAILURE,
   SSC_ERC_NO_DEBUGGING,
   SSC_ERC_NO_ERROR,
   SSC_ERC_NO_SECURE_BOOT,
   SSC_ERC_SEQUENCE_ERROR,
   SSC_ERC_RNG_SEED
};
/* PRQA S 1514 1*/ /* It is up to project configuration */
CONST(uint64 ,SSC_CONST) Ssc_LSB_BitMaskTable[65] =
{
    0x0000000000000000u,
    0x0000000000000001u,
    0x0000000000000003u,
    0x0000000000000007u,
    0x000000000000000Fu,
    0x000000000000001Fu,
    0x000000000000003Fu,
    0x000000000000007Fu,
    0x00000000000000FFu,
    0x00000000000001FFu,
    0x00000000000003FFu,
    0x00000000000007FFu,
    0x0000000000000FFFu,
    0x0000000000001FFFu,
    0x0000000000003FFFu,
    0x0000000000007FFFu,
    0x000000000000FFFFu,
    0x000000000001FFFFu,
    0x000000000003FFFFu,
    0x000000000007FFFFu,
    0x00000000000FFFFFu,
    0x00000000001FFFFFu,
    0x00000000003FFFFFu,
    0x00000000007FFFFFu,
    0x0000000000FFFFFFu,
    0x0000000001FFFFFFu,
    0x0000000003FFFFFFu,
    0x0000000007FFFFFFu,
    0x000000000FFFFFFFu,
    0x000000001FFFFFFFu,
    0x000000003FFFFFFFu,
    0x000000007FFFFFFFu,
    0x00000000FFFFFFFFu,
    0x00000001FFFFFFFFu,
    0x00000003FFFFFFFFu,
    0x00000007FFFFFFFFu,
    0x0000000FFFFFFFFFu,
    0x0000001FFFFFFFFFu,
    0x0000003FFFFFFFFFu,
    0x0000007FFFFFFFFFu,
    0x000000FFFFFFFFFFu,
    0x000001FFFFFFFFFFu,
    0x000003FFFFFFFFFFu,
    0x000007FFFFFFFFFFu,
    0x00000FFFFFFFFFFFu,
    0x00001FFFFFFFFFFFu,
    0x00003FFFFFFFFFFFu,
    0x00007FFFFFFFFFFFu,
    0x0000FFFFFFFFFFFFu,
    0x0001FFFFFFFFFFFFu,
    0x0003FFFFFFFFFFFFu,
    0x0007FFFFFFFFFFFFu,
    0x000FFFFFFFFFFFFFu,
    0x001FFFFFFFFFFFFFu,
    0x003FFFFFFFFFFFFFu,
    0x007FFFFFFFFFFFFFu,
    0x00FFFFFFFFFFFFFFu,
    0x01FFFFFFFFFFFFFFu,
    0x03FFFFFFFFFFFFFFu,
    0x07FFFFFFFFFFFFFFu,
    0x0FFFFFFFFFFFFFFFu,
    0x1FFFFFFFFFFFFFFFu,
    0x3FFFFFFFFFFFFFFFu,
    0x7FFFFFFFFFFFFFFFu,
    0xFFFFFFFFFFFFFFFFu
};

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
uint8 Ssc_RxMSG_MAC_STATUS[SSC_NUM_RX_SECURED_MESSAGES];
#endif

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
/* PRQA S 1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
uint8 Ssc_TxMSG_MAC_STATUS[SSC_NUM_TX_SECURED_MESSAGES];
#endif

/***************************************************************************************************
 Function name    : Ssc_PackSignal
 Syntax           : void Ssc_PackSignal(uint8 Endianess,Ssc_BitpositionType Bit_Pos,
                    Ssc_BitsizeType Bitsize,uint32 Src_Buf,P2VAR(uint8, AUTOMATIC, Ssc_CODE) Dest_Buf)
 Description      : Internal function used for packing the signal into Message
 Parameter        : ByteEndianess -> Little Endian/Big Endian
                  : Bit_Pos ->   Position of the signal in the Message
                  : Bitsize ->   Size of the signal
                  : Src_Buf ->   Buffer where signal data is available
                  : Dest_Buf ->  pointer to buffer where the signal data needs to be packed
 Return value     : None
***************************************************************************************************/
/* PRQA S 1503 3 */ /* This function only a wrapped function and is used by integrators */
FUNC(void, SUM_SSC_CODE) Ssc_PackSignal(VAR(uint8, AUTOMATIC) ByteEndianess,
                                        VAR(uint16, AUTOMATIC) Bit_Pos,
                                        VAR(uint16, AUTOMATIC) Bitsize,
                                        VAR(uint32, AUTOMATIC) Src_Buf,
                                        P2VAR(uint8, AUTOMATIC, SSC_APPL_DATA) Dest_Buf)
{

    /* Bfx - AR specific service library is not used, for the signal packing operations for below reasons
     * 1. There is a function Bfx_GetBits which takes a variable of type (uint8/16/32), extracts bits from it,
     * returns the data in the same respective type(uint8/16/32).If this api is used in Com, there will still be many bit operations(Bitshift etc..)
     * which have to be performed in the Com code,hence there is no much help,as bit operations (significant in number) are done both in Com and SrvLib.
     */

    VAR(uint16, AUTOMATIC) ByteNo;
    VAR(uint8_least, AUTOMATIC) BitOffsetInByte;
    VAR(uint8, AUTOMATIC) Mask;
    VAR(uint16_least, AUTOMATIC) Bits_left;
    VAR(uint16_least, AUTOMATIC) Total_BitsCopied;
    VAR(uint32, AUTOMATIC) a_data;
    VAR(uint32, AUTOMATIC) local_Src_Buf = Src_Buf;

    if(Bitsize != 32u)
    {
    	/* PRQA S 0488 1 *//* Justification: pointer arithmetic is required and safe in this context */
        local_Src_Buf = local_Src_Buf & (~(0xFFFFFFFFu << Bitsize));
    }

    ByteNo = Bit_Pos >> 3;
    BitOffsetInByte = (uint8)(Bit_Pos - (ByteNo * 8u));

    a_data = local_Src_Buf << BitOffsetInByte;

    /*If the value is within the same byte */
    if((((ByteNo * 8u) + 8u) - Bit_Pos) <= Bitsize)
    {
        Mask =(uint8)( ~(0xFFu << BitOffsetInByte));
        Total_BitsCopied = (((ByteNo * 8u) + 8u) - Bit_Pos);
    }
    /* If the value is spread across bytes */
    else
    {
        Mask = (uint8) (~(Ssc_LSB_BitMaskTable[Bitsize] << BitOffsetInByte));
        Total_BitsCopied = Bitsize;
    }
	/* PRQA S 0488 1 *//* Justification: pointer arithmetic is required and safe in this context */
    *(Dest_Buf + ByteNo) = ((*(Dest_Buf + ByteNo)) & Mask) | (uint8)a_data;

    while (Total_BitsCopied < Bitsize)
    {
        Bits_left = Bitsize - Total_BitsCopied;

        if(ByteEndianess == SSC_LITTLE_ENDIAN)
        {
            ByteNo++;
        }
        else
        {
            ByteNo--;
        }

        a_data = local_Src_Buf >> Total_BitsCopied;

        if(Bits_left >= 8u)
        {
        	/* PRQA S 0488 1 *//* Justification: pointer arithmetic is required and safe in this context */
            *(Dest_Buf + ByteNo) = (uint8)a_data;
            Total_BitsCopied = Total_BitsCopied + 8u;
        }
        else
        {
			/* PRQA S 0488 3 *//* Justification: pointer arithmetic is required and safe in this context */
            Mask = (uint8)(0xFFu << Bits_left);
            *(Dest_Buf + ByteNo) = *(Dest_Buf + ByteNo) & Mask;
            *(Dest_Buf + ByteNo) = *(Dest_Buf + ByteNo) | (uint8)a_data;

            Total_BitsCopied = Total_BitsCopied + Bits_left;
        }
    }

}

/***************************************************************************************************
 Function name    : Ssc_UnPackSignal_uint8
 Syntax           : uint8 Ssc_UnPackSignal_uint8(uint16 Bit_Pos,
                    							 uint16 Bitsize,
                    							 P2VAR(uint8, AUTOMATIC, Ssc_CODE) Src_Buf)
 Description      : Internal function used to extract an uint8 from the PDU
 Parameter
                  : Bit_Pos ->   Position of the signal in the Message
                  : Src_Buf ->   pointer to buffer where from the signal data needs to be extracted
 Return value     : uint8   ->   the extracted data
***************************************************************************************************/
/* PRQA S 1503 3 */ /* This function only a wrapper function */
/* PRQA S 1532 3 */ /* This function is library function */
FUNC(uint8, SUM_SSC_CODE) Ssc_UnPackSignal_uint8(VAR(uint16, AUTOMATIC) Bit_Pos,
		CONSTP2CONST(uint8, AUTOMATIC, SSC_APPL_DATA) Src_Buf)
{
    VAR(uint16, AUTOMATIC) ByteNo;
    VAR(uint8_least, AUTOMATIC) BitOffsetInByte;
    VAR(uint8, AUTOMATIC) Dest;



    ByteNo = Bit_Pos >> 3u;
    BitOffsetInByte = (uint8)(Bit_Pos - (ByteNo * 8u));

    Dest  = Src_Buf[ByteNo] << BitOffsetInByte;
    if(BitOffsetInByte!=0u)
    {
    	Dest |= Src_Buf[ByteNo+1u] >> (8u-BitOffsetInByte);
    }

    return Dest;
}

/* ---------------------------------------------------------------------------
 *
 * Ssc_Prv_PackMsgForMAC
 *
 * Pack a message into a buffer in the format required by GB4002
 * CYS-VMA3a102_116 / CR 2096644.
 * TODO: tag this properly
 *
 * Arguments:
 *
 *     dest         -> The destination buffer.
 *     msgId        -> The message ID.
 *     msgIdLen     -> Length of the message ID in Bytes.
 *     counter      -> The counter.
 *     payload      -> The message payload.
 *     payloadLen   -> Length of the message payload in Bytes.
 */
/* PRQA S 1503 3 */ /* This function only a wrapped function and is used by integrators */
FUNC(void, SUM_SSC_CODE) Ssc_Prv_PackMsgForMAC(uint8 * dest,
                                               const uint8 * msgId,
                                               uint32 msgIdLen,
                                               uint64 counter,
                                               const uint8 * payload,
                                               uint32 payloadLen)
{
    uint32 i;
    uint64 localCounter = counter;

    /* Populate the destination buffer with the MSGID */
    for (i = 0u; i < msgIdLen; i++)
    {
        dest[i] = msgId[i];
    }

    /* Populate the destination buffer with the counter */
    for (i = 0u; i < SSC_SIZE_OF_COUNTER; i++)
    {
        dest[msgIdLen + SSC_SIZE_OF_COUNTER - 1u - i] = (uint8) localCounter;
        localCounter /= 256u; /* Let compiler optimize */
    }

    /* Populate the destination buffer with the payload */
    for (i = 0; i < payloadLen; i++)
    {
        dest[SSC_SIZE_OF_MSGID + SSC_SIZE_OF_COUNTER + i] = payload[i];
    }
}

/***********************************************************************************
 * Function name : Ssc_Prv_ZeroPadBuffer
 * Description   : Zero pad a buffer filled with data to a given length to a given
 *                 alignment. It is up to the caller to allocate a buffer large
 *                 enough to fit the requested padding.
 *                 If a buffer is not provided (NULL_PTR), or the size of the buffer
 *                 is too small for the requested alignment, the function returns
 *                 the minimum necessary buffer size.
 * Parameter in  : len        Length of the data currently in the buffer
 *                 buffer_len Allocated size of the buffer
 *                 alignment  Alignment to pad to
 * Parameter out : buffer     The output buffer
 * Return value  : Length of the padded buffer
 ************************************************************************************/
/* PRQA S 1503 1 */ /* PRQA S 1532 1 */ /* This function only a wrapped function and is used by integrators */
FUNC(uint32, SUM_SSC_CODE) Ssc_Prv_ZeroPadBuffer(uint8 *buffer, uint32 len, uint32 buffer_len, uint32 alignment)
{
    uint32 padding_len = (alignment - len) % alignment;
    uint32 i;
    uint32 rv = len;

    if (padding_len > 0u)
    {
        if ((buffer != NULL_PTR) && ((len + padding_len) <= buffer_len))
        {
            for (i = len; i < (len + padding_len); i++)
            {
                buffer[i] = 0x00;
            }
        }
        rv = len + padding_len;
    }

    return rv;
}

extern FUNC(void, SUM_SSC_CODE) Ssc_ErrorHook(uint32 code, uint32 data);
FUNC(void, SUM_SSC_CODE) Ssc_Internal_ErrorHook(uint32 code, uint32 data)
{
    Ssc_ErrorHook(code,data);
}

/***********************************************************************************
 * Function name : Ssc_GetSECP_Error
 * Description   : This function reads the status of the SECP and returns it. If it
 *                 matches RTE_MODE_SECP_Error_Status_SUM_ERC_KEY_EMPTY, the DTC
 *                 U19A3_54 is reported to the SUM_ERRH
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8 - SECP error
 ************************************************************************************/
 /* PRQA S 1532 1*/ /* It is up to project configuration */
FUNC(uint8, SUM_SSC_CODE) Ssc_GetSECP_Error(void)
{
    uint8 ret;
    uint8 mode;

    mode = (uint8)Rte_Mode_RP_ErrorStatus_SUM_ERC();

#if (SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
	/*[$Satisfies $SDD_SSC 400] [$Satisfies $SDD_SSC 398]*/
    if (RTE_MODE_SECP_Error_Status_SUM_ERC_KEY_EMPTY == mode)
    {
        (void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_54_Status_status(TRUE);
    }
#endif

    if (mode < SSC_NUMBER_SECP_ERRORCODES)
    {
        /* Translate Mode to SECP Error Code */
        ret = Ssc_Prv_SecpErrorCodeModeMapping[mode];
    }
    else
    {
        /* Should never get here. Just return unexpected mode value */
        ret = mode;
    }

    return ret;
}


#if SSC_NUM_RX_SECURED_MESSAGES > 0
/***********************************************************************************
 * Function name : Ssc_CheckPNsDTCAllowed
 * Description   : This function checks if any PN of the input message allow to set
 *                 a DTC due to be after the first timeout initialization.
 *                 [$Satisfies $SDD_SSC 420]
 * Parameter in  : Ssc_message_index
 * Parameter out : none
 * Return value  : boolean - canSetDtc
 ************************************************************************************/
/* PRQA S 1532 1 */ /*  non optimal reference of this function is tested and does not hinder functionality */
FUNC(boolean,SUM_SSC_CODE) Ssc_CheckPNsDTCAllowed(Ssc_message_index index)
{
/* PRQA S 2981 1 */ /* The value of returned value might be never initialized from others, according to configuration */
	boolean canSetDtc = FALSE;
	SUM_PNC_DTC_AllowedType current_pc_dtc_allowed;
	uint8 i;

	/*[$Satisfies $SDD_SSC 415]*/
	if (Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId < START_AUTH_ID_SERVICE_PROTOCOL)
	{
        /* Check if this is CAN traffic (AuthID 0x01...) which requires PN-based DTC check */
        if ((Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_CAN) &&
            (Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId < END_AUTH_ID_CAN))
        {
            /* CAN traffic: Check PN DTC_Allowed status */
            for(i=0; i< Ssc_RxMessage_Configuration[index].No_Of_PNs; i++ )
            {
                Ssc_RxMessage_Configuration[index].pRTE_FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed[i](&current_pc_dtc_allowed);

                /*[$Satisfies $SDD_SSC 422] [$Satisfies $SDD_SSC 416]*/
                if((current_pc_dtc_allowed == DTC_Allowed) ||
                        ((current_pc_dtc_allowed == DTC_Might_Be_Allowed) && (Ssc_PN_DTC_Enabled_Flags[index] == TRUE)))
                {
                    canSetDtc = TRUE;
                    break;
                }
            }
        }
        else
        {
            /* Non-CAN non-SOME/IP traffic (Ethernet / non-discoverable SOME/IP 0x04...):
             * Always allow DTC notification to SSFM regardless of PN status. */
            canSetDtc = TRUE;
        }

		Ssc_PN_DTC_Enabled_Flags[index] = canSetDtc;
	}
	else
	{
		/* Flag associated to this node already updated when receiving the VerificationStatusService notification.*/
        /*Different services can be contributing to this node index. It is calculated at runtime according to the message received.*/
        canSetDtc = Ssc_PN_DTC_Enabled_Flags[index];
	}
	return canSetDtc;
}
#endif

#if (Ssc_RID_04DC_Support == STD_ON)
/***********************************************************************************
 * Function name : RID_04DC_CheckMemoryBoundaries
 * Description   : This function checks if memory boundary are valid as configured or NOT
 * Parameter in  : StartMemory, EndMemory
 * Parameter out : none
 * Return value  : Std_ReturnType
 ************************************************************************************/
/* PRQA S 1532 2*/ /* This is an Utility function */
/*[$Satisfies $SDD_SSC 452][$Satisfies $SDD_SSC 464]*/
FUNC(Std_ReturnType, SUM_SSC_CODE) RID_04DC_CheckMemoryBoundaries(const uint8 *StartMemory,
																	const uint8 *EndMemory,
																	Dcm_NegativeResponseCodeType *ErrorCode)
{
	/* PRQA S 2981 1 */ /* The value of returned value might be never initialized from others, according to configuration */
	Std_ReturnType ret = E_NOT_OK;
	uint8 i;
	boolean in_default = FALSE;

/* Addition of start address and data size shall not cause overflow */
    if (EndMemory >= StartMemory)
    {
				/* Check Range */
    	/* PRQA S 2877 6*/ /* The number of default ranges is configurable */
        for (i = 0; i < SSC_NUMBER_DEFAULT_RANGES; i++)
        {
            if ((StartMemory >= Ssc_DefaultMemoryRanges[i].addressRangeStart)
            		&& (EndMemory <= Ssc_DefaultMemoryRanges[i].addressRangeEnd))
            {
                in_default = TRUE;
                *ErrorCode = DCM_E_CONDITIONSNOTCORRECT;
                ret = E_NOT_OK;
            }
        }

        if(!in_default)
        {
        	/* PRQA S 2877 6*/ /* The number of unlock ranges is configurable */
        	for (i = 0; i < SSC_NUMBER_UNLOCK_RANGES; i++)
        	{
        		if ((StartMemory >= Ssc_UnlockMemoryRanges[i].addressRangeStart)
        					&& (EndMemory <= Ssc_UnlockMemoryRanges[i].addressRangeEnd))
        		{
        			ret = E_OK;
        		}
        	}
        	/* PRQA S 2877 6 # This loop can be excuted more than one, depend on user configuration. */
        	for (i = 0; i < SSC_NUMBER_WHITELISTED_RANGES; i++)
        	{
        		if ((StartMemory >= Ssc_WhitelistedMemoryRanges[i].addressRangeStart)
        				&& (EndMemory <= Ssc_WhitelistedMemoryRanges[i].addressRangeEnd))
        		{
        			ret = E_OK;
        		}
        	}
			/* memoryAddress is NOT within Unlocked or Whitelisted range */
			if (E_NOT_OK == ret)
        	{
		    	*ErrorCode = DCM_E_REQUESTOUTOFRANGE;
        	}
        }
	}
    else
    {
    	/* memoryAddress and memorySize are NOT correct OR NOT supported in the current session */
    	*ErrorCode = DCM_E_REQUESTOUTOFRANGE;
		ret = E_NOT_OK;
    }

	return ret;
}

#endif

