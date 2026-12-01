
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
 * Description : File for managing Crypto Service Manager services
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
#include "Crypto_GeneralTypes.h"


/*
 ******************************************************************************
 * Data Variables
 ******************************************************************************
 */
/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_START_SEC_UNSEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/* Variable for storing MacVerify result - written by Security Stack on Host side */
/* PRQA S 3218 1*/ /* This variable is a secure one, therefore it shall be declared here */
static VAR(Crypto_VerifyResultType, SUM_SSC_APPL_DATA) macVerifyResult;
/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_STOP_SEC_UNSEC_CSM_HSM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/*
 ******************************************************************************
 * Internal Functions
 ******************************************************************************
 */static FUNC (boolean, SUM_SSC_CODE) Ssc_Csm_GeneralRetry(Std_ReturnType ret,
                                                         uint8* retry,
                                                         uint32 busyCode,
                                                         uint32 errorCode);
static FUNC (boolean, SUM_SSC_CODE) Ssc_Csm_GetIndexKSInMappingTable(uint8_a4 keySlot, uint8* index);

/******************************************************************************
 * Function name   : Ssc_Csm_RbSheLoadKeySlot
 * Description     : Function for handling synchronous Csm_RbSheLoadKeySlot
 *                   request.
 * Parameter in    : keyBuffer - buffer containing SHE key data (KSN|M1|M2|M3)
 * Parameter in    : keyBufferLength - byte length of the buffer containing the
 *                   SHE key data.
 * Parameter out   : resultBuffer - buffer for storing the M4 and M5 blocks of
 *                   the loaded SHE key.
 * Parameter inout : resultLength - result length in bytes. On calling this
 *                   function, it shall contain the size of resultBuffer. When
 *                   the request has finished, the actual length of the
 *                   returned M4 and M5 blocks shall be stored.
 * Parameter in    : retryTimes - number of retry attempts to be done in case
 *                   Csm returns CRYPTO_E_BUSY.
 * Return value    : TRUE if key was loaded successfully, FALSE otherwise
 *****************************************************************************/
/* PRQA S 1532 5 */ //Here for modularity
/* PRQA S 1503 5 */ //Called by others
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheLoadKeySlot(const uint8_a4* keyBuffer,
                                                     uint32 keyBufferLength,
                                                     uint8_a4* const resultBuffer,
                                                     uint32* const resultLength,
                                                     uint8 retryTimes)
{
    boolean success;
    uint8 index;

    success = Ssc_Csm_GetIndexKSInMappingTable(keyBuffer[0], &index);

    /* Load the new key into the slot */
    if (success == TRUE)
    {
        uint8 retry = retryTimes;

        /* [$Satisfies $SDD_SSC 360] */
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeyElementSet_fp(CRYPTO_KE_MAC_KEY,
                                                                                           keyBuffer,
                                                                                           keyBufferLength),
                                           &retry,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
     }

    /* Re-validate the slot */
    if (success == TRUE)
    {
        uint8 retry = retryTimes;
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeySetValid_fp(),
                                           &retry,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
    }

    /* Output the M4 and M5 proof blocks for the loaded key */
    if (success == TRUE)
    {
        uint8 retry = retryTimes;
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeyElementGet_fp(CRYPTO_KE_MAC_PROOF,
                                                                                           resultBuffer,
                                                                                           resultLength),
                                           &retry,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
    }

    return success;
}

/******************************************************************************
 * Function name   : Ssc_Csm_RbSheLoadKeySlotRamKey
 * Description     : Function for handling synchronous Csm_RbSheLoadKeySlot
 *                   request usign RAM_KEY.
 * Parameter in    : keyBuffer - buffer containing SHE key data (KSN|M1|M2|M3)
 * Parameter in    : keyBufferLength - byte length of the buffer containing the
 *                   SHE key data.
 * Parameter in    : retryTimes - number of retry attempts to be done in case
 *                   Csm returns CRYPTO_E_BUSY.
 * Return value    : TRUE if key was loaded successfully, FALSE otherwise
 *****************************************************************************/
 /* PRQA S 1532 1*/ /* This function is here for modularity*/
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheLoadKeySlotRamKey(const uint8_a4* keyBuffer,
                                                     uint32 keyBufferLength,
                                                     uint8 retryTimes)
{
    boolean success;
    uint8 index;

    success = Ssc_Csm_GetIndexKSInMappingTable(keyBuffer[0], &index);

    /* Load the new key into the slot */
    if (success == TRUE)
    {
        uint8 retry = retryTimes;
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeyElementSet_fp(CRYPTO_KE_MAC_KEY,
                                                                                           keyBuffer,
                                                                                           keyBufferLength),
                                           &retry,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
     }

    /* Re-validate the slot */
    if (success == TRUE)
    {
        uint8 retry = retryTimes;
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeySetValid_fp(),
                                           &retry,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
    }


    return success;
}

