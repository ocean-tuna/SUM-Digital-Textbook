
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
 * Description : Module configuration header file for pre-compile configuration
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#ifndef Sum_SSC_CFG_H
#define Sum_SSC_CFG_H

#include "Rte_SUM_SSC_IVNA.h"
#include "ComStack_Cfg.h"
#include "Com.h"

#include "Sum_Ssc_Dcm_Cfg.h"

/***************************************************************************************************
 * Defines
 ***************************************************************************************************/
#define SSC_ALIGN __attribute__((aligned(4)))

#ifdef SSC_DEBUG_MODE
typedef unsigned char uint8_a4;
#else
typedef unsigned char uint8_a4 SSC_ALIGN;
#endif

/* 25769803776 is equal 0x0600000000 which is in range of Service Protocol */
#define START_AUTH_ID_SERVICE_PROTOCOL	(AuthenticationID_Type)25769803776u

/* CAN traffic AuthenticationId range: 0x0100000000 to 0x01FFFFFFFF */
#define START_AUTH_ID_CAN	(AuthenticationID_Type)4294967296u   /* 0x0100000000 */
#define END_AUTH_ID_CAN		(AuthenticationID_Type)8589934592u   /* 0x0200000000 */



/* Macro which enables/disables the ASYNC BULK MAC GENERATION */

#define SSC_COUNTER_SYNC_BY_ONE_MAC_VERIFICATION   STD_OFF


/* Macro which define the max lenght of the buffer for the plaintext generation 4DB/4DC */
#define Ssc_MAX_RESP_BUFFER_LEN_4DB_4DC (uint32)(4096u)



/* Macro which enables/disables RID 04DC */
#define Ssc_RID_04DC_Support   STD_ON


/* Macro for maximum allowable 0x04DC plaintext byte length */
#define Ssc_TEXT_BUFFER_MAX_LEN_FOR_04DC   (uint32)(4041u)


#define SSC_WHITELISTEDRANGE_SUPPORT STD_ON



typedef Dcm_StartDataIn_RID_04DB_EncryptedDIDRead_DcmDspStartRoutineInSignal_0Type Ssc_RID04DB_List_lengthType;





typedef Dcm_StartDataIn_RID_04DC_EncryptedMemoryRead_DcmDspStartRoutineInSignal_0Type Ssc_RID04DC_Address_lengthType;



#define SSC_ECUID_FROM_NVM STD_ON

/*Macro to define the length in bytes of the MAC of root public key hash*/
#define MAC_BYTE_LENGHT 16u

/*Macro to define the length in bytes of the RAM_KEY*/
#define RAM_KEY_LENGHT 16u

/*Macro to define the length in bytes of the root public key hash*/
#define ROOT_PUBLIC_KEY_HASH_BYTE_LENGHT 32u

/*Macro to define the length in bytes of the root public key hash*/
#define KEY_DERIVATION_FUNCTION_LENGHT 32u

/*Macro to define the number of retries for APSRKP-related MAC Generation*/
#define N_RETRIES 3u

/*Macro to define the number of retries for HMS RegionInfo validation*/
#define SSC_REGION_INFO_RETRY_CNT Rte_CData_PDD_SSC_RegionInfoRetryCnt()

/* Macro which enables/disables APSRKP support */
#define SSC_APSRKP_SUPPORT   STD_ON

/* Macro to define the whole length of records of root public key */
#define RID_0613_RPK_RECORDS_BYTE_LENGTH			153u

/*Macro to define the length in bytes of the regional root public key*/
#define REGIONAL_ROOT_PUBLIC_KEY_BYTE_LENGHT 256u

/*Macro to define the length in bytes of the default root public key*/
#define NUM_OF_DEFAULT_ROOT_PUBLIC_KEYS 15u

/*** START macros used for RID 0x0613 - Root Public Key Update ***/
/*Macro to define the length in bytes of the HOST MAC of root public key record*/
#define RID_0613_RPK_HOST_MAC_BYTE_LENGTH 			16u

/*Macro to define the length in bytes of the ECU ID in root update record */
#define RID_0613_RPK_ECU_ID_BYTE_LENGTH 			16u

/*Macro to define the length in bytes of the Record type in root update record */
#define RID_0613_RPK_RECORD_TYPE_BYTE_LENGTH 		2u

/*Macro to define the length in bytes of the Region in root update record */
#define RID_0613_RPK_REGION_BYTE_LENGTH 			1u

/*Macro to define the length in bytes of the Root update counter in root update record */
#define RID_0613_RPK_ROOT_UPDATE_CNT_BYTE_LENGTH 	4u

/*Macro to define the length in bytes of the Root and Verification data length in root update record */
#define RID_0613_RPK_ROOT_VER_DATA_BYTE_LENGTH 		2u

/*Macro to define the length in bytes of the Data buffer in root update record
* Data buffer totally 128 bytes include:
* New Root Public Key: 32 Bytes
* Root Signature: 64 Bytes
* MAC for HSM Authentication: 16 Bytes
* MAC for Host Authentication: 16 Bytes
*/
#define RID_0613_RPK_DATA_BUFFRT_BYTE_LENGTH		128u

