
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

/*
 **********************************************************************************************************************
 * Includes
 **********************************************************************************************************************
 */
#ifndef SSC_H
#define SSC_H

#include "Sum_Ssc_Dcm_Cfg.h"

/*
 * NVM Shutdown Status Flag Value
 */
typedef uint32 Ssc_NVM_ShutdownStatusType;
#define SSC_NVM_SHUTDOWN_STATUS_SHUTDOWN      (0x5AA5A55Au)
#define SSC_NVM_SHUTDOWN_STATUS_NOTSHUTDOWN   (~0x5AA5A55Au)

/* Max counter value as defined in GB4002 */
#define SSC_MAXIMUM_TX_COUNTER_VALUE (0xFFFFFFFFFFFFFFFFu)

/*
 * ERROR Feedback
 * The following error codes are used to notify the application of a fatal SSC Error.
 */
/* ERROR Codes */
/* Any error code with fatal error bit set, should NOT return from ErrorHook */
#define ERR_SSC_FATAL_ERROR_BIT                (0x80000000u)

#define ERR_SSC_GENERAL                        (0x00000100u)
#define ERR_SSC_MODE_VAR_OUT_OF_RANGE       (ERR_SSC_GENERAL | 1u)
#define ERR_SSC_RTE_READ_ERROR              (ERR_SSC_GENERAL | 2u)
#define ERR_SSC_FNC_LENGTH_NOT_SUPPORTED    (ERR_SSC_FATAL_ERROR_BIT|ERR_SSC_GENERAL | 3u)
#define ERR_SSC_MAC_LENGTH_NOT_SUPPORTED    (ERR_SSC_FATAL_ERROR_BIT|ERR_SSC_GENERAL | 4u)
#define ERR_SSC_INDEX_ERROR                 (ERR_SSC_FATAL_ERROR_BIT|ERR_SSC_GENERAL | 5u)
#define ERR_SSC_CAL_TABLE_ERROR             (ERR_SSC_GENERAL | 6u)
#define ERR_SSC_CAL_TABLE_NOT_FOUND         (ERR_SSC_FATAL_ERROR_BIT|ERR_SSC_GENERAL | 7u)
#define ERR_SSC_AUTHORITATIVE_COUNTER_MAX_REACHED (ERR_SSC_GENERAL | 8u)
#define ERR_SSC_MAC_MSG_CAL_TABLE_ERROR           (ERR_SSC_GENERAL | 9u)
#define ERR_SSC_MAC_MSG_CAL_NOT_FOUND           (ERR_SSC_GENERAL | 10u)
#define ERR_SSC_CALCARC_PV_CS_CRC_ERROR         (ERR_SSC_GENERAL | 11u)
#define ERR_SSC_SBAT_VALIDATION_ERROR           (ERR_SSC_GENERAL | 12u)
#define ERR_SSC_DTC_U198C_8A_FAIL		            (ERR_SSC_GENERAL | 13u)