/******************************************************************************
 * Function name : Ssc_Csm_RbSheLoadPlainKey
 * Description   : Function for handling synchronous Csm_RbSheLoadPlainKey
 *                 request.
 * Parameter in  : keyBuffer - buffer containing the 16-byte plaintext key data
 * Parameter in  : keyBufferLength - byte length of the buffer containing the
 *                 16-byte plaintext key data.
 * Parameter in  : retryTimes - number of retry attempts to be done in case
 *                 Csm returns CRYPTO_E_BUSY.
 * Return value  : TRUE if plaintext key was loaded successfully into the
 *                 RAM_KEY slot, FALSE otherwise
 *****************************************************************************/
 /* PRQA S 1532 1*/ /* This function is here for modularity*/
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheLoadPlainKey(const uint8_a4* keyBuffer,
                                                      uint32 keyBufferLength,
                                                      uint8 retryTimes)
{
    boolean success;
    uint8 retry = retryTimes;
    uint8 index;

    success = Ssc_Csm_GetIndexKSInMappingTable(0u, &index);

    /* Load the new RAM key */
    if (success == TRUE)
    {
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeyElementSet_fp(CRYPTO_KE_MAC_KEY,
                                                                                       keyBuffer,
                                                                                       keyBufferLength),
                                       &retry,
                                       ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                       ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
    }

    /* Re-validate the RAM key */
    if (success == TRUE)
    {
        retry = retryTimes;
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeySetValid_fp(),
                                           &retry,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                           ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
    }

    return success;
}

/******************************************************************************
 * Function name   : Ssc_Csm_RbSheExportRamKey
 * Description     : Function for handling synchronous Csm_RbSheExportRamKey
 *                   request.
 * Parameter out   : resultBuffer - buffer for storing the M1,M2,M3,M4,M5
 *                   blocks of the exported SHE Key.
 * Parameter inout : resultLength - result length in bytes. On calling this
 *                   function, it shall contain the size of resultBuffer. When
 *                   the request has finished, the actual length of the
 *                   returned M1,M2,M3,M4,M5 blocks shall be stored.
 * Parameter in    : retryTimes - number of retry attempts to be done in case
 *                   Csm returns CRYPTO_E_BUSY.
 * Return value    : TRUE if RAM key was exported successfully, FALSE otherwise
 *****************************************************************************/
 /* PRQA S 1532 1 */ //Here for modularity
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RbSheExportRamKey(uint8_a4* const resultBuffer,
                                                      uint32* const resultLength,
                                                      uint8 retryTimes)
{
    boolean success;
    uint8 retry = retryTimes;
    uint32 m1m2m3m4m5ResultLength = *resultLength;
    uint8 index;

    success = Ssc_Csm_GetIndexKSInMappingTable(0u, &index);

    /* Output the M1-M2-M3-M4-M5 blocks for the RAM key */
    if (success == TRUE)
    {
        do {
            success = Ssc_Csm_GeneralRetry(Ssc_Csm_KeySlotIdMapping[index].Ssc_Csm_KeyElementGet_fp(CRYPTO_KE_MAC_KEY,
                                                                                       resultBuffer,
                                                                                       &m1m2m3m4m5ResultLength),
                                       &retry,
                                       ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY,
                                       ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR);
        } while ((success == FALSE) && (retry != 0u));
    }

    /* Report the length of the output buffer */
    if (success == TRUE)
    {
        *resultLength = m1m2m3m4m5ResultLength;
    }

    return success;
}