/*
 * @brief RID 0x0613 input data type
 */

#define RootPublicKeyProgSessionRecordType  Dcm_StartDataIn_RID_0613_Root_Public_Key_Prog_Session_RecordType_InType

#define RootPublicKeyProgSessionRegion      Dcm_StartDataIn_RID_0613_Root_Public_Key_Prog_Session_Region_InType

#define RootPublicKeyProgSessionRootUpdateCnt  Dcm_StartDataIn_RID_0613_Root_Public_Key_Prog_Session_RootUpdateCnt_InType

#define RootPublicKeyProgSessionRootandVerificationDataLength Dcm_StartDataIn_RID_0613_Root_Public_Key_Prog_Session_RootandVerificationDataLength_InType
/**
 * @brief RID 0x0613 Ouput data type
 */
#define RootPublicKeyProgSessionRPuKUpdateStatus Dcm_StartDataOut_RID_0613_Root_Public_Key_Prog_Session_RPuKUpdateStatus_OutType

/*** END macros used for RID 0x0613 - Root Public Key Update ***/


/**
 * @addtogroup RID_0614
 * @{
 */

/**
 * @brief length of Back Office Security Counter
 */
#define BACK_OFFICE_SEC_CNTR_LEN_BYTES (4U)
/**
 * @brief RID 0x0614 input data type
 */
#define BackOfficeSecCounterType Dcm_StartDataIn_RID_0614_Back_Office_Security_Prog_Session_BackOfficeSecurityCounter_InType
/**
 * @brief RID 0x0614 Ouput data type
 */
#define BackOfficeSecCounterReqResponseType Dcm_StartDataOut_RID_0614_Back_Office_Security_Prog_Session_Status_OutType

#define RID_0614_ECUID_LENGTH  (16u)

/*** End RID 0x0614 Configuration dependency region ***/
/* Macro which enables/disables SBAT V2 support */

#define SSC_SBAT_V2_SUPPORT   STD_ON

/*Macro to define the length in bytes of the Back Office Security Counter in RID 0614 */
#define RID_0614_BACK_OFFICE_SEC_CNTR_BYTE_LENGTH		4u


/*Macro which enables/disables SBAT V1 support */
 
 #define SSC_SBAT_V1_SUPPORT	STD_OFF
 
/*Macro which enables/disables SBAT feature support */
 #define SSC_SBAT_SUPPORT	STD_ON
 
#define SSC_SECUREBOOT_SUPPORTED   STD_ON

/*Macro which indicates if APSRKP is supported */
#define SSC_APSRKP_SUPPORTED   STD_ON

/* Macro which enables/disables Additional Authentication of Soft Parts (RID 0x05F6) support */
#define SSC_ADDITIONAL_AUTH_SUPPORT   STD_ON

/*Macro for the integrated security peripheral*/
#define SSC_INTEGRATED_SECURITY_ENABLED	   STD_ON

/*! @brief  Number of Key Slot Number - CsmKey mappings in the Ssc_Csm_KeySlotIdMapping table include General Keys (2-NOKSS), RAM Key, Unlock Key and Master Key */
#define SSC_CSM_KEYSLOTID_MAPPING_SIZE  (10u)

#define SSC_MAIN_EXECUTION_RATE_IN_US (5000u)
#define SSC_PCSM_EXECUTION_RATE_IN_US SSC_MAIN_EXECUTION_RATE_IN_US
#define SSC_MAIN_EXECUTION_RATE_IN_MS SSC_MAIN_EXECUTION_RATE_IN_US / 1000u

#define SSC_TO_SSFM_UPDATE_TIMEOUT_IN_MS    (1000u) /* SSC to SSFM update period 1s */

/* [$Satisfies $SDD_SSC 103] */
#define SSC_UNLOCK_ECU_KEY      (1u)
#define SSC_RAM_KEY             (0u)
#define SSC_NUMBER_KEYSLOTS_SUPPORTED (100u)

#define SSC_PERMIT_EXECUTION_MASK  (254u)
#define SSC_DISABLEEXECUTION_MASK (0xBFu)
#define SSC_PERMITSHUTDOWN        (0xFFu)
#define SSC_MAX_SHUTDOWN_COUNT    (3u)
#define SSC_MIN_SHUTDOWN_COUNT    (0u)
/*Length in bytes of Authetication ID*/
#ifndef SSC_SIZE_OF_MSGID
#define SSC_SIZE_OF_MSGID   (5u)
#endif
/*Length in bytes of the freshness counter*/
#define SSC_SIZE_OF_COUNTER (8u)

/* These two types should be changed if MAC, or FNC is every required to be more than 32 bits. */
typedef uint32 Ssc_MAC_Type;
typedef uint32 Ssc_FNC_Type;

/* The number of bits in freshness counters. */
#define SSC_FCNT_MAX_BIT_SIZE_CAN    (32u)
#define SSC_FCNT_BIT_SIZE_CAN        (5u)

/*Threshold used only in case of full freshness counter included in the message payload*/
#define SSC_MAC_VERIFY_PASS_THRESHOLD (1u)



