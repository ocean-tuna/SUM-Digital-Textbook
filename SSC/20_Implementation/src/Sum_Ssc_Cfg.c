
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
 * Description : Module configuration source file for pre-compile configuration
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */
#include "Sum_Ssc_Cfg.h"
#include "Sum_Ssc_PBCfg.h"

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_Nvm_SBI_NewSBAT_Block[1u] ;
uint8 * const SSC_Nvm_SBI_NewSBAT_Block_RamBlockPtr = SSC_Nvm_SBI_NewSBAT_Block;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_Nvm_SBI_IgnitionCounter_Block[2u] ;
uint8 * const SSC_Nvm_SBI_IgnitionCounter_Block_RamBlockPtr = SSC_Nvm_SBI_IgnitionCounter_Block;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_Nvm_SBIBO_Counter_Block[1u] ;
uint8 * const SSC_Nvm_SBIBO_Counter_Block_RamBlockPtr = SSC_Nvm_SBIBO_Counter_Block;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_Nvm_SBI_StoreCounter_Block[4u] ;
uint8 * const SSC_Nvm_SBI_StoreCounter_Block_RamBlockPtr = SSC_Nvm_SBI_StoreCounter_Block;


/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_NVM_KEY_NBID[930u] ;
uint8 * const SSC_NVM_KEY_NBID_RamBlockPtr = SSC_NVM_KEY_NBID;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_Nvm_SBAT[930u] ;
uint8 * const SSC_Nvm_SBAT_RamBlockPtr = SSC_Nvm_SBAT;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_ECU_Provision_State_Flag[1u];
uint8 * const SSC_ECU_Provision_State_Flag_RamBlockPtr = SSC_ECU_Provision_State_Flag;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_ShutdownStateBlock[4u] ;
uint8 * const SSC_ShutdownStateBlock_RamBlockPtr = SSC_ShutdownStateBlock;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_Key_Slot_Provision_State_Flag[32u];
uint8 * const SSC_Key_Slot_Provision_State_Flag_RamBlockPtr = SSC_Key_Slot_Provision_State_Flag;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_CountersBlock[ 8*(4 + 3)]= {0u};
uint8 * const SSC_CountersBlock_RamBlockPtr = SSC_CountersBlock;