#if (Ssc_RID_04DB_Support == STD_ON) || (Ssc_RID_04DC_Support == STD_ON) || ((SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)&&(SSC_NUM_OF_MACT_ENTRIES > 0))
/*
 ******************************************************************************
 * Function name   : Ssc_Csm_Encrypt
 * Description     : Routine for handling data encryption.
 * Parameter in    : dataBuffer - Data to be encrypted.
 *                   dataLength - Length in bytes of the data to be encrypted.
 *                   retrytimes - Number of encrypt call retries.
 * Parameter out   : result - Data of the cipher (encrypted data).
 * Parameter inout : resultLength - Length in bytes of encrypted data.
 * Return value    : TRUE if the data has been encrypted successfully.
 ******************************************************************************
 */
/* PRQA S 1532 1 */ //Here for modularity
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_Encrypt(const uint8* dataBuffer,
                                            uint32 dataLength,
                                            uint8 * const result,
                                            uint32 * const resultLength,
                                            uint8 retrytimes)
{
    Std_ReturnType ret;
    boolean success = FALSE;
    uint8 retry = retrytimes;

    while ((success == FALSE) && (retry != 0u))
    {
        ret = Rte_Call_RP_SSC_CsmEncrypt_Encrypt(dataBuffer, dataLength, result, resultLength);
        success = Ssc_Csm_GeneralRetry(ret, &retry, ERR_SSC_CSM_ENCRYPT_BUSY, ERR_SSC_CSM_ENCRYPT_ERROR);
    }

    return success;
}


/*
 ******************************************************************************
 * Function name : Ssc_Csm_KeyElementManagement
 * Description   : Routine to set and valid the key elements for a Csm service.
 * Parameter in  : keyElementId - Identifier of the key element to be set.
 *                 keyPtr - Pointer to the data to be stored or processed as key element.
 *                 keyLength -Length in bytes of the key element data.
 * Return value  : TRUE if the key element has been properly set and validated.
 ******************************************************************************
 */
 /* PRQA S 1532 1 */ //Here for modularity
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_KeyElementManagement(uint32 keyElementId, const uint8* keyPtr, uint32 keyLength)
{
    boolean success = FALSE;

    /* Set and validate the key element (initVector) for Encrypt service */
    /* No errors setting the initialization vector */
    if (E_OK == Rte_Call_RP_SSC_CsmEncrypt_KeyManagement_KeyElementSet(keyElementId, keyPtr, keyLength))
    {
        /* Validate the key element just set */
        if (E_OK == Rte_Call_RP_SSC_CsmEncrypt_KeyManagement_KeySetValid())
        {
            success = TRUE;
        }
    }

    return success;
}
#endif

/***************************************************************************************
 * Function name   : Ssc_Csm_GetIndexKSInMappingTable
 * Description     : Get the index of the valid Key Slot number listed in mapping table.
 * Parameter in    : keySlot - the Key Slot number .
 * Return value    : index - The index of the valid Key Slot number listed in mapping table
 ***************************************************************************************/
static FUNC (boolean, SUM_SSC_CODE) Ssc_Csm_GetIndexKSInMappingTable(uint8_a4 keySlot, uint8* index)
{
    uint8 i;
    boolean result = FALSE;

    for (i = 0u; i < SSC_CSM_KEYSLOTID_MAPPING_SIZE; i++)
    {
        if (Ssc_Csm_KeySlotIdMapping[i].keySlotId == keySlot)
        {
            result = TRUE;
            *index = i;
            break;
        }
    }

    return result;
}

/*
 ******************************************************************************
 * Function name   : Ssc_Csm_Decrypt
 * Description     : Routine for handling data decryption.
 * Parameter in    : dataBuffer - Contains the data to be decrypted.
 *                   dataLength - Length in bytes of the data to be decrypted.
 *                   retrytimes - Number of encrypt call retries.
 * Parameter out   : resultBuffer - Data of the decrypted plaintext.
 * Parameter inout : resultLength - Length in bytes of the decrypted plaintext.
 * Return value    : TRUE if the data has been Decrypted successfully.
 ******************************************************************************
 */
/* PRQA S 1532 1 */ /* PRQA S 1503 1 */ /* Usage of this function may increase. */
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_Decrypt(const uint8* dataBuffer, /* Csm_DecryptDataType_{Crypto} */
                                            uint32 dataLength,
											uint8* const resultBuffer, /* Csm_DecryptResultType_{Crypto} */
                                            uint32 * const resultLength,
                                            uint8 retrytimes)
{
    Std_ReturnType ret;
    boolean success = FALSE;
    uint8 retry = retrytimes;

    while ((success == FALSE) && (retry != 0u))
    {
        ret = Rte_Call_RP_SSC_CsmDecrypt_Decrypt(dataBuffer, dataLength, resultBuffer, resultLength);
        success = Ssc_Csm_GeneralRetry(ret, &retry, ERR_SSC_CSM_DECRYPT_BUSY, ERR_SSC_CSM_DECRYPT_ERROR);
    }

    return success;
}