/*No of RX Secured Messages */
#define SSC_NUM_RX_SECURED_MESSAGES                 4u

/*No of TX Secured Messages */
#define SSC_NUM_TX_SECURED_MESSAGES                 3u

/*No of TX Secured Messages with Truncated FV */
#define SSC_NUM_TX_TRUNCATED_FV_SECURED_MESSAGES    1u

/*No of RX Secured Messages Service-Based*/
#define SSC_NUM_RX_SECURED_MESSAGES_SERVICEBASED    2u


/* TX message ids references*/
#define SSC_TxMessageId_Tx_HstVehPathParms_Prtctd  0u
#define SSC_TxMessageId_Tx_VehSpd_Prtctd  1u
#define SSC_TxMessageId_Node_Tx  2u

/* RX message ids references*/
#define SSC_RxMessageId_Rx_SrlDat250_Prtctd  0u
#define SSC_RxMessageId_Rx_LighthBulbo_Prtctd  1u
#define SSC_RxMessageId_Node_Rx  2u
#define SSC_RxMessageId_SscMessage_dummyRx  3u

typedef FUNC(Std_ReturnType, RTE_CODE)(*FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed)(SUM_PNC_DTC_AllowedType *const data);
extern CONST (FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed, RTE_CODE) SSC_PNC_DTC_Allowed_Rx_SrlDat250_Prtctd[1];
extern CONST (FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed, RTE_CODE) SSC_PNC_DTC_Allowed_Rx_LighthBulbo_Prtctd[1];

/* ENDIAN-ness definition for pack signal */
#define SSC_BIG_ENDIAN   0u
#define SSC_LITTLE_ENDIAN   1u

/*Number of services configured in SD (client and server services)*/
#define SSC_NUM_SD_SERVICES   13u
/* DID 0xE010 length size in byte(s)*/
#define SSC_DID_E010_LEN 1u
#define SSC_DID_E010_CONFIGURED STD_ON
/* Macro for check read function DID parameter*/
#define DID_E010_CHECKREADFUNC STD_ON
/*
** Define the number of retries to the CSM before giving up.
** Each retry will be done after SSC_CSM_RETRY_RATE_IN_US.
*/
#define SSC_CSM_RETRY_VALUE        (3u)

/*
** The rate of the CSM Retries.
*/
#define SSC_CSM_RETRY_RATE_IN_US (200u)

/*
** The timeout to apply during shutdown for NVM Write errors.
*/
#define SSC_NVM_WRITE_TIMEOUT_IN_MS (100u)

/*
 ******************************************************************************
 * RAM Guard
 ******************************************************************************
 */

#define SSC_UNLOCK_RAM()
#define SSC_LOCK_RAM()
#define SSC_WRITE_SECURE_RAM(var,value)\
    (var)=(value)


/*
 ******************************************************************************
 * Sync mechanism between SSC and SecOC for authoritative counter increment
 ******************************************************************************
 */
/* Required for CounterSync handling between sync generation and message send. */
extern boolean Ssc_Sync_PduUpdated[SSC_NUM_TX_SECURED_MESSAGES];

/*
 ******************************************************************************
 * PCSM re-sync mechanism items
 ******************************************************************************
 */

#define SSC_PCSM_SEND_TIMEOUT_Tx_VehSpd_Prtctd (4611686018427387904u)
typedef uint64 Ssc_PCSM_SendCounter_Type;

/* Define the number of PNs */
#define SSC_PCSM_NUMBER_PNS (0u)

/* Define the length of Encrypted Session Key */
#define ENCRYPTED_SESSION_KEY_LENGTH (uint32)(64u)

#define APSRKP_KEYSLOTNUMBER_THRESHOLD  130u

typedef uint8 Ssc_PN_MsgList_Type;

typedef struct
{
    P2FUNC(void, TYPEDEF, Ssc_Write_TransmittedPCSM) (P2CONST(boolean, AUTOMATIC, RTE_APPL_DATA) data);
    P2FUNC(void, TYPEDEF, Ssc_Read_TransmittedPCSM) (CONSTP2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) data);
} Ssc_PN_Tx_PSCM_InitStatus_Type;

typedef struct
{
    boolean (*Ssc_PduActive)(void);
    const Ssc_PN_MsgList_Type*  msglist;
    uint8 number_msgs;
    P2FUNC(void, TYPEDEF, Ssc_RteIrvWrite_TransmittedPCSM) (P2CONST(boolean, AUTOMATIC, RTE_APPL_DATA) data);
    P2FUNC(void, TYPEDEF, Ssc_RteIrvRead_TransmittedPCSM) (CONSTP2VAR(boolean, AUTOMATIC, RTE_APPL_DATA) data);
} Ssc_PN_Tx_Info_Type;

typedef struct
{
    boolean (*Ssc_PduActive)(void);
    const Ssc_PN_MsgList_Type*  msglist;
    uint8 number_msgs;
} Ssc_PN_Rx_Info_Type;



/******************************************************************************
 * Prototypes
 *****************************************************************************/