#define ERR_SSC_NVM_ERROR  (0x00000200u)
#define ERR_SSC_NVM_COUNTER_WRITE_FAIL                  	(ERR_SSC_NVM_ERROR | 1u)
#define ERR_SSC_NVM_SHUTDOWN_STATUS_WRITE_FAIL          	(ERR_SSC_NVM_ERROR | 3u)
#define ERR_SSC_NVM_ACTIVE_COUNTER_READ_FAIL            	(ERR_SSC_NVM_ERROR | 4u)
#define ERR_SSC_NVM_AUTH_COUNTER_READ_FAIL              	(ERR_SSC_NVM_ERROR | 5u)
#define ERR_SSC_NVM_SHUTDOWN_STATUS_READ_FAIL           	(ERR_SSC_NVM_ERROR | 6u)
#define ERR_SSC_NVM_ECUID_READ_FAIL                     	(ERR_SSC_NVM_ERROR | 4u)
#define ERR_SSC_NVM_ECUPROVISIONFLAG_READ_FAIL          	(ERR_SSC_NVM_ERROR | 5u)
#define ERR_SSC_NVM_KEYSLOTPROVISIONFLAGS_READ_FAIL     	(ERR_SSC_NVM_ERROR | 6u)
#define ERR_SSC_NVM_ECUPROVISIONFLAG_WRITE_FAIL         	(ERR_SSC_NVM_ERROR | 5u)
#define ERR_SSC_NVM_KEYSLOTPROVISIONFLAGS_WRITE_FAIL    	(ERR_SSC_NVM_ERROR | 6u)
#define ERR_SSC_NVM_INITIALREFLASHFLAG_READ_FAIL        	(ERR_SSC_NVM_ERROR | 7u)
#define ERR_SSC_NVM_INITIALSECURITYLEVELFLAG_READ_FAIL  	(ERR_SSC_NVM_ERROR | 8u)
#define ERR_SSC_NVM_INITIALSECURITYLEVELFLAG_WRITE_FAIL 	(ERR_SSC_NVM_ERROR | 9u)
#define ERR_SSC_NVM_ACTIVE_COUNTER_WRITE_NO_ACK            	(ERR_SSC_NVM_ERROR | 10u)
#define ERR_SSC_NVM_AUTH_COUNTER_WRITE_NO_ACK            	(ERR_SSC_NVM_ERROR | 11u)
#define ERR_SSC_NVM_SHUTDOWN_STATUS_WRITE_NO_ACK         	(ERR_SSC_NVM_ERROR | 12u)
#define ERR_SSC_NVM_INITIALREFLASHFLAG_WRITE_FAIL       	(ERR_SSC_NVM_ERROR | 13u)
#define ERR_SSC_NVM_ENCRYPTEDSESSIONKEY_WRITE_FAIL    		(ERR_SSC_NVM_ERROR | 14u)
#define ERR_SSC_NVM_ENCRYPTEDSESSIONKEY_FLAG_WRITE_FAIL    	(ERR_SSC_NVM_ERROR | 15u)
#define ERR_SSC_NVM_RPK_WRITE_FAIL          				(ERR_SSC_NVM_ERROR | 16u)
#define ERR_SSC_NVM_ADDITIONAL_AUTH_WRITE_FAIL          	(ERR_SSC_NVM_ERROR | 17u)

#define ERR_SSC_NVM_BACKOFFICESECURITYCOUNTER_WRITE_FAIL	(ERR_SSC_NVM_ERROR | 18u)
#define ERR_SSC_NVM_BACKOFFICESECURITYCOUNTER_READ_FAIL     (ERR_SSC_NVM_ERROR | 19u)

#define ERR_SSC_NVM_BOCFLAG_WRITE_FAIL                  	(ERR_SSC_NVM_ERROR | 20u)
#define ERR_SSC_NVM_SBAT_WRITE_FAIL                  	    (ERR_SSC_NVM_ERROR | 21u)
#define ERR_SSC_NVM_SBI_NEWSBAT_WRITE_FAIL                  (ERR_SSC_NVM_ERROR | 22u)
#define ERR_SSC_NVM_SBI_IGNITION_CNT_FAIL                  	(ERR_SSC_NVM_ERROR | 23u)
#define ERR_SSC_NVM_SBI_STORED_CNT_WRITE_FAIL               (ERR_SSC_NVM_ERROR | 24u)

#define ERR_SSC_NVM_RMEC_WRITE_FAIL                         (ERR_SSC_NVM_ERROR | 25u)