/******************************************************************************
 * Function name   : Ssc_Csm_RandomGenerate
 * Description     : Function for handling Csm_RandomGenerate request.
 * Parameter out   : resultBuffer - buffer storing the generated random number
 * Parameter inout : resultLength - result length in bytes. On calling this
 *                   function, it shall contain the number of random bytes,
 *                   which shall be stored to resultBuffer. When the request
 *                   has finished, the actual length of the returned value
 *                   shall be stored.
 * Parameter in    : retryTimes - number of retry attempts to be done in case
 *                   Csm returns CRYPTO_E_BUSY.
 * Return value    : TRUE if random number was generated successfully, FALSE
 *                   otherwise
 *****************************************************************************/
 /* PRQA S 1532 1 */ //Here for modularity
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_RandomGenerate(uint8* const resultBuffer,
                                                   uint32* const resultLength,
                                                   uint8 retryTimes)
{
    Std_ReturnType ret;
    boolean success = FALSE;
    uint8 retry = retryTimes;

    while ((FALSE == success) && (0u != retry))
    {
        ret = Rte_Call_RP_SSC_CsmRandomGenerate_RandomGenerate(resultBuffer, resultLength);
        success = Ssc_Csm_GeneralRetry(ret, &retry, ERR_SSC_CSM_RANDOMGENERATE_BUSY, ERR_SSC_CSM_RANDOMGENERATE_ERROR);
    }

    return success;
}

/******************************************************************************
 * Function name   : Ssc_Csm_GeneralRetry
 * Description     : Function for handling retry of any Csm service request.
 * Parameter in    : ret - return vale of last Csm service request.
 * Parameter inout : retry - number of retry attempts for the service request.
 *                   When the function returns, the actual number of remaining
 *                   retry attempts is returned.
 * Parameter in    : busyCode - error code passed to ErrorHook in case Csm
 *                   returns CRYPTO_E_BUSY when retry reached 0.
 * Parameter in    : errorCode - error code passed to ErrorHook in case Csm
 *                   returns any error value different from CRYPTO_E_BUSY.
 * Return value    : TRUE if Csm service request is executed successfully,
 *                   FALSE otherwise
 *****************************************************************************/
static FUNC (boolean, SUM_SSC_CODE) Ssc_Csm_GeneralRetry(Std_ReturnType ret,
                                                         uint8* retry,
                                                         uint32 busyCode,
                                                         uint32 errorCode)
{
    boolean success = FALSE;

    if (E_OK == ret)
    {
        success = TRUE;
    }
    /* [$Satisfies $SDD_SSC 132] [$Satisfies $SDD_SSC 147] */
    else if (SSC_CRYPTO_E_BUSY == ret)
    {
        if (0u != (*retry))
        {
            /* CSM is busy, do a delay and try again. */
            Ssc_external_time_delay(SSC_CSM_RETRY_RATE_IN_US);
            (*retry)--;
        }
        else
        {
            /* [$Satisfies $SDD_SSC 133] [$Satisfies $SDD_SSC 145] */
            Ssc_Internal_ErrorHook(busyCode, (uint32) ret);
        }
    }
    else
    {
        /* [$Satisfies $SDD_SSC 133] [$Satisfies $SDD_SSC 145] */
        Ssc_Internal_ErrorHook(errorCode, (uint32) ret);
        *retry = 0; /* Set retry to 0 to prevent retries in this scenario */
    }
    return success;
}

/*
 ******************************************************************************
 * Function name   : Ssc_Csm_MacGenerate
 * Description     : MAC Generation routine for SSC.
 *                   NOTE: The user of this function must ensure exclusive
 *                   access for this Csm service (i.e. based on this AUTOSAR
 *                   port usage).
 * Parameter in    : buff - Data for which the MAC should be computed.
 *                   length - Length in bytes of input data.
 *                   KeyID - Key used for the MacGeneration.
 *                   index - message index in Ssc_TxMessage_Configuration.
 *                   retrytimes - Number of MacGenerate call retries.
 * Parameter out:    macbuff - Pointer to the memory location where the MAC
 *                   will be stored.
 * Parameter inout : resultlength - Length in bytes of the buffer provided by
 *                   macbuff.
 * Return value    : TRUE if the MAC has been generated successfully.
 ******************************************************************************
 */
 /* PRQA S 1532 1 */ //This function is called by other processes.