extern FUNC(boolean, SUM_SSC_CODE) Ssc_AtLeastOneActivePn_Tx_HstVehPathParms_Prtctd(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_AtLeastOneActivePn_Tx_VehSpd_Prtctd(void);

/*
 ******************************************************************************
 * PN reactivation counter sync... This is an EBCM only requirement, whereby, upon
 * a PN reativation, any PCSM message should be accepted.....
 ******************************************************************************
 */

#define SSC_PN_ACTIVE_COUNTER_RESYNC  (STD_OFF)
/* Macro for RID 0x200: Based on key count validation rules */

#define SSC_RID_0200_VALID   (STD_OFF)

/*
 ******************************************************************************
 * Configuration Typedefs. - For SSC Internal Use
 ******************************************************************************
 */
/* Pointer to function for DIAG_DisableNormalComm Interface API */
typedef P2FUNC(VAR(Std_ReturnType, AUTOMATIC), TYPEDEF, FP_Rte_Read_DIAG_DisableNormalComm)(CONSTP2VAR(SUM_DiagNormalCom_ModeType, AUTOMATIC, AUTOMATIC) data);

/* MACT Data Types */
#define SSC_NUM_OF_MACT_ENTRIES (7u)


typedef uint64 AuthenticationID_Type;

typedef uint64 FreshnessValueID_Type;

typedef uint8 CounterIdType[SSC_SIZE_OF_MSGID];

typedef P2FUNC(boolean, TYPEDEF, MACTEntryCDataType)(void);

typedef P2FUNC(uint8, TYPEDEF, Cdata_uint8_Type)(void);

typedef struct {
    MACTEntryCDataType   EntryEnabled;
    uint8                KeySlotNo;
} Ssc_MACTVariableFieldsType;

typedef struct {
	uint8								VariableFieldsNumber;
	const Ssc_MACTVariableFieldsType*	VariableFields;
} Ssc_MACTVariableFieldsCollectionType;


typedef struct {
    AuthenticationID_Type					AuthenticationId;
	/* Interpreted as the truncated Freshness Value length by Ssc_Rxc_create_temporary_counter(). */
    uint8									FcntLen;
    CounterIdType							CounterId;
    uint8									SecurityFlags;
	Ssc_MACTVariableFieldsCollectionType	VariableFieldsCollection;
	boolean									AcceptanceWindow_Support;
} Ssc_MACTEntryType;

typedef struct {
    uint16 NumEntries;
    Ssc_MACTEntryType Entries[SSC_NUM_OF_MACT_ENTRIES];
} Ssc_MACTType;

extern const Ssc_MACTType Ssc_Message_Configuration_Table;


#define SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH 1u
extern const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH];
#define SSC_NUM_OF_MACT_SUBENTRIES_Tx_Secured_HstVehPathParms_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH 1u
extern const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Tx_Secured_HstVehPathParms_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Tx_Secured_HstVehPathParms_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH];
#define SSC_NUM_OF_MACT_SUBENTRIES_Tx_Secured_VehSpd_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH 1u
extern const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Tx_Secured_VehSpd_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Tx_Secured_VehSpd_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH];
#define SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH 1u
extern const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH];

#define SSC_NUM_OF_MACT_SUBENTRIES_Node_Tx 1u
extern const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Node_Tx[SSC_NUM_OF_MACT_SUBENTRIES_Node_Tx];
#define SSC_NUM_OF_MACT_SUBENTRIES_Node_Rx 1u
extern const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Node_Rx[SSC_NUM_OF_MACT_SUBENTRIES_Node_Rx];
#define SSC_NUM_OF_MACT_SUBENTRIES_SscMessage_dummyRx 1u
extern const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_SscMessage_dummyRx[SSC_NUM_OF_MACT_SUBENTRIES_SscMessage_dummyRx];


typedef struct {
    boolean MessageTx;
    uint16 MessageIndex;
} Ssc_MACT_MessageConfigurationType;

extern const Ssc_MACT_MessageConfigurationType Ssc_MACT_MessageConfiguration[SSC_NUM_OF_MACT_ENTRIES];

/* MAC_MSG_CAL Table definitions */
typedef uint8 MSG_MAC_STATUS_Type;

typedef struct
{
    AuthenticationID_Type AuthenticationMessageId;
    Cdata_uint8_Type get_MSG_MAC_STATUS;
} MAC_MSG_CAL_Entry_Type;

/* [$Satisfies $SDD_SSC 433] */
typedef struct
{
    uint16 NumAuthMessages;
    MAC_MSG_CAL_Entry_Type MAC_MSG_CAL_Entry[(SSC_NUM_RX_SECURED_MESSAGES+SSC_NUM_TX_SECURED_MESSAGES)];
} MAC_MSG_CAL_Table_Type;

extern const MAC_MSG_CAL_Table_Type MAC_MSG_CAL;