#define ERR_SSC_CSMERRORS (0x00000300u)
#define ERR_SSC_CSM_MACGEN_BUSY                     (ERR_SSC_CSMERRORS | 1u)
#define ERR_SSC_CSM_MACGEN_ERROR                    (ERR_SSC_CSMERRORS | 2u)
#define ERR_SSC_CSM_MACVERIFY_BUSY                  (ERR_SSC_CSMERRORS | 3u)
#define ERR_SSC_CSM_MACVERIFY_ERROR                 (ERR_SSC_CSMERRORS | 4u)
#define ERR_SSC_CSM_RBSHELOADKEYSLOT_BUSY           (ERR_SSC_CSMERRORS | 5u)
#define ERR_SSC_CSM_RBSHELOADKEYSLOT_ERROR          (ERR_SSC_CSMERRORS | 6u)
#define ERR_SSC_CSM_UNEXPECTED_MAC_SIZE             (ERR_SSC_CSMERRORS | 7u)
#define ERR_SSC_CSM_ENCRYPT_BUSY                 	(ERR_SSC_CSMERRORS | 8u)
#define ERR_SSC_CSM_ENCRYPT_ERROR                	(ERR_SSC_CSMERRORS | 9u)
#define ERR_SSC_CSM_RANDOMGENERATE_BUSY             (ERR_SSC_CSMERRORS | 10u)
#define ERR_SSC_CSM_RANDOMGENERATE_ERROR            (ERR_SSC_CSMERRORS | 11u)
#define ERR_SSC_CSM_RBSHEEXPORTRAMKEY_BUSY          (ERR_SSC_CSMERRORS | 12u)
#define ERR_SSC_CSM_RBSHEEXPORTRAMKEY_ERROR         (ERR_SSC_CSMERRORS | 13u)
#define ERR_SSC_CSM_RBSHELOADKEYSLOT_TIMEOUT        (ERR_SSC_CSMERRORS | 14u)
#define ERR_SSC_CSM_RBSHELOADKEYSLOTCALLBACK_ERROR  (ERR_SSC_CSMERRORS | 15u)
#define ERR_SSC_CSM_RBSHEEXPORTRAMKEY_TIMEOUT       (ERR_SSC_CSMERRORS | 16u)
#define ERR_SSC_CSM_RBSHEEXPORTRAMKEYCALLBACK_ERROR (ERR_SSC_CSMERRORS | 17u)
#define ERR_SSC_CSM_RBSHELOADPLAINKEY_BUSY          (ERR_SSC_CSMERRORS | 18u)
#define ERR_SSC_CSM_RBSHELOADPLAINKEY_ERROR         (ERR_SSC_CSMERRORS | 19u)
#define ERR_SSC_CSM_RBSHELOADPLAINKEY_TIMEOUT       (ERR_SSC_CSMERRORS | 20u)
#define ERR_SSC_CSM_RBSHELOADPLAINKEYCALLBACK_ERROR (ERR_SSC_CSMERRORS | 21u)
#define ERR_SSC_CSM_DECRYPT_BUSY                 	(ERR_SSC_CSMERRORS | 22u)
#define ERR_SSC_CSM_DECRYPT_ERROR                	(ERR_SSC_CSMERRORS | 23u)

#define ERR_SSC_CALERRORS (0x00000400u)
#define ERR_SSC_CAL_RANDOMGENERATEFAIL              (ERR_SSC_CALERRORS | 1u)
#define ERR_SSC_CAL_MACGENERATEFAIL                  (ERR_SSC_CALERRORS | 2u)
#define ERR_SSC_CAL_MACVERIFYFAIL                      (ERR_SSC_CALERRORS | 3u)
#define ERR_SSC_CAL_SYMKEYEXTRACTFAIL                 (ERR_SSC_CALERRORS | 4u)
#define ERR_SSC_CAL_SYMENCRYPTFAIL                    (ERR_SSC_CALERRORS | 5u)