/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_Nvm_Root_Update_Record[1u];
uint8 * const SSC_Nvm_Root_Update_Record_RamBlockPtr = SSC_Nvm_Root_Update_Record;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 1 # The variable is declared in other modules */
uint8 SSC_NVM_RMEC[1u] ;
uint8 * const SSC_NVM_RMEC_RamBlockPtr = SSC_NVM_RMEC;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 2 # The variable is declared in other modules */
uint8 SSC_Nvm_AddlAuth_Flag[1u];
uint8 * const SSC_Nvm_AddlAuth_Flag_RamBlockPtr = SSC_Nvm_AddlAuth_Flag;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 2 # The variable is declared in other modules */
uint8 SSC_Nvm_Encrypted_Session_Key[64u];
uint8 * const SSC_Nvm_Encrypted_Session_Key_RamBlockPtr = SSC_Nvm_Encrypted_Session_Key;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 2 # The variable is declared in other modules */
uint8 SSC_Nvm_Encrypted_Session_Key_Flag[1u];
uint8 * const SSC_Nvm_Encrypted_Session_Key_Flag_RamBlockPtr = SSC_Nvm_Encrypted_Session_Key_Flag;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 2 # The variable is declared in other modules */
uint8 SSC_Nvm_SBIBOSecCounterValid_Flag[1u] ;
uint8 * const SSC_Nvm_SBIBOSecCounterValid_Flag_RamBlockPtr = SSC_Nvm_SBIBOSecCounterValid_Flag;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 2 # The variable is declared in other modules */
uint8 NvM_ecuId[16u] = {0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint8 * const NvM_ecuId_RamBlockPtr = NvM_ecuId;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 2 # The variable is declared in other modules */
uint8 SSC_InitialReflashFlag[1u];
uint8 * const SSC_InitialReflashFlag_RamBlockPtr = SSC_InitialReflashFlag;
/* PRQA S 1504 4 # This object can be used in other translation units and is defined here for template needs */
/* PRQA S 3408 2 # The variable is declared in other modules */
uint8 SSC_InitialSecurityLevelPassed[1u];
uint8 * const SSC_InitialSecurityLevelPassed_RamBlockPtr = SSC_InitialSecurityLevelPassed;


/******************************************************************************
 * Function name : Ssc_Rte_Cdata_MSG_MAC_STATUS_Tx_HstVehPathParms_Prtctd
 * Description   : This function return the value of the message Tx_HstVehPathParms_Prtctd MSG_MAC_STATUS parameter.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8
 *****************************************************************************/
/* PRQA S 1505 1 *//* It can be called in another functions in the future */
FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Tx_HstVehPathParms_Prtctd(void)
{
    /*PRQA S 3469 4*/ /*Macros defined by the RTE */
    return Rte_CData_MSG_MAC_STATUS_Tx_HstVehPathParms_Prtctd();
}
/******************************************************************************
 * Function name : Ssc_Rte_Cdata_MSG_MAC_STATUS_Tx_VehSpd_Prtctd
 * Description   : This function return the value of the message Tx_VehSpd_Prtctd MSG_MAC_STATUS parameter.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8
 *****************************************************************************/
/* PRQA S 1505 1 *//* It can be called in another functions in the future */
FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Tx_VehSpd_Prtctd(void)
{
    /*PRQA S 3469 4*/ /*Macros defined by the RTE */
    return Rte_CData_MSG_MAC_STATUS_Tx_VehSpd_Prtctd();
}
/******************************************************************************
 * Function name : Ssc_Rte_Cdata_MSG_MAC_STATUS_Node_Tx
 * Description   : This function return the value of the message Node_Tx MSG_MAC_STATUS parameter.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8
 *****************************************************************************/
/* PRQA S 1505 1 *//* It can be called in another functions in the future */
FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Node_Tx(void)
{
    /*PRQA S 3469 4*/ /*Macros defined by the RTE */
    return Rte_CData_MSG_MAC_STATUS_Node_Tx();
}

/* [$Satisfies $SDD_SSC 438] */
/******************************************************************************
 * Function name : Ssc_Rte_Cdata_MSG_MAC_STATUS_Rx_SrlDat250_Prtctd
 * Description   : This function return the value of the message Rx_SrlDat250_Prtctd MSG_MAC_STATUS parameter.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8
 *****************************************************************************/
/*PRQA S 1505 5*/ /*Function for accessing the calibration parameter through the inline Rte call */
/*PRQA S 3469 5*/ /*Macros defined by the RTE */
FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Rx_SrlDat250_Prtctd(void)
{
    return Rte_CData_MSG_MAC_STATUS_Rx_SrlDat250_Prtctd();
}
/******************************************************************************
 * Function name : Ssc_Rte_Cdata_MSG_MAC_STATUS_Rx_LighthBulbo_Prtctd
 * Description   : This function return the value of the message Rx_LighthBulbo_Prtctd MSG_MAC_STATUS parameter.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8
 *****************************************************************************/
/*PRQA S 1505 5*/ /*Function for accessing the calibration parameter through the inline Rte call */
/*PRQA S 3469 5*/ /*Macros defined by the RTE */
FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Rx_LighthBulbo_Prtctd(void)
{
    return Rte_CData_MSG_MAC_STATUS_Rx_LighthBulbo_Prtctd();
}
/******************************************************************************
 * Function name : Ssc_Rte_Cdata_MSG_MAC_STATUS_Node_Rx
 * Description   : This function return the value of the message Node_Rx MSG_MAC_STATUS parameter.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8
 *****************************************************************************/
/*PRQA S 1505 5*/ /*Function for accessing the calibration parameter through the inline Rte call */
/*PRQA S 3469 5*/ /*Macros defined by the RTE */
FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_Node_Rx(void)
{
    return Rte_CData_MSG_MAC_STATUS_Node_Rx();
}
/******************************************************************************
 * Function name : Ssc_Rte_Cdata_MSG_MAC_STATUS_SscMessage_dummyRx
 * Description   : This function return the value of the message SscMessage_dummyRx MSG_MAC_STATUS parameter.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : uint8
 *****************************************************************************/
/*PRQA S 1505 5*/ /*Function for accessing the calibration parameter through the inline Rte call */
/*PRQA S 3469 5*/ /*Macros defined by the RTE */
FUNC(uint8, SUM_SSC_CODE) Ssc_Rte_CData_MSG_MAC_STATUS_SscMessage_dummyRx(void)
{
    return Rte_CData_MSG_MAC_STATUS_SscMessage_dummyRx();
}





/******************************************************************************
* SSC Resynchronization of Active Counter on PN Activation
* [$Satisfies $SDD_SSC 015] [$Satisfies $SDD_SSC 438]
******************************************************************************/

/* Access Functions for Channels */
/* PRQA S 1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
CONST (FP_Rte_Read_DIAG_DisableNormalComm, SUM_SSC_CODE) Ssc_DisableNormalComm_Channels[SSC_NUMBER_CHANNELS] =
{
    &Rte_Read_RP_SSC_DIAG_DisableNormalComm_Ch3_NormalComMode,
    &Rte_Read_RP_SSC_DIAG_DisableNormalComm_Ch0_NormalComMode,
};

/*
** Access Function Pointers for NVM Blocks.
*/
/* [$Satisfies $SDD_SSC 303] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType ssc_NVMCountersBlock_FP =
{
    &SSC_CountersBlock[0],
    &Rte_Call_RP_NvMServiceCountersBlock_GetErrorStatus,
    &Rte_Call_RP_NvMServiceCountersBlock_SetRamBlockStatus,
    &Rte_Call_RP_NvMServiceCountersBlock_WriteBlock
};
/* [$Satisfies $SDD_SSC 305] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType Ssc_NVMShutdownStatus_FP =
{
    &SSC_ShutdownStateBlock[0],
    &Rte_Call_RP_NvMServiceCounterShutdownStatus_GetErrorStatus,
    &Rte_Call_RP_NvMServiceCounterShutdownStatus_SetRamBlockStatus,
    &Rte_Call_RP_NvMServiceCounterShutdownStatus_WriteBlock
};

/* [$Satisfies $SDD_SSC 306] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType Ssc_NVMECUProvisionStateFlag_FP =
{
    &SSC_ECU_Provision_State_Flag[0],
    &Rte_Call_RP_NvMService_EcuKeyProvisionStateFlag_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_EcuKeyProvisionStateFlag_WriteBlock
};


/* [$Satisfies $SDD_SSC 307] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType Ssc_NVMKeySlotProvisionFlags_FP =
{
    &SSC_Key_Slot_Provision_State_Flag[0],
    &Rte_Call_RP_NvMService_KeySlotProvisionFlags_GetErrorStatus,
    &Rte_Call_RP_NvMService_KeySlotProvisionFlags_SetRamBlockStatus,
    &Rte_Call_RP_NvMService_KeySlotProvisionFlags_WriteBlock
};

/* [$Satisfies $SDD_SSC 502] */
/**
 * @brief constant container with all references to the NvM API ad Data for
 *        the Root Update Block Record
 * @note  This block address shall be shared with Bootloader
 */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVM_RPuKBlock_FP =
{
    &SSC_Nvm_Root_Update_Record[0],
    &Rte_Call_RP_NvMService_RPuKBlock_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_RPuKBlock_WriteBlock
};



/**
 * @brief constant container with all references to the NvM API ad Data for
 *        Back Office Security Counter valid Flag
 * @note  This block address shall be shared with Bootloader
 */
 /* PRQA S 1531,1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVM_SBIIgnitionCount_Block_FP =
{
    &SSC_Nvm_SBI_IgnitionCounter_Block[0],
    &Rte_Call_RP_NvMService_SBIIgnitionCount_GetErrorStatus, // GetError
    NULL_PTR,
    &Rte_Call_RP_NvMService_SBIIgnitionCount_WriteBlock // Write
};

/**
 * @brief constant container with all references to the NvM API ad Data for
 *        Back Office Security Counter valid Flag
 * @note  This block address shall be shared with Bootloader
 */
 /* PRQA S 1531,1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVM_SBIStoreCount_Block_FP =
{
    &SSC_Nvm_SBI_StoreCounter_Block[0],
    &Rte_Call_RP_NvMService_SBIStoreCount_GetErrorStatus, // GetError
    NULL_PTR,
    &Rte_Call_RP_NvMService_SBIStoreCount_WriteBlock // Write
};

/**
 * @brief constant container with all references to the NvM API ad Data for
 *        Back Office Security Counter valid Flag
 * @note  This block address shall be shared with Bootloader
 */
 /* PRQA S 1531,1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVM_SBINewSBAT_Block_FP =
{
    &SSC_Nvm_SBI_NewSBAT_Block[0],
    &Rte_Call_RP_NvMService_SBINewSBAT_GetErrorStatus, // GetError
    NULL_PTR,
    &Rte_Call_RP_NvMService_SBINewSBAT_WriteBlock // Write
};

/**
 * @brief constant container with all references to the NvM API ad Data for
 *        Back Office Security Counter
 * @note  This block address shall be shared with Bootloader
 */
/* [$Satisfies $SDD_SSC 518] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType ssc_NVM_SBIBO_Counter_Block_FP =
{
    &SSC_Nvm_SBIBO_Counter_Block[0],
    &Rte_Call_RP_NvMService_SBIBOCntr_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_SBIBOCntr_WriteBlock
};


/**
 * @brief constant container with all references to the NvM API ad Data for
 *        DID SBAT Data
 * @note  This block address shall be shared with Bootloader
 */
/* PRQA S 1531 1 # The object is only used in the designated runnable but kept here for a better file organization. */
const Ssc_GenericNvmAccessType SSC_NVM_SBAT_Block_FP =
{
    &SSC_Nvm_SBAT[0],
    &Rte_Call_RP_NvMService_DID_SBAT_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_DID_SBAT_WriteBlock
};

/**
 * @brief constant container with all references to the NvM API ad Data for
 *        KEY NBID Data
 * @note  This block address shall be shared with Bootloader
 */
/* PRQA S 1531,1533 1 # The object is only used in the designated runnable but kept here for a better file organization. */
const Ssc_GenericNvmAccessType SSC_NVM_KEY_NBID_Block_FP =
{
    &SSC_NVM_KEY_NBID[0],
    &Rte_Call_RP_NvMService_KEY_NBID_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_KEY_NBID_WriteBlock
};

/* [$Satisfies $SDD_SSC 598] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVM_RMEC_Block_FP =
{
    &SSC_NVM_RMEC[0],
    &Rte_Call_RP_NvMService_RMEC_GetErrorStatus,
    &Rte_Call_RP_NvMService_RMEC_SetRamBlockStatus,
    &Rte_Call_RP_NvMService_RMEC_WriteBlock
};

/**
 * @brief constant container with all references to the NvM API ad Data for
 *        Additional Authentication Flag
 * @note  This block address shall be shared with Bootloader
 */
/* [$Satisfies $SDD_SSC 518] */
/* [$Satisfies $SDD_SSC 506] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVM_AddlAuth_Block_FP =
{
    &SSC_Nvm_AddlAuth_Flag[0],
    &Rte_Call_RP_NvMService_AddlAuth_Flag_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_AddlAuth_Flag_WriteBlock
};

/* [$Satisfies $SDD_SSC 152] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVMEncryptedSessionKey_FP =
{
    &SSC_Nvm_Encrypted_Session_Key[0],
    &Rte_Call_RP_NvMService_EncryptedSessionKey_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_EncryptedSessionKey_WriteBlock
};

/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVMIsEncryptedSessionKeyWritten_FP =
{
    &SSC_Nvm_Encrypted_Session_Key_Flag[0],
    &Rte_Call_RP_NvMService_EncryptedSessionKeyFlag_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_EncryptedSessionKeyFlag_WriteBlock
};
/**
 * @brief constant container with all references to the NvM API ad Data for
 *        Back Office Security Counter valid Flag
 * @note  This block address shall be shared with Bootloader
 */
 /* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType SSC_NVM_SBIBOSecCounterValid_Block_FP =
{
    &SSC_Nvm_SBIBOSecCounterValid_Flag[0],
    &Rte_Call_RP_NvMService_SBIBOSecCounterValid_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_SBIBOSecCounterValid_WriteBlock
};
/* [$Satisfies $SDD_SSC 309] */
/* PRQA S 1533 2 # The object is referred in one function but the possibility if the scope of the object needs to be visible outside of the file */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType Ssc_NVMECUID_FP =
{
    &NvM_ecuId[0],
    &Rte_Call_RP_NvMService_EcuID_GetErrorStatus,
    NULL_PTR,
    NULL_PTR
};


/* [$Satisfies $SDD_SSC 310] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType Ssc_NVMInitialReflashFlag_FP =
{
    &SSC_InitialReflashFlag[0],
    &Rte_Call_RP_NvMService_InitialReflashFlag_GetErrorStatus,
    NULL_PTR,
    Rte_Call_RP_NvMService_InitialReflashFlag_WriteBlock
};
/* [$Satisfies $SDD_SSC 311] */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_GenericNvmAccessType Ssc_NVMInitialSecurityLevelPassed_FP =
{
    &SSC_InitialSecurityLevelPassed[0],
    &Rte_Call_RP_NvMService_InitialSecurityLevelPassed_GetErrorStatus,
    NULL_PTR,
    &Rte_Call_RP_NvMService_InitialSecurityLevelPassed_WriteBlock
};
/**
 * @}
 */
/* [$Satisfies $SDD_SSC 438] */
/* MACT */

/* PRQA S 1504 9 *//* It can be called in another functions in the future */
const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH] =
{
	{
		/* EntryEnabled */
		&Ssc_Rte_CData_Farm_17179871423,
		/* KeySlotNo */
		3u,
	},
};
/* PRQA S 1504 9 *//* It can be called in another functions in the future */
const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Tx_Secured_HstVehPathParms_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Tx_Secured_HstVehPathParms_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH] =
{
	{
		/* EntryEnabled */
		&Ssc_Rte_CData_IO_Aggregator2_17179869287,
		/* KeySlotNo */
		2u,
	},
};
/* PRQA S 1504 9 *//* It can be called in another functions in the future */
const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Tx_Secured_VehSpd_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Tx_Secured_VehSpd_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH] =
{
	{
		/* EntryEnabled */
		&Ssc_Rte_CData_IO_Aggregator2_17179869288,
		/* KeySlotNo */
		4u,
	},
};
/* PRQA S 1504 9 *//* It can be called in another functions in the future */
const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[SSC_NUM_OF_MACT_SUBENTRIES_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH] =
{
	{
		/* EntryEnabled */
		&Ssc_Rte_CData_Farm_17179871522,
		/* KeySlotNo */
		7u,
	},
};