typedef struct
{
    /* Pointer to the RAM block */
    P2VAR(uint8, TYPEDEF, RTE_APPL_DATA) NvmRamBlock;
    /* Function pointer to the NvM_GetErrorStatus RTE API */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_RteCallNvmGetErrorStatus_fp) (CONSTP2VAR(NvM_RequestResultType, AUTOMATIC, RTE_APPL_DATA) RequestResultPtr);
    /* Function pointer to the NvM_SetRamBlockStatus RTE API */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_RteCallNvmSetRamBlockStatus_fp) (VAR(boolean, AUTOMATIC) BlockChanged);
    /* Function pointer to the NvM_WriteBlock RTE API */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_RteCallNvmWriteBlock_fp) (VAR(NvM_Rb_ConstVoidPtr, AUTOMATIC) SrcPtr);
} Ssc_GenericNvmAccessType;

typedef struct
{
    /*Freshness Velue ID */
    FreshnessValueID_Type SecOC_FreshnessValueId;
    /* RAM block pointer of the Counter in NvM block */
    uint8 * CounterNvmBlockptr;
    /* Function Pointer to the RTE Read API of the port providing SSM_C_Disable_<MessageIPDU> */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_RteReadSsmCDisable_MessagePdu_fp) (CONSTP2VAR(boolean, AUTOMATIC, RTE_APPL_DATA));
    /* Function Pointer to check Pn availability */
    P2FUNC(boolean, TYPEDEF, Ssc_AtLeastOneActivePn_fp)(void);
    /* Function Pointer to the CounterSync RTE Write API */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_FPRteWriteTxCounterSync) (VAR(uint64, AUTOMATIC) data);
    /* Transmission rate of the PCSM associated to this message */
    Ssc_PCSM_SendCounter_Type Ssc_PCSM_sendcounter_timeout;
    /* MACT entry corresponding to the message */
    const Ssc_MACTEntryType *Ssc_MACTEntry;
    /* PDU ID of the PCSM associated to this message*/
    PduIdType Ssc_PCSM_pduid;
    /* CsmJobId for the MacGenerate CsmJob related to the message key slot number*/
    uint32 MacGenerate_CsmJobId;
} Ssc_TxMessageConfig_Type;

/* [$Satisfies $SDD_SSC 438] */
typedef struct
{
	/* Function Pointer to the E_KeySlotVerify RTE Send API */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_RteSendEKeySlotVerify_fp) (VAR(boolean, AUTOMATIC));
    /* CsmJobId for the MacVerify CsmJob related to the message key slot number*/
    uint32 MacVerify_CsmJobId;
} Ssc_RxMessageConfig_SubConfig_Type;

typedef struct
{
	uint8 										numberOfSubConfigs;
	const Ssc_RxMessageConfig_SubConfig_Type*	subConfigs;
} Ssc_RxMessageConfig_SubConfigCollection_Type;

typedef struct
{
    /*Freshness Velue ID */
    FreshnessValueID_Type SecOC_FreshnessValueId;
    /* Function Pointer to the SSC_E_SecureMessageMonitoringEvents RTE Write API */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_FPRteWriteESOH) (VAR(SOHMonitor_E_ErrorEvent_Type, AUTOMATIC));
    /* RAM block pointer of the Counter in NvM block */
    uint8 * CounterNvmBlockptr;
    /* MACT entry corresponding to the message */
    const Ssc_MACTEntryType *Ssc_MACTEntry;
    /* Number of PNs for this message */
    uint8 No_Of_PNs;
    /* Pointer to array for DTC_Allowed<n> */
    P2CONST(FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed, TYPEDEF, RTE_CODE) pRTE_FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed;
	/* SubConfigCollection */ /* [$Satisfies $SDD_SSC 438] */
	Ssc_RxMessageConfig_SubConfigCollection_Type SubConfigCollection;
    /* Function Pointer to the status of MAC Verification Disabled by development-only calibration, RTE Write API */
    P2FUNC(Std_ReturnType, RTE_CODE, Ssc_FPRteMsgAuthBypassed) (VAR(boolean, AUTOMATIC));
} Ssc_RxMessageConfig_Type;


typedef struct
{
    /*ServiceId configured in SD*/
    uint16 ServiceId;
    /*dtcAllowed provided by SPM */
    boolean SPM_DTC_allowed;
} Ssc_ServiceInfo_Type;

/*
 ******************************************************************************
 * Configurations for Acceptance Window.
 ******************************************************************************
 */
typedef struct
{
    FreshnessValueID_Type SecOC_FreshnessValueId;
    uint8 SecOC_RxAcceptanceWindow;
    uint64 HighestFVSeen;
    uint64 SecOC_RxAcceptanceWindowMaskVal[2U];

} Ssc_AWFreshnessValueInfo_Type;

/*
 ******************************************************************************
 * Externed DataStructures - For SSC Internal Use
 ******************************************************************************
 */

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_SBI_NewSBAT_Block_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_SBI_IgnitionCounter_Block_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_SBIBO_Counter_Block_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_SBI_StoreCounter_Block_RamBlockPtr ;


/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_SBIBOSecCounterValid_Flag_RamBlockPtr;
/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_NVM_KEY_NBID_RamBlockPtr;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_SBAT_RamBlockPtr;
/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_ECU_Provision_State_Flag_RamBlockPtr;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_ShutdownStateBlock_RamBlockPtr;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Key_Slot_Provision_State_Flag_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_InitialSecurityLevelPassed_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_InitialReflashFlag_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const NvM_ecuId_RamBlockPtr;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_CountersBlock_RamBlockPtr;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_Encrypted_Session_Key_RamBlockPtr;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_Encrypted_Session_Key_Flag_RamBlockPtr;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_Root_Update_Record_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_Nvm_AddlAuth_Flag_RamBlockPtr ;