/* ERROR Codes for U19A3 */
#define ERR_SSC_U19A3 (0x00000500u)
#define ERR_SSC_U19A3_SECP_IVMAS_CONFLICT				(ERR_SSC_U19A3 | 1u)
#define ERR_SSC_U19A3_SECP_NOKSS_CONFLICT				(ERR_SSC_U19A3 | 2u)
#define ERR_SSC_U19A3_SECP_NOKSS_INVALID				(ERR_SSC_U19A3 | 3u)
#define ERR_SSC_U19A3_DUPLICATED_AUTHENTICATION_ID		(ERR_SSC_U19A3 | 4u)
#define ERR_SSC_U19A3_INVALID_KEY_SLOT					(ERR_SSC_U19A3 | 5u)

/* ERROR Codes for U19A3_54 */
#define ERR_SSC_U19A3_54 (0x00000600u)
#define ERR_SSC_U19A3_54_SECP_KEY_EMPTY					(ERR_SSC_U19A3_54 | 1u)
#define ERR_SSC_U19A3_54_MEC_EKPSF_ZERO					(ERR_SSC_U19A3_54 | 2u)
#define ERR_SSC_U19A3_54_AUTHCOUNTER_INVALID			(ERR_SSC_U19A3_54 | 3u)

/* ERROR Codes for U198C_54 */
#define ERR_SSC_U198C_54 (0x00000700u)
#define ERR_SSC_U198C_54_MEC_APSRKPC_ZERO					(ERR_SSC_U198C_54 | 1u)
#define ERR_SSC_U198C_54_KP_KEYS_PROVISIONED_ZERO			(ERR_SSC_U198C_54 | 2u)

/* ERROR Codes for SBAT */
#define ERR_SSC_SBAT (0x00000800u)
#define ERR_SSC_SBAT_REGION_INFO_CNT_EXCEEDED               (ERR_SSC_SBAT | 1u)
#define ERR_SSC_SBAT_REGION_INFO_NOT_VALID                  (ERR_SSC_SBAT | 2u)


/* ERROR Codes for Async Bulk Mode. */
/* Error codes passed to Ssc_Internal_ErrorHook. */
#define SSC_ASYNC_ERROR    (0x00010000u)
#define SSC_ASYNC_ERROR_OPEN_HSM_SESSION   (SSC_ASYNC_ERROR|0x01u)  /* Cannot open a session with the HSM. */
#define SSC_ASYNC_ERROR_HSM_START_GENERATE (SSC_ASYNC_ERROR|0x02u)  /* A HSM call to start bulk MAC generation failed. */
#define SSC_ASYNC_ERROR_HSM_START_VERIFY   (SSC_ASYNC_ERROR|0x03u)  /* A HSM call to start bulk MAC verification failed. */
#define SSC_ASYNC_ERROR_HSM_CANCEL_JOB     (SSC_ASYNC_ERROR|0x04u)  /* A HSM call to cancel an operation failed. */
#define SSC_ASYNC_ERROR_HSM_COMPLETE_JOB   (SSC_ASYNC_ERROR|0x05u)  /* A HSM call to complete an operation failed. */
#define SSC_ASYNC_ERROR_HSM_KEY_LOAD       (SSC_ASYNC_ERROR|0x06u)  /* A HSM call to load a key failed. */
#define SSC_ASYNC_ERROR_HSM_CLOSE_SESSION  (SSC_ASYNC_ERROR|0x07u)  /* Close session failed. */

#define SSC_ASYNC_ERROR_PREPARE_JOB_CTX		(SSC_ASYNC_ERROR|0x08u)  /* Safe CMAC Extension: job preparation failed. */
#define SSC_ASYNC_ERROR_CALCULATE_HOST_DATA	(SSC_ASYNC_ERROR|0x09u)  /* Safe CMAC Extension: CS_HOST calculation failed. */
#define SSC_ASYNC_ERROR_SAFE_CMAC_VERIFY	(SSC_ASYNC_ERROR|0x10u)  /* Safe CMAC Extension: CMAC verification failed. */

/* Error codes above 0x0800 related to TX MAC Generation only */
#define SSC_ASYNC_ERROR_GENERATIONJOB_NOTCOMPLETE  (SSC_ASYNC_ERROR|0x0801u)