/* PRQA S 1504 9 *//* It can be called in another functions in the future */
const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Node_Tx[SSC_NUM_OF_MACT_SUBENTRIES_Node_Tx] =
{
	{
		/* EntryEnabled */
		&Ssc_Rte_CData_IO_Aggregator2_25769804890,
		/* KeySlotNo */
		3u,
	},
};
/* PRQA S 1504 9 *//* It can be called in another functions in the future */
const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_Node_Rx[SSC_NUM_OF_MACT_SUBENTRIES_Node_Rx] =
{
	{
		/* EntryEnabled */
		&Ssc_Rte_CData_Farm_25769804880,
		/* KeySlotNo */
		2u,
	},
};
/* PRQA S 1504 9 *//* It can be called in another functions in the future */
const Ssc_MACTVariableFieldsType Ssc_VariableFieldsCollection_SscMessage_dummyRx[SSC_NUM_OF_MACT_SUBENTRIES_SscMessage_dummyRx] =
{
	{
		/* EntryEnabled */
		&Ssc_Rte_CData_Farm_25769804990,
		/* KeySlotNo */
		2u,
	},
};

/* [$Satisfies $SDD_SSC 438] */
const Ssc_MACTType Ssc_Message_Configuration_Table =
{
    SSC_NUM_OF_MACT_ENTRIES,
    {
			/* Non-Service Protocol RX message: Rx_SrlDat250_Prtctd"*/
			{
				/* AuthenticationId - Big Endian */
				17179871423,
				/* FcntLen */
				64u,
				/* CounterId */
				{0x00u, 0x00u, 0x00u, 0x00u, 0x00u},
				/* SecurityFlags */
				0x04,
				/* VariableFieldsCollection */
				{
					/* VariableFieldsNumber */
					1u,
					/* VariableFields */
					Ssc_VariableFieldsCollection_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH,
				},
				/* Acceptance Window supported or not, if FALSE means that AW not supported. */
				FALSE,
			},
			/* Non-Service Protocol RX message: Rx_LighthBulbo_Prtctd"*/
			{
				/* AuthenticationId - Big Endian */
				17179871522,
				/* FcntLen */
				64u,
				/* CounterId */
				{0x00u, 0x00u, 0x00u, 0x00u, 0x00u},
				/* SecurityFlags */
				0x05,
				/* VariableFieldsCollection */
				{
					/* VariableFieldsNumber */
					1u,
					/* VariableFields */
					Ssc_VariableFieldsCollection_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH,
				},
				/* Acceptance Window supported or not, if FALSE means that AW not supported. */
				FALSE,
			},
			/* Service Protocol RX Node: Node_Rx"*/
			{
				/* AuthenticationId - Big Endian */
				25769804880,
				/* FcntLen */
				64u,
				/* CounterId */
				{0x00u, 0x00u, 0x00u, 0x00u, 0x00u},
				/* SecurityFlags */
				0x05,
				/* VariableFieldsCollection */
				{
					/* VariableFieldsNumber */
					1u,
					/* VariableFields */
					Ssc_VariableFieldsCollection_Node_Rx,
				},
				/* Acceptance Window supported or not, if FALSE means that AW not supported. */
				TRUE,
			},
			/* Service Protocol RX Node: SscMessage_dummyRx"*/
			{
				/* AuthenticationId - Big Endian */
				25769804990,
				/* FcntLen */
				64u,
				/* CounterId */
				{0x00u, 0x00u, 0x00u, 0x00u, 0x00u},
				/* SecurityFlags */
				0x05,
				/* VariableFieldsCollection */
				{
					/* VariableFieldsNumber */
					1u,
					/* VariableFields */
					Ssc_VariableFieldsCollection_SscMessage_dummyRx,
				},
				/* Acceptance Window supported or not, if FALSE means that AW not supported. */
				FALSE,
			},
			/* Non-Service Protocol TX message: Tx_HstVehPathParms_Prtctd"*/
			{
				/* AuthenticationId - Big Endian */
				17179869287,
				/* FcntLen */
				64u,
				/* CounterId */
				{0x00u, 0x00u, 0x00u, 0x00u, 0x00u},
				/* SecurityFlags */
				0x05,
				/* VariableFieldsCollection */
				{
					/* VariableFieldsNumber */
					1u,
					/* VariableFields */
					Ssc_VariableFieldsCollection_Tx_Secured_HstVehPathParms_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH,
				},
				/* Acceptance Window supported or not, if FALSE means that AW not supported. */
				FALSE,
			},
			/* Non-Service Protocol TX message: Tx_VehSpd_Prtctd"*/
			{
				/* AuthenticationId - Big Endian */
				17179869288,
				/* FcntLen */
				63u,
				/* CounterId */
				{0x01, 0x01, 0x01, 0x01, 0x01},
				/* SecurityFlags */
				0x05,
				/* VariableFieldsCollection */
				{
					/* VariableFieldsNumber */
					1u,
					/* VariableFields */
					Ssc_VariableFieldsCollection_Tx_Secured_VehSpd_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH,
				},
				/* Acceptance Window supported or not, if FALSE means that AW not supported. */
				FALSE,
			},
			/* Service Protocol TX Node: Node_Tx"*/
			{
				/* AuthenticationId - Big Endian */
				25769804890,
				/* FcntLen */
				64u,
				/* CounterId */
				{0x00u, 0x00u, 0x00u, 0x00u, 0x00u},
				/* SecurityFlags */
				0x04,
				/* VariableFieldsCollection */
				{
					/* VariableFieldsNumber */
					1u,
					/* VariableFields */
					Ssc_VariableFieldsCollection_Node_Tx,
				},
				/* Acceptance Window supported or not, if FALSE means that AW not supported. */
				TRUE,
			},
    }
};


