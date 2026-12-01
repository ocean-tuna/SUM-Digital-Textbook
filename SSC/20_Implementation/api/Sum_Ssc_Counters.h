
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
 * Description : Header for functions related to message anti-replay counters
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#ifndef SSC_COUNTER_H
#define SSC_COUNTER_H

#include "Sum_Ssc_Private.h"
#include "Sum_Ssc_Cfg.h"

/* [$Satisfies $SDD_SSC 539] */
typedef struct {
    unsigned int   MAC_Pass: 1;
    unsigned int   MAC_Fail: 1;
    boolean        HasSeenTentativeVerification: 1;
    boolean        Tentative_Valid:1;
    boolean        PN_Resync:1;
    uint8          FreshnessCounterLength;
    uint8          MacVerifyPass;
    uint8          authVerifyAttempts : 1;
} Ssc_Rxc_MessageState_type;

typedef struct{
  const uint64 secOCFreshnessValueId;
  uint8  syncronization_flag;
}PCSM_Syncronization;

typedef uint8 Ssc_Operational_Error;
/* GB4002 uses different names than GB8002, therefore, do a set of #define here to translate. */
#define Op_OK                                (SSC_ERR_NO_Event)
#define MAC_Active_Fail                      (SSC_ERR_MAC_Active)
#define MAC_Tentative_Fail_Active_Fail       (SSC_ERR_Tentative_Active)
#define Low_Counter_Sync                     (SSC_ERR_Low_Tentative)

/* Define that represent the numbers of the attempt of the MAC Verification coming from SecOC */
#define FIRST_ATTEMPT  0u
#define SECOND_ATTEMPT 1u
#define DEFAULT_VALUE  0u

#define SSC_TXMSG_INCREMENT_STATE_NONE    (0u)
#define SSC_TXMSG_INCREMENT_STATE_COMPLETE (1u)
#define SSC_TXMSG_INCREMENT_STATE_PENDING (2u)

/* To initailize accept window mask varibale where each variable holds 64 bit decided by its data type*/
#define MAX_ACCEPTANCE_WINDOW_SIZE 64U

/*******************************************************************************
  Internal
 *******************************************************************************/
extern FUNC(uint8, SUM_SSC_CODE) Ssc_get_Ssc_TxMsg_Increment_Counter_State(Ssc_message_index tx_message_index);
extern FUNC(void, SUM_SSC_CODE) Ssc_set_Ssc_TxMsg_Increment_Counter_State(Ssc_message_index tx_message_index, uint8 state);

extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_SetMessageStateauthVerifyAttempts(Ssc_message_index rx_message_index, uint8 state);
extern FUNC(Ssc_Rxc_MessageState_type, SUM_SSC_CODE) Ssc_Rxc_GetMessageState(Ssc_message_index rx_message_index);

extern FUNC(uint64, SUM_SSC_CODE) Ssc_Rxc_create_temporary_counter(Ssc_message_index rx_message_index, uint64 truncatedFreshnessValue);
extern FUNC(uint64, SUM_SSC_CODE) Ssc_Rxc_create_fallback_counter(Ssc_message_index rx_message_index, uint64 truncatedFreshnessValue);

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Counter_CheckReceivedCounter(Ssc_message_index index, uint64 receivedCounter);

#if (SSC_PN_ACTIVE_COUNTER_RESYNC == STD_ON)
/* The following function should be called whenever the PN is activated */
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_PN_active_counter_resync(Ssc_message_index rx_message_index);
#endif

/* The following functions have some critical section needs as they write 8 byte counter values, which are not guaranteed to be atomic. */
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_Verified(Ssc_message_index rx_message_index);
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_Failed(Ssc_message_index rx_message_index);
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_VerifiedOnFallback(Ssc_message_index rx_message_index);
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_FailedOnFallback(Ssc_message_index rx_message_index);
/* This must be called when a CounterSync occurs for a message  */
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_counter_sync(Ssc_message_index rx_message_index, uint64 value);