/* Error codes above 0x1000 related to RX MAC Verification only */
#define SSC_ASYNC_ERROR_VERIFYJOB_NOTCOMPLETE   (SSC_ASYNC_ERROR|0x1001u)  /* The MAC Verify didn't complete in 5ms. */
#define SSC_ASYNC_ERROR_MAC_VERIFICATION_FAILED (SSC_ASYNC_ERROR|0x1002u)  /* The MAC for a specific message did not verify */
#define SSC_ASYNC_ERROR_OUT_OF_SEQUENCE_DATA    (SSC_ASYNC_ERROR|0x1003u)  /* The MAC Verified and current message data are not in sync */
#define SSC_ASYNC_ERROR_MAC_GENERATION_FAILED   (SSC_ASYNC_ERROR|0x1004u)

/* These errors are fatal. If any of these error occur the system is badly broken and may
 * behave in unexpected ways. */
#define SSC_ASYNC_FATAL                    (ERR_SSC_FATAL_ERROR_BIT|SSC_ASYNC_ERROR|0x8000u)
#define SSC_ASYNC_FATAL_INVALID_KEY_ID     (ERR_SSC_FATAL_ERROR_BIT|SSC_ASYNC_FATAL | 0x01u)  /* A key ID read from calibration data is invalid. */
#define SSC_ASYNC_FATAL_INVALID_MAC_SIZE   (ERR_SSC_FATAL_ERROR_BIT|SSC_ASYNC_FATAL | 0x02u)  /* A MAC size read from calibration data is invalid. */
#define SSC_ASYNC_FATAL_INVALID_FCNT_SIZE  (ERR_SSC_FATAL_ERROR_BIT|SSC_ASYNC_FATAL | 0x03u)  /* A freshness counter size read from calibration data is invalid. */
#define SSC_ASYNC_FATAL_MSG_TOO_LONG       (ERR_SSC_FATAL_ERROR_BIT|SSC_ASYNC_FATAL | 0x04u)  /* A secure TX or RX message is too long - at most 4 bytes of signal data is allowed. */

#define MAC_VER_FAIL_INV_KEY 0u
#define MAC_VER_SUCCESS 1u
#define MAC_VER_FAIL_SECP_ERROR 2u

/*Length in bytes of Authetication ID*/
#ifndef SSC_SIZE_OF_MSGID
#define SSC_SIZE_OF_MSGID   (5u)
#endif

/***************************GLOBAL VARIABLE********************************/
typedef uint8 Ssc_AuthenticationIdType[SSC_SIZE_OF_MSGID];
/**************************************************************************/

extern void Ssc_external_time_delay(uint32 microseconds);


/*
This function needs to be called by the application just before NVM_WriteAll to commit all counters
to the ramblocks.
*/
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_ShutdownHook_Write_Counters(void);
/*
This function needs to be called by the application just before NVM_WriteAll to commit all Key Slot
Provision State (KSPS) Flags to the ramblocks.
*/
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_ShutdownHook_Write_KSPSFlags(void);

/*
This function needs to be called by the application during shutdown AFTER
all counters have been confirmed to be written to NVM.
*/
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_ShutdownHook_Write_ShutdownStatus(void);

/* [$Satisfies $SDD_SSC 301] */
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_Init(void);
/*
This function could be called by the user application to write all counters
to NvM for some user-specific situations.
*/
extern FUNC(void, SUM_SSC_CODE) Ssc_Main_WrapperNvMWrite_AllCounters(void);

/*
Callout function which is called by SecOC to get the CsmJobId that corresponds
to the Authentication ID (either SecOCDataID or Key Serial Number) for MacGenerate and MacVerify
*/
extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_GetCsmJobId(const Ssc_AuthenticationIdType Authentication_Id, uint32 * CsmJobId);

extern FUNC(void, SUM_SSC_IVNA_CODE) RE_SSC_Init(void);
#endif /* Sum_SSC_H */