const Ssc_MACT_MessageConfigurationType Ssc_MACT_MessageConfiguration[SSC_NUM_OF_MACT_ENTRIES] =
{
/* [$Satisfies $SDD_SSC 438] */
	{FALSE, SSC_RxMessageId_Rx_SrlDat250_Prtctd},
	{FALSE, SSC_RxMessageId_Rx_LighthBulbo_Prtctd},
	{FALSE, SSC_RxMessageId_Node_Rx},
	{FALSE, SSC_RxMessageId_SscMessage_dummyRx},
    {TRUE, SSC_TxMessageId_Tx_HstVehPathParms_Prtctd},
    {TRUE, SSC_TxMessageId_Tx_VehSpd_Prtctd},
    {TRUE, SSC_TxMessageId_Node_Tx},
};

/* [$Satisfies $SDD_SSC 438] */
/* PRQA S 1504 9 *//* It can be called in another functions in the future */
CONST (FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed, RTE_CODE) SSC_PNC_DTC_Allowed_Rx_SrlDat250_Prtctd[]=
{
    &Rte_Read_RP_SUM_PNC_PN_DTC_Allowed_Id_23_DTC_Allowed,
};
/* PRQA S 1504 9 *//* It can be called in another functions in the future */
CONST (FP_SUM_SSC_IVNA_PN_DTC_Allowed_DTC_Allowed, RTE_CODE) SSC_PNC_DTC_Allowed_Rx_LighthBulbo_Prtctd[]=
{
    &Rte_Read_RP_SUM_PNC_PN_DTC_Allowed_Id_23_DTC_Allowed,
};