/* PRQA S 1504 1# This object can be used in other translation units and is defined here for template needs */
extern uint8 * const SSC_NVM_RMEC_RamBlockPtr ;
extern const Ssc_GenericNvmAccessType Ssc_NVMShutdownStatus_FP;
extern const Ssc_GenericNvmAccessType Ssc_NVMKeySlotProvisionFlags_FP;
extern const Ssc_GenericNvmAccessType Ssc_NVMECUProvisionStateFlag_FP;
extern const Ssc_GenericNvmAccessType ssc_NVMCountersBlock_FP;

extern const Ssc_GenericNvmAccessType SSC_NVM_RPuKBlock_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_AddlAuth_Block_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_SBAT_Block_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_KEY_NBID_Block_FP;

extern const Ssc_GenericNvmAccessType SSC_NVMEncryptedSessionKey_FP;
extern const Ssc_GenericNvmAccessType SSC_NVMIsEncryptedSessionKeyWritten_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_SBIBOSecCounterValid_Block_FP;
extern const Ssc_GenericNvmAccessType Ssc_NVMECUID_FP;
extern const Ssc_GenericNvmAccessType Ssc_NVMInitialSecurityLevelPassed_FP;
extern const Ssc_GenericNvmAccessType Ssc_NVMInitialReflashFlag_FP;

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
extern const Ssc_TxMessageConfig_Type Ssc_TxMessage_Configuration[SSC_NUM_TX_SECURED_MESSAGES];
#endif

extern const Ssc_RxMessageConfig_Type Ssc_RxMessage_Configuration[SSC_NUM_RX_SECURED_MESSAGES];

/* [$Satisfies $SDD_SSC 438] */
extern const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH];
extern const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH];

extern const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_Node_Rx[SSC_NUM_OF_MACT_SUBENTRIES_Node_Rx];
extern const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_SscMessage_dummyRx[SSC_NUM_OF_MACT_SUBENTRIES_SscMessage_dummyRx];

extern boolean Ssc_PN_DTC_Enabled_Flags[SSC_NUM_RX_SECURED_MESSAGES];

extern FUNC(boolean, SUM_SSC_CODE) VehSpd_PCSM_IpduCallout(PduIdType id, PduInfoType * ptr);
extern FUNC(void, SUM_SSC_CODE) VehSpd_PCSM_NotificationCallback(void);




/*Functions to return the value of the message MSG_MAC_STATUS parameter.*/
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Tx_HstVehPathParms_Prtctd(void);
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Tx_VehSpd_Prtctd(void);
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Node_Tx(void);

/* [$Satisfies $SDD_SSC 438] */
/*Functions to return the value of the message MSG_MAC_STATUS parameter.*/
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Rx_SrlDat250_Prtctd(void);
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Rx_LighthBulbo_Prtctd(void);
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Node_Rx(void);
extern FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_SscMessage_dummyRx(void);

extern Ssc_ServiceInfo_Type Ssc_SDService_Configuration[SSC_NUM_SD_SERVICES];

extern Ssc_AWFreshnessValueInfo_Type Ssc_RxServiceMsg_RecordHighestFVSeen_Config[SSC_NUM_RX_SECURED_MESSAGES_SERVICEBASED];

/*
 ******************************************************************************
 * Configurations for Key Provisioning.
 ******************************************************************************
 */

#define SSC_ENTER_CS_RXCOUNTERS() Rte_Enter_Ea_Ssc_RxCounter()
#define SSC_EXIT_CS_RXCOUNTERS()  Rte_Exit_Ea_Ssc_RxCounter()

#define SSC_ENTER_CS_TXCOUNTERS() Rte_Enter_EA_Ssc_TxCounter()
#define SSC_EXIT_CS_TXCOUNTERS()  Rte_Exit_EA_Ssc_TxCounter()

/*
 ******************************************************************************
 * Configurations that are "calibratible"
 * for now, these are #defines, however, they should be made into const data.  TBD
 * See Table 7.7.2 in GB8002
 ******************************************************************************
 */
/* Make const is calibratible. User responsible to set to 0 */
#define SSC_MAC_OPS_CAL_DEV_ONLY_CAL_ALLOWED   (0x45u)
#define SSC_MSG_MAC_STATUS_BYPASS              (0x35u)
#define SSC_C_KeyProvisionBusy_RetryCount 3
#define SSC_C_EcuUnlock_RetryCount   (3u) /* TBD add to Paramdef. */

/* Macro which enables/disables the availability of In Vehicle Message Authentication supported */
#define SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED   STD_ON


#define SSC_KEYSLOT_PROVISION_FLAG_DEFAULT (1)



#define SSC_ECU_PROVISION_FLAG_DEFAULT (0)