FUNC(boolean, SUM_SSC_CODE) Ssc_Csm_MacGenerate(const uint8_a4* buff,
                                                uint32 length,
                                                uint8 KeyID,
                                                Ssc_message_index index, /* PRQA S 3206 3*/ /* This function will be used in other functions in non-protected project*/
                                                uint8_a4* macbuff,
                                                uint32* resultlength,
                                                uint8 retrytimes)
{
    Std_ReturnType ret;
    boolean success = FALSE;
    uint8 retry = retrytimes;

    switch(KeyID)
    {
    	case SSC_RAM_KEY:
    		//Only if Regional Key Provisioning is supported
			while ((success == FALSE) && (retry != 0u))
			{
				/* PRQA S 3469 1*/ /* Macros defined by the RTE*/
				ret = Rte_Call_RP_SSC_MacGenerate_RamKey_MacGenerate(buff, length, macbuff, resultlength);
				success = Ssc_Csm_GeneralRetry(ret, &retry, ERR_SSC_CSM_MACGEN_BUSY, ERR_SSC_CSM_MACGEN_ERROR);
			}
		break;

    	case SSC_UNLOCK_ECU_KEY:
			while ((success == FALSE) && (retry != 0u))
			{
				ret = Rte_Call_RP_SSC_MacGenerate_UnlockECUKey_MacGenerate(buff, length, macbuff, resultlength);
				success = Ssc_Csm_GeneralRetry(ret, &retry, ERR_SSC_CSM_MACGEN_BUSY, ERR_SSC_CSM_MACGEN_ERROR);
			}
        break;

    	default:
    		/*Nothing to do*/
        break;
    }

    return success;
}

/*
 ******************************************************************************
 * Function name : Ssc_Csm_MacVerify
 * Description   : MAC Verification routine for SSC.
 * Parameter in  : buff - Data for which the MAC should be verified.
 *                 length - Length in bytes of input data.
 *                 KeyID - Key used for the MacVerification.
 *                 index - message index in Ssc_RxMessage_Configuration.
 *                 macbuff - Pointer to MAC to be verified.
 *                 resultlength - Length in bits of the MAC to be verified.
 *                 retrytimes - Number of MacVerify call retries.
 * Return value  : MAC_VER_SUCCESS if the MAC has been verified successfully.
 ******************************************************************************
 */
 /* PRQA S 1532 1 */ //Here for modularity
FUNC(uint8, SUM_SSC_CODE) Ssc_Csm_MacVerify(const uint8_a4* buff,
                                              uint32 length,
                                              uint8 KeyID,
                                              Ssc_message_index index, /* PRQA S 3206 3*/ /* This function will be used in other functions in non-protected project*/
                                              const uint8_a4* macbuff,
                                              uint32 resultlength,
                                              uint8 retrytimes)
{
    Std_ReturnType ret;
    boolean success = FALSE;
    uint8 macverified = MAC_VER_FAIL_SECP_ERROR;
    uint8 retry = retrytimes;

    macVerifyResult = CRYPTO_E_VER_NOT_OK;

    if (KeyID == SSC_RAM_KEY)
    {
        while ((success == FALSE) && (retry != 0u))
        {
            ret = Rte_Call_RP_SSC_MacVerify_RamKey_MacVerify(buff, length, macbuff, resultlength, &macVerifyResult);
            success = Ssc_Csm_GeneralRetry(ret, &retry, ERR_SSC_CSM_MACVERIFY_BUSY, ERR_SSC_CSM_MACVERIFY_ERROR);
            /* Check if MAC Verified and no SECP error occurred*/
            if (success != FALSE)
            {
            	if(macVerifyResult == CRYPTO_E_VER_OK)
            	{
					/* Set return value to MAC_VER_SUCCESS */
					macverified = MAC_VER_SUCCESS;
            	}
            	else
            	{
            		/* Set return value to MAC_VER_FAIL_INV_KEY */
            		macverified = MAC_VER_FAIL_INV_KEY;
            	}
            }
        }
    }

    return macverified;
}