/*
** TX Message Configuration.
*/
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)

/* [$Satisfies $SDD_SSC 527] */
const Ssc_TxMessageConfig_Type Ssc_TxMessage_Configuration[SSC_NUM_TX_SECURED_MESSAGES] =
{
  {
		/* Non-Service Protocol TX message: Tx_HstVehPathParms_Prtctd*/
        /* [$Satisfies $SDD_SSC 527] */
        /* Freshness ID Value */
		17179869287u,
        /* [$Satisfies $SDD_SSC 303] [$Satisfies $SDD_SSC 554] */
        (uint8*)&SSC_CountersBlock[32],
		&Rte_Read_RP_SSFM_SSC_SUM_C_Disable_Tx_Tx_Secured_HstVehPathParms_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH_C_Disable,
		&Ssc_AtLeastOneActivePn_Tx_HstVehPathParms_Prtctd,
        NULL_PTR,
        0u,
        &(Ssc_Message_Configuration_Table.Entries[4]),
        0xFFFFu,
        6u

  },
  {
		/* Non-Service Protocol TX message: Tx_VehSpd_Prtctd*/
        /* [$Satisfies $SDD_SSC 527] */
        /* Freshness ID Value */
		108u,
        /* [$Satisfies $SDD_SSC 303] [$Satisfies $SDD_SSC 554] */
        (uint8*)&SSC_CountersBlock[40],
		&Rte_Read_RP_SSFM_SSC_SUM_C_Disable_Tx_Tx_Secured_VehSpd_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH_C_Disable,
		&Ssc_AtLeastOneActivePn_Tx_VehSpd_Prtctd,
        &Rte_Write_PP_SscCounterSyncMsg_TxCounterSync_CounterSync,
        SSC_PCSM_SEND_TIMEOUT_Tx_VehSpd_Prtctd,
        &(Ssc_Message_Configuration_Table.Entries[5]),
        ComConf_ComIPdu_IP_VehSpd_PCSM_PDU_Interdomain_PhysicalChannel_ETH_Tx,
        2u

  },

  {
	    /* Service Protocol TX Node: Node_Tx*/
        /* [$Satisfies $SDD_SSC 527] */
        /* Freshness ID Value: Not used. For service-based traffic, the FVID is provided directly by SecOC at runtime.*/
        100u,
        /* [$Satisfies $SDD_SSC 303] [$Satisfies $SDD_SSC 555] */
        (uint8*)&SSC_CountersBlock[48],
        NULL_PTR,
        NULL_PTR,
		NULL_PTR,
		0u,
        &(Ssc_Message_Configuration_Table.Entries[6]),
		0xFFFFu,
        18u
  },
};

#endif

/*
** RX Message Configuration.
*/