#define SSC_GHSM_SP_CMD_STATE_FREE                      (0x00U) /* The HSM is free, i.e., it does not have any LLSI scheduled jobs. */
#define SSC_GHSM_SP_CMD_STATE_BUSY_OK                   (0x01U) /* Command is being processed, but is not yet complete. */
#define SSC_GHSM_SP_CMD_STATE_TIMEOUT                   (0x02U) /* HSM did not respond within the expected time. */
#define SSC_GHSM_SP_CMD_STATE_COMPLETE                  (0x03U) /* Command is complete. */
#define SSC_GHSM_SP_CMD_STATE_HOST_PROG_ACTIVE          (0x04U) /* HSM is in Host Programming Active Mode. */
#define SSC_GHSM_SP_CMD_STATE_FAIL                      (0x05U) /* Unable to process command because the HSM is busy. */
#define SSC_GHSM_SP_CMD_STATE_UNINITIALIZED             (0x06U) /* HSM is not initialized. */
#define SSC_GHSM_SP_CMD_STATE_FSKA_ALREADY_INITIALIZED  (0x07U) /* Unable to process command because region info is already initialized */
#define SSC_GHSM_SP_CMD_STATE_FSKA_UNINITIALIZED        (0x08U) /* Unable to process command HSM is not regionalized*/
#define SSC_GHSM_SP_CMD_STATE_INVALID_DATA              (0x09U) /* Unable to process command because given data is invalid*/
#define SSC_GHSM_SP_VALID_STATUS                        (0x0080)
#define SSC_GHSM_SP_ERR_HSM_TIMEOUT                     (0x0305)

#define SSC_GHSM_SP_INIT_RESULT_OK            	(1)
#define SSC_GHSM_SP_INIT_RESULT_NOK         	(0)
#define SSC_GHSM_SP_PROCESS_COMPLETION      	(1)
#define SSC_GHSM_SP_PROCESS_INCOMPLETED			(0)
#define SSC_TIMER_50000US_LIMIT                	(50000u)

/* Number of communication channels that have to be checked prior to executing RIDs 200, 204, 205, 272, 3D9 */
#define SSC_NUMBER_CHANNELS (2U)
extern CONST (FP_Rte_Read_DIAG_DisableNormalComm, SUM_SSC_CODE) Ssc_DisableNormalComm_Channels[SSC_NUMBER_CHANNELS];

/* Size of the array storing Key Slot Provision State Flags. */
#define SSC_KSPS_FLAGS_BYTE_SIZE (32u)
/* Bit mask array for KSPS Flags based on NOKSS */
extern const uint8 Ssc_Key_Slot_Provision_All_Keys_Mask[SSC_KSPS_FLAGS_BYTE_SIZE];



#define SSC_NUMBER_DEFAULT_RANGES (1u)
#define SSC_NUMBER_UNLOCK_RANGES (1u)
#define SSC_NUMBER_WHITELISTED_RANGES (1u)

typedef struct
{
    uint8 * addressRangeStart;
    uint8 * addressRangeEnd;
} Ssc_AddressRange_Type;

extern const Ssc_AddressRange_Type Ssc_DefaultMemoryRanges[SSC_NUMBER_DEFAULT_RANGES];

extern const Ssc_AddressRange_Type Ssc_UnlockMemoryRanges[SSC_NUMBER_UNLOCK_RANGES];

extern const Ssc_AddressRange_Type Ssc_WhitelistedMemoryRanges[SSC_NUMBER_WHITELISTED_RANGES];

/* [$Satisfies $CYS2320 $ID 2519816, 2519817, 358298] CysInfoBlock size configuration */
/* Reserved field sizes are determined by Ssc_Microcontrollers_Flash_Page_Size parameter */
typedef struct {
	uint8	RPuk[256];
	uint8	Region;
	uint8	RPuk_update_count[4];
	uint8	ECU_ID[16];
	uint8	ECU_ID_Extension[16];
	uint8	MAC1[16];
	uint8	MAC2[16];
	uint8	Reserved1[187];
	uint8	Region_Info_Valid;
	uint8	Reserved2[255];
} Ssc_CysRegionInfo_Type;

typedef struct {
	uint8	KPKey_M1M3_R[64];
	uint8	KPKey_M1M3_R1[64];
	uint8	KPKey_M1M3_R2[64];
	uint8	KPKey_M1M3_R3[64];
} ProvisionKeySet_Type;

typedef struct {
	ProvisionKeySet_Type	ProvisionKeySet_Slot1;
	ProvisionKeySet_Type	ProvisionKeySet_Slot2;
	ProvisionKeySet_Type	ProvisionKeySet_Slot3;
	ProvisionKeySet_Type	ProvisionKeySet_Slot4;
	uint8					KP_UID[16];
	uint8					Reserved3[240];
	uint8					KP_Key_Info_valid;
	uint8					Reserved4[255];
} Ssc_KPKeyInfo_Type;

typedef struct
{
	Ssc_CysRegionInfo_Type	CysRegionInfo;
	Ssc_KPKeyInfo_Type		KPKeyInfo;
} Ssc_CysInfoBlock_Type;