/* The following functions have some critical section needs as they write 8 byte counter values, which are not guaranteed to be atomic. */
extern FUNC(uint64, SUM_SSC_CODE) Ssc_Counter_GetActiveCounter(Ssc_message_index rx_message_index);
extern FUNC(uint64, SUM_SSC_CODE) Ssc_Counter_GetAuthCounter(Ssc_message_index tx_message_index);
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Counter_GetAuthCounter_Validity(Ssc_message_index tx_message_index);
#endif
/* This must be called when a message is sent. */
FUNC(uint64, SUM_SSC_CODE) Ssc_Counter_increment_authoritative_counter(Ssc_message_index tx_message_index);
#if (SSC_PCSM_NUMBER_PNS > 0u)
extern FUNC(Ssc_PCSM_SendCounter_Type, SUM_SSC_CODE) Ssc_PCSM_Get_PCSM_message_counter(Ssc_message_index tx_message_index);
#endif /* SSC_PCSM_NUMBER_PNS > 0u */
/*******************************************************************************
  API
 *******************************************************************************/

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* This must be called to initialize the Rxc */
extern FUNC(void, SUM_SSC_CODE) Ssc_Counter_Init(void);
#endif
/* This must be called when a key that might be associated with an authenticated message has been changed */
extern FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Counter_key_has_changed(uint8 keyslot);
/* This must be called during init to set the Active counter based on last NVM status */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
extern FUNC(void, SUM_SSC_CODE) Ssc_Counter_SetActiveCounterFromNVM(Ssc_message_index index, uint64 counter);
#endif

/* This must be called during init to set the Auth counter based on last NVM status */
extern FUNC(void, SUM_SSC_CODE) Ssc_Counter_SetAuthCounterFromNVM(Ssc_message_index index, uint64 counter);

/* This must be called when Ssc_query_verification_complete is true to notify the results */
extern FUNC(void, SUM_SSC_CODE) Ssc_Rxc_collect_verification_results(void);

/*******************************************************************************
  Callouts
 *******************************************************************************/

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/* Called to report that a message has been verified */
extern FUNC(void, SUM_SSC_CODE) Ssc_alert_verified(Ssc_message_index rx_message_index);

/* Called to report that a message has failed verification */
extern FUNC(void, SUM_SSC_CODE) Ssc_alert_not_verified(Ssc_message_index rx_message_index);

/* Called to report an operational failure */
extern FUNC(void, SUM_SSC_CODE) Ssc_report_operational_failure(Ssc_message_index rx_message_index, Ssc_Operational_Error err);
#endif

/*******************************************************************************
  Async Verifier API
 *******************************************************************************/
/* NOTE: These APIs are basically only used in the Async Bulk Mode. */

/* This is a call to the verifier to register a verification request */
extern FUNC(void, SUM_SSC_CODE) Ssc_queue_verification_request(Ssc_message_index rx_message_index, uint64 counter, uint64 fallback_counter, const uint8 *mac, const uint8 *payload);

/* This is a call to the verifier to tell it to start verifying registered requests */
extern FUNC(void, SUM_SSC_CODE) Ssc_start_verification(void);

/* This can be called after Ssc_start_verification to see if bulk job is complete */
extern FUNC(boolean, SUM_SSC_CODE) Ssc_query_verification_complete(void);

/* This can be called after Ssc_start_verification to 'tick' the bulk job */
extern FUNC(void, SUM_SSC_CODE) Ssc_tick_verifier(void);

/* This is a call to the verifier to ask it if verification succeeded on the main counter */
extern FUNC(boolean, SUM_SSC_CODE) Ssc_query_verified(Ssc_message_index rx_message_index);

/* This is a call to the verifier to ask it if verification succeeded on the fallback counter */
extern FUNC(boolean, SUM_SSC_CODE) Ssc_query_verified_fallback(Ssc_message_index rx_message_index);

extern FUNC(void, SUM_SSC_CODE) Ssc_UpdateAcceptanceWindow(uint32 Fvid_Index);

/*Function to Initialize acceptance window mask based window size.*/
extern  FUNC(void, SUM_SSC_CODE)Ssc_Initialize_acceptance_window_mask(void);

#endif /* SSC_COUNTER_H  */