/*
* Array with the DTC enable flag related to PNs status for each Rx Message
*[$Satisfies $SDD_SSC 420] [$Satisfies $SDD_SSC 421]
*/
boolean Ssc_PN_DTC_Enabled_Flags[SSC_NUM_RX_SECURED_MESSAGES]={0u};

/* [$Satisfies $SDD_SSC 438] */
/* PRQA S 1504 1 *//*  This object will be used in a struct and in different files */
const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH[1] =
{
    {
		&Rte_Send_PP_SSC_E_KeySlotVerify3_E_KeySlotVerify,
		7u
    },
};
/* PRQA S 1504 1 *//*  This object will be used in a struct and in different files */
const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH[1] =
{
    {
		&Rte_Send_PP_SSC_E_KeySlotVerify7_E_KeySlotVerify,
		4u
    },
};

/* PRQA S 1504 1 *//*  This object will be used in a struct and in different files */
const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_Node_Rx[1] =
{
    {
		&Rte_Send_PP_SSC_E_KeySlotVerify2_E_KeySlotVerify,
		0u
    },
};
/* PRQA S 1504 1 *//*  This object will be used in a struct and in different files */
const Ssc_RxMessageConfig_SubConfig_Type Ssc_RxMessageSubConfig_SscMessage_dummyRx[1] =
{
    {
		&Rte_Send_PP_SSC_E_KeySlotVerify2_E_KeySlotVerify,
		0u
    },
};

/* [$Satisfies $SDD_SSC 438] */
const Ssc_RxMessageConfig_Type Ssc_RxMessage_Configuration[SSC_NUM_RX_SECURED_MESSAGES] =
{
	/* Non-Service Protocol RX message: Rx_SrlDat250_Prtctd*/
    {
        /* [$Satisfies $SDD_SSC 527] */
        /* Freshness ID Value */
        17179871423,
        /* [$Satisfies $SDD_SSC 445] [$Satisfies $SDD_SSC 446] */
        &Rte_Write_PP_SSC_E_SecureMessageMonitoringEvents_Rx_SrlDat250_Prtctd_SOHMonitor_E_ErrorEvent,
    /* [$Satisfies $SDD_SSC 304] [$Satisfies $SDD_SSC 554] */
        (uint8*)&SSC_CountersBlock[0],
        &(Ssc_Message_Configuration_Table.Entries[0]),
        1u,
	    &SSC_PNC_DTC_Allowed_Rx_SrlDat250_Prtctd[0],
		/* Sub-config parameters */
		{
			1u,
			Ssc_RxMessageSubConfig_Rx_Secured_SrlDat250_Prtctd_PDU_E2E_SecOC_Interdomain_PhysicalChannel_ETH,
		},
		/* Send data TRUE/FALSE to SSFM whether message authentication should be bypassed  */
		&Rte_Write_PP_SSC_SSFM_Rx_SrlDat250_Prtctd_MacVeriBypassed_MACAuthEnabled
    },
	/* Non-Service Protocol RX message: Rx_LighthBulbo_Prtctd*/
    {
        /* [$Satisfies $SDD_SSC 527] */
        /* Freshness ID Value */
        17179871523,
        /* [$Satisfies $SDD_SSC 445] [$Satisfies $SDD_SSC 446] */
        &Rte_Write_PP_SSC_E_SecureMessageMonitoringEvents_Rx_LighthBulbo_Prtctd_SOHMonitor_E_ErrorEvent,
    /* [$Satisfies $SDD_SSC 304] [$Satisfies $SDD_SSC 554] */
        (uint8*)&SSC_CountersBlock[8],
        &(Ssc_Message_Configuration_Table.Entries[1]),
        1u,
	    &SSC_PNC_DTC_Allowed_Rx_LighthBulbo_Prtctd[0],
		/* Sub-config parameters */
		{
			1u,
			Ssc_RxMessageSubConfig_Rx_Secured_LightBulbo_Prtctd_PDU_SecOC_Interdomain_PhysicalChannel_ETH,
		},
		/* Send data TRUE/FALSE to SSFM whether message authentication should be bypassed  */
		&Rte_Write_PP_SSC_SSFM_Rx_LighthBulbo_Prtctd_MacVeriBypassed_MACAuthEnabled
    },

	/* Service Protocol RX Node: Node_Rx*/
    {
        /* [$Satisfies $SDD_SSC 527] */
        /* Freshness ID Value: Not used. For service-based traffic, the FVID is provided directly by SecOC at runtime. */
        (FreshnessValueID_Type) 0x00u,
        /* [$Satisfies $SDD_SSC 445] [$Satisfies $SDD_SSC 446] */
        &Rte_Write_PP_SSC_E_SecureMessageMonitoringEvents_Node_Rx_SOHMonitor_E_ErrorEvent,
    	/* [$Satisfies $SDD_SSC 304] [$Satisfies $SDD_SSC 555] */
        (uint8*)&SSC_CountersBlock[16],
        &(Ssc_Message_Configuration_Table.Entries[2]),
        0x00u,
	    NULL_PTR,
		/* Sub-config parameters */
		{
			1u,
			Ssc_RxMessageSubConfig_Node_Rx,
		},
		/* Send data TRUE/FALSE to SSFM whether message authentication should be bypassed  */
		&Rte_Write_PP_SSC_SSFM_Node_Rx_MacVeriBypassed_MACAuthEnabled
    },
	/* Service Protocol RX Node: SscMessage_dummyRx*/
    {
        /* [$Satisfies $SDD_SSC 527] */
        /* Freshness ID Value: Not used. For service-based traffic, the FVID is provided directly by SecOC at runtime. */
        (FreshnessValueID_Type) 0x00u,
        /* [$Satisfies $SDD_SSC 445] [$Satisfies $SDD_SSC 446] */
        &Rte_Write_PP_SSC_E_SecureMessageMonitoringEvents_SscMessage_dummyRx_SOHMonitor_E_ErrorEvent,
    	/* [$Satisfies $SDD_SSC 304] [$Satisfies $SDD_SSC 555] */
        (uint8*)&SSC_CountersBlock[24],
        &(Ssc_Message_Configuration_Table.Entries[3]),
        0x00u,
	    NULL_PTR,
		/* Sub-config parameters */
		{
			1u,
			Ssc_RxMessageSubConfig_SscMessage_dummyRx,
		},
		/* Send data TRUE/FALSE to SSFM whether message authentication should be bypassed  */
		&Rte_Write_PP_SSC_SSFM_SscMessage_dummyRx_MacVeriBypassed_MACAuthEnabled
    },
};