/*APSRKP: Variables containing the start memory address of CysInfoBlocks and APSRKP Boot Info Block Default Root Public Key Region0*/
#define CysInfoBlockA_Adress (0x00002000u)
#define CysInfoBlockB_Adress (0x00004000u)
#define DefaultRootPublicKeyRegion0_Adress (0x00100000u)

typedef struct
{
    Ssc_CysInfoBlock_Type * CysInfoBlockA;
    Ssc_CysInfoBlock_Type * CysInfoBlockB;
	uint8 * DefaultRootPublicKeyRegion0;
} Ssc_APSRKP_StartAddress_Type;

extern const volatile Ssc_APSRKP_StartAddress_Type Ssc_APSRKP_StartMemoryAddress;
typedef struct{
  uint32 Start;
  uint32 Size;
} Ssc_RegionType;

typedef struct{
  uint16 NumberOfApplicationRegions;
  Ssc_RegionType Regions[1];
} Ssc_ApplicationSpaceType;

typedef struct{
  uint16 NumberOfCalibrationRegions;

  Ssc_RegionType Regions[1];

} Ssc_CalibationSpaceType;

typedef struct
{

  uint8 SubjectName[16];
  uint8 EcuName[8];
  uint16 BCID;
  Ssc_ApplicationSpaceType ApplicationSpace;
  Ssc_CalibationSpaceType CalibrationSpace;
  uint8 Dls[2];
  uint32 HexPartNumber;

  uint8 BitDifferenceTimerTimeOut;
  uint8 NumberOfProtectedCalPartitions;

  uint16 BlSpblCid;
  Ssc_RegionType PeripheralRegionInfo;
  uint8 DSA;
  uint8 EcuIDRegionalized[16];
  uint8 DefaultRegionalizedRootPublicKey0[256];
  uint8 DefaultRegionalizedRootPublicKey1[256];
  uint8 DefaultRegionalizedRootPublicKey2[256];
  uint8 DefaultRegionalizedRootPublicKey3[256];
  uint8 DefaultRegionalizedRootPublicKey4[256];
  uint8 DefaultRegionalizedRootPublicKey5[256];
  uint8 DefaultRegionalizedRootPublicKey6[256];
  uint8 DefaultRegionalizedRootPublicKey7[256];
  uint8 DefaultRegionalizedRootPublicKey8[256];
  uint8 DefaultRegionalizedRootPublicKey9[256];
  uint8 DefaultRegionalizedRootPublicKey10[256];
  uint8 DefaultRegionalizedRootPublicKey11[256];
  uint8 DefaultRegionalizedRootPublicKey12[256];
  uint8 DefaultRegionalizedRootPublicKey13[256];
  uint8 DefaultRegionalizedRootPublicKey14[256];

} Ssc_BootInfoBlock_Type;

/*SBAT: Variables containing the start memory address of BootInfoBlock*/
#define BootInfoBlock_Adress (0x00006000u)
typedef struct
{
    Ssc_BootInfoBlock_Type * BootInfoBlock;
} Ssc_BootInfoBlock_StartAddress_Type;

extern const volatile Ssc_BootInfoBlock_StartAddress_Type Ssc_BootInfoBlock_StartMemoryAddress;
/* external linkage to RAM block for SBATv2 data addresses */
extern const Ssc_GenericNvmAccessType SSC_NVM_SBIIgnitionCount_Block_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_SBIStoreCount_Block_FP;
extern const Ssc_GenericNvmAccessType SSC_NVM_SBINewSBAT_Block_FP;
extern const Ssc_GenericNvmAccessType ssc_NVM_SBIBO_Counter_Block_FP;

extern const Ssc_GenericNvmAccessType SSC_NVM_RMEC_Block_FP;
/* PRQA S 3218 15 */ /* This table is currently being used only by a single function, but it might get expanded in the future to contain more data about Key Slots */
/*!
 * @brief   Table for mapping GM global B key IDs (Key Slot Number) to CMS key to get proper port for KeyElementSet, KeyElementGet and KeySetValid
 */
typedef struct {
    uint8_a4 keySlotId;  /**< GM global key ID */
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_Csm_KeyElementSet_fp) (VAR(uint32, AUTOMATIC) keyElementId,
                                                               P2CONST(uint8, AUTOMATIC, RTE_APPL_DATA) keyElement,
                                                               VAR(uint32, AUTOMATIC) keyElementLength);
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_Csm_KeyElementGet_fp) (VAR(uint32, AUTOMATIC) keyElementId,
                                                               P2VAR(uint8, AUTOMATIC, RTE_APPL_DATA) keyElement,
                                                               P2VAR(uint32, AUTOMATIC, RTE_APPL_DATA) keyElementLength);
    P2FUNC(Std_ReturnType, TYPEDEF, Ssc_Csm_KeySetValid_fp) (void);
} Ssc_Csm_KeySlotIdMapping_Type;

extern const Ssc_Csm_KeySlotIdMapping_Type Ssc_Csm_KeySlotIdMapping[SSC_CSM_KEYSLOTID_MAPPING_SIZE];

/* Macro for RID 0x03D9: Peripheral Multiple Key Provisioning */
#define SSC_RID_03D9_VALID   (STD_ON)


#endif /* Sum_SSC_CFG_H */