/* Bit mask array for KSPS Flags based on NOKSS */
/* PRQA S 1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const uint8 Ssc_Key_Slot_Provision_All_Keys_Mask[SSC_KSPS_FLAGS_BYTE_SIZE] =
{
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xFFu,
    0xE0u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
    0x00u,
};

/* PRQA S 1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_AddressRange_Type Ssc_DefaultMemoryRanges[SSC_NUMBER_DEFAULT_RANGES] =
{
    {
    	/* PRQA S 0306 2 */ /* <Deviation: rule_11.6_0306 */
        (uint8 *)0x00200A00u,
        (uint8 *)0x00200BFFu
    },
};

/* PRQA S 1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_AddressRange_Type Ssc_UnlockMemoryRanges[SSC_NUMBER_UNLOCK_RANGES] =
{
    {
    	/* PRQA S 0306 2 */ /* <Deviation: rule_11.6_0306 */
        (uint8 *)0x00200100u,
        (uint8 *)0x002009FFu
    },
};

/* PRQA S 1533 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const Ssc_AddressRange_Type Ssc_WhitelistedMemoryRanges[SSC_NUMBER_WHITELISTED_RANGES] =
{
    {
    	/* PRQA S 0306 2 */ /* <Deviation: rule_11.6_0306 */
        (uint8 *)0x00200000u,
        (uint8 *)0x002000FFu
    },
};


#if ((SSC_NUM_RX_SECURED_MESSAGES+SSC_NUM_TX_SECURED_MESSAGES) > 0u)
const MAC_MSG_CAL_Table_Type MAC_MSG_CAL=
{

  7,
  {
        {17179871423, &Ssc_Rte_CData_MSG_MAC_STATUS_Rx_SrlDat250_Prtctd},
        {17179871522, &Ssc_Rte_CData_MSG_MAC_STATUS_Rx_LighthBulbo_Prtctd},
        {25769804880, &Ssc_Rte_CData_MSG_MAC_STATUS_Node_Rx},
        {25769804990, &Ssc_Rte_CData_MSG_MAC_STATUS_SscMessage_dummyRx},
        {17179869287, &Ssc_Rte_CData_MSG_MAC_STATUS_Tx_HstVehPathParms_Prtctd},
        {17179869288, &Ssc_Rte_CData_MSG_MAC_STATUS_Tx_VehSpd_Prtctd},
        {25769804890, &Ssc_Rte_CData_MSG_MAC_STATUS_Node_Tx},
  }

};
#endif

/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
Ssc_ServiceInfo_Type Ssc_SDService_Configuration[SSC_NUM_SD_SERVICES] =
{
	/* Client Services Info*/
  {
      /* ServiceID */
      3,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      4,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      6,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      7,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      23,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      17,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      5,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      15,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      21,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      14,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
  {
      /* ServiceID */
      36200,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  },
	/* Server Services Info*/
  {
      /* ServiceID */
      2003,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  }
,  {
      /* ServiceID */
      2004,
      /*DtcAllowed provided by SPM. Defaul value set to FALSE*/
      FALSE,
  }
};

/*
 ******************************************************************************
 * Configurations for Acceptance Window.
 ******************************************************************************
 */
  /* [$Satisfies $SDD_SSC 562] */
/* PRQA S 1531 4 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
/* PRQA S 1533 8 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
Ssc_AWFreshnessValueInfo_Type Ssc_RxServiceMsg_RecordHighestFVSeen_Config[SSC_NUM_RX_SECURED_MESSAGES_SERVICEBASED] =
{
    /* Client Services Info*/
    {
        /* Freshness Value ID */
        25769804880,
        /* Acceptance Window size, if 0x00 means that AW not supported.*/
        10,
        /* Initial Highest FV Seen */
        0,
		/* Acceptance Window mask based on configured AW */
		{0x00U, 0x00U},
    },
    {
        /* Freshness Value ID */
        25769804990,
        /* Acceptance Window size, if 0x00 means that AW not supported.*/
		0x00,
        /* Initial Highest FV Seen */
        0,
		/* Acceptance Window mask based on configured AW */
		{0x00U, 0x00U},
    },
};


/*APSRKP: Variables containing the start memory address of CysInfoBlocks and APSRKP Boot Info Block Default Root Public Key Region0*/
/* PRQA S 1533 ++ */ /*The object is currently referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
/* PRQA S 0306 ++ */ /*they are assigning to the address memory, this is common in embedded programming */
const volatile Ssc_APSRKP_StartAddress_Type Ssc_APSRKP_StartMemoryAddress =
{
	(Ssc_CysInfoBlock_Type *) CysInfoBlockA_Adress,
	(Ssc_CysInfoBlock_Type *) CysInfoBlockB_Adress,
	(uint8 *) DefaultRootPublicKeyRegion0_Adress
};

/*SBAT: Variables containing the start memory address of Boot Info Block*/
/* PRQA S 1533 ++ */ /*The object is currently referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
/* PRQA S 0306 ++ */ /*they are assigning to the address memory, this is common in embedded programming */
/* PRQA S 1531 1 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
const volatile Ssc_BootInfoBlock_StartAddress_Type Ssc_BootInfoBlock_StartMemoryAddress =
{
	(Ssc_BootInfoBlock_Type *) BootInfoBlock_Adress
};

/******************************************************************************
 * Function name : Ssc_AtLeastOneActivePn_Tx_HstVehPathParms_Prtctd
 * Description   : For CAN traffic (AuthID 0x01...): checks ALL partial networks
 *                 the Tx secure message Tx_HstVehPathParms_Prtctd is related to.
 *                 If ANY is active and PCSM has been sent, process the message.
 *                 For non-CAN authenticated traffic (Ethernet / non-discoverable
 *                 SOME/IP): always returns TRUE (no PN constraint).
 * Parameter in  : none
 * Parameter out : none
 * Return value  : TRUE if any partial network is active and PCSM has been sent,
 *                 FALSE otherwise. For non-CAN traffic: always returns TRUE.
 *****************************************************************************/
  /* [$Satisfies $SDD_SSC 531] */
 /* PRQA S 1505 4 # The function is being called by another functions */
FUNC(boolean, SUM_SSC_CODE) Ssc_AtLeastOneActivePn_Tx_HstVehPathParms_Prtctd(void)
{
  /* Non-CAN authenticated traffic (Ethernet / non-discoverable SOME/IP):
   * No PN constraint -- message is always allowed to be transmitted. */
  return TRUE;
}

/******************************************************************************
 * Function name : Ssc_AtLeastOneActivePn_Tx_VehSpd_Prtctd
 * Description   : For CAN traffic (AuthID 0x01...): checks ALL partial networks
 *                 the Tx secure message Tx_VehSpd_Prtctd is related to.
 *                 If ANY is active and PCSM has been sent, process the message.
 *                 For non-CAN authenticated traffic (Ethernet / non-discoverable
 *                 SOME/IP): always returns TRUE (no PN constraint).
 * Parameter in  : none
 * Parameter out : none
 * Return value  : TRUE if any partial network is active and PCSM has been sent,
 *                 FALSE otherwise. For non-CAN traffic: always returns TRUE.
 *****************************************************************************/
  /* [$Satisfies $SDD_SSC 531] */
 /* PRQA S 1505 4 # The function is being called by another functions */
FUNC(boolean, SUM_SSC_CODE) Ssc_AtLeastOneActivePn_Tx_VehSpd_Prtctd(void)
{
  /* Non-CAN authenticated traffic (Ethernet / non-discoverable SOME/IP):
   * No PN constraint -- message is always allowed to be transmitted. */
  return TRUE;
}


/* PRQA S 1531 3 # The object is referred in one file but the possibility if the scope of the object needs to be visible outside of the file */
/* Mapping between the Key Slot Number configured in SSC and associated CSM Key configured in Csm to generate proper Rte_Call for each port per each KeySlot*/
const Ssc_Csm_KeySlotIdMapping_Type Ssc_Csm_KeySlotIdMapping[SSC_CSM_KEYSLOTID_MAPPING_SIZE] = {
    { /* SscKeySlotNumber_3 */
        3u,
        &Rte_Call_RP_SSC_Csm_KeyElement_3_CsmKey_KeySlot3_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_3_CsmKey_KeySlot3_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_3_CsmKey_KeySlot3_KeySetValid,
    },
    { /* SscKeySlotNumber_2 */
        2u,
        &Rte_Call_RP_SSC_Csm_KeyElement_2_CsmKey_KeySlot2_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_2_CsmKey_KeySlot2_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_2_CsmKey_KeySlot2_KeySetValid,
    },
    { /* SscKeySlotNumber_4 */
        4u,
        &Rte_Call_RP_SSC_Csm_KeyElement_4_CsmKey_KeySlot4_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_4_CsmKey_KeySlot4_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_4_CsmKey_KeySlot4_KeySetValid,
    },
    { /* SscKeySlotNumber_5 */
        5u,
        &Rte_Call_RP_SSC_Csm_KeyElement_5_CsmKey_KeySlot5_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_5_CsmKey_KeySlot5_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_5_CsmKey_KeySlot5_KeySetValid,
    },
    { /* SscKeySlotNumber_7 */
        7u,
        &Rte_Call_RP_SSC_Csm_KeyElement_7_CsmKey_KeySlot7_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_7_CsmKey_KeySlot7_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_7_CsmKey_KeySlot7_KeySetValid,
    },
    { /* SscKeyUnlockECU */
        1u,
        &Rte_Call_RP_SSC_Csm_KeyElement_1_CsmKey_She_Unlock_ECU_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_1_CsmKey_She_Unlock_ECU_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_1_CsmKey_She_Unlock_ECU_KeySetValid,
    },
    { /* SscKeySlotNumber8 */
        8u,
        &Rte_Call_RP_SSC_Csm_KeyElement_8_CsmKey_KeySlot8_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_8_CsmKey_KeySlot8_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_8_CsmKey_KeySlot8_KeySetValid,
    },
    { /* SscKeySlot_MasterEcuKey */
        255u,
        &Rte_Call_RP_SSC_Csm_KeyElement_255_CsmKey_MasterEcuKey_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_255_CsmKey_MasterEcuKey_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_255_CsmKey_MasterEcuKey_KeySetValid,
    },
    { /* SscKeySlot_RamKey */
        0u,
        &Rte_Call_RP_SSC_Csm_KeyElement_0_CsmKey_She_Ram_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_0_CsmKey_She_Ram_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_0_CsmKey_She_Ram_KeySetValid,
    },
    { /* SscKeySlotNumber6 */
        6u,
        &Rte_Call_RP_SSC_Csm_KeyElement_6_CsmKey_KeySlot6_KeyElementSet,
        &Rte_Call_RP_SSC_Csm_KeyElement_6_CsmKey_KeySlot6_KeyElementGet,
        &Rte_Call_RP_SSC_Csm_KeyElement_6_CsmKey_KeySlot6_KeySetValid,
    },
};

