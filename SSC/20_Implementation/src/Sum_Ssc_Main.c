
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
 * Description : File for module main function
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

/*
 ******************************************************************************
 * Includes
 ******************************************************************************
 */
#include "Sum_Ssc_Utilities.h"
#include "Sum_Ssc_SBAT_Validation.h"
#include "Rte_SUM_SSC_IVNA.h"

/*
 ******************************************************************************
 * Data Variables
 ******************************************************************************
 */
static uint8 permit_shutdown_count;

/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_START_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"

/* PRQA S 3214 1*/ /* PRQA S 5087 2 */ /* Required to permit multiple inclusion of Memory Map header (AUTOSAR requirement SWS_MemMap_00003) */
#define SUM_SSC_IVNA_STOP_SEC_RAM_VAR
#include "SUM_SSC_IVNA_MemMap.h"
/* boolean flags set when the related item needs to be written to NVM.
*  these could be implemented as one bit flags, however, since the requests
*  come from many different contexts, don't want to have to worry about
*  exclusive access */
static boolean Ssc_Main_HourlyNvmWritePending_Counters;

/* [$Satisfies $SDD_SSC 312] */
static Std_ReturnType Ssc_Main_LastRequestResult_EkpsFlag;
static Std_ReturnType Ssc_Main_LastRequestResult_KspsFlags;
static Std_ReturnType Ssc_Main_LastRequestResult_ShutdownStatus;
static Std_ReturnType Ssc_LastRequestResult_InitialReflashFlag;
static uint64 shutdownoffset = 0u;

#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static Std_ReturnType Ssc_Main_LastRequestResult_Counters;
#endif
/* Timer for writing the counters to NVM every one hour */
static uint32 Ssc_Main_OneHourWriteTimer;
#define SSC_ONE_HOUR_WRITE_TIMEOUT_IN_US  (60u * 60u * 1000u * 1000u)
/* Whenever the activity counter is not zero, the shutdown permission will not be set */
static uint32 Ssc_Main_NvmActivityTimer;

/*Counter for the frequency check of the DTC U19A3_54 */
static uint32 Ssc_Main_Counter_DTC_U19A3_54;
/*Previous MEC value for DTC U19A3_54 transition detection */
static uint8 Ssc_Main_Prev_MEC_Value;

/*Flag which indicates if the software has started writing counters into NvM before Shutdown*/
static boolean write_cnt_at_shutdown_start;

/*Flag that indicates if at least one Cys Info Block has Valid Region Info (0x55)*/
static boolean Ssc_Main_APSRKP_CysInfoBlock_valid;
/* PRQA S 3218 3*/ /* It is up to project configuration */
/*The status of the AddlAuth block*/
static Std_ReturnType Ssc_Main_NvM_AddlAuth_Block_Status;
/* PRQA S 3218 3*/ /* It is up to project configuration */
/*The status of the SBIBOSecCounterValid block*/
static Std_ReturnType Ssc_Main_NvM_SBIBOSecCounterValid_Block_Status;
#define SSC_NVM_ACTIVITY_TIMEOUT_IN_US (2000u * 1000u)
/*
 ******************************************************************************
 * Internal Functions
 ******************************************************************************
 */
static FUNC(void, SUM_SSC_CODE) Ssc_main_nvm_readall(void);
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_main_get_nvm_active_counter(void);
#endif

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_main_get_nvm_authoritative_counter(uint64 offset);
#endif

static FUNC(Ssc_NVM_ShutdownStatusType, SUM_SSC_CODE) Ssc_main_get_nvm_shutdown_status(void);

static FUNC(boolean, SUM_SSC_CODE) Ssc_main_set_nvm_shutdown_status(uint32 value);

#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static FUNC(void, SUM_SSC_CODE) Ssc_Main_SetAllCountersRamblockChanged(void);
#endif

static FUNC(void, SUM_SSC_CODE) Ssc_main_lookup_messageinfo(void);
static FUNC(boolean, SUM_SSC_CODE) Ssc_Main_ManageHourlyNvmWrite(void);
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static FUNC(void, SUM_SSC_CODE) Ssc_Main_NvmWrite_AllCounters(void);
#endif
#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
static FUNC(void, SUM_SSC_CODE) Ssc_main_check_DTC_U19A3_54(void);
#endif

#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static uint64 Ssc_main_get_64bit_ramblock(const uint8 * ramblock);
#endif

#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static void Ssc_main_set_64bit_ramblock(uint8 * ramblock, uint64 value);
#endif
static uint32 Ssc_main_get_32bit_ramblock(const uint8 * ramblock);
static void Ssc_main_set_32bit_ramblock(uint8 * ramblock, uint32 value);

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
#if (SSC_NUM_OF_MACT_ENTRIES > 0)
/* [$Satisfies $SDD_SSC 402] */
static FUNC(void, SUM_SSC_CODE) Ssc_Main_CheckU19A3(void);
#endif
#endif

FUNC(boolean, SUM_SSC_CODE) Ssc_Main_NvmWrite_ShutdownStatus(void);

/* Helper functions for SSC_Main */
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleRunMode(void);
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleInitMode(void);
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleShutdownRequestMode(boolean * shutdown_wr_status);
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleExecutionState(boolean* shutdown_wr_status);

static FUNC(void, SUM_SSC_CODE) Ssc_Main_ProcessGHSMStatus(void);

/*
 ******************************************************************************
 * Function:   Ssc_Main_Init
 * Desc:       Initialize the Main component of SSC.
 * Arguments:
 * Return:
 ******************************************************************************
 */
/* [$Satisfies $SDD_SSC 300] [$Satisfies $SDD_SSC 437]*/
/* PRQA S 1503 3*/ /* This function will be called by OS */
/* PRQA S 1532 3*/ /* This function will be called by external function in the future */
FUNC(void, SUM_SSC_CODE) Ssc_Main_Init(void)
{
#if (SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0)
    Ssc_message_index i;
#endif

	Ssc_Main_NvM_AddlAuth_Block_Status = E_PENDING;
	Ssc_Main_NvM_SBIBOSecCounterValid_Block_Status = E_PENDING;

    /* Initial Value of EIRV_ExecutionState is set during RTE definition of this
    ** Variable. EIRV_ExecutionState = SSC_INIT_MODE..  do it here just to be sure.   */
    Rte_IrvWrite_Runnable_Ssc_Main_EIRV_ExecutionState((SSC_INIT_MODE));
    permit_shutdown_count = 0u;
    Ssc_Main_HourlyNvmWritePending_Counters = FALSE;

	/* [$Satisfies $SDD_SSC 317] */
	{
    	Ssc_Main_LastRequestResult_EkpsFlag = E_OK;
    	Ssc_Main_LastRequestResult_KspsFlags = E_OK;
		Ssc_Main_LastRequestResult_ShutdownStatus = E_OK;
		Ssc_LastRequestResult_InitialReflashFlag = E_OK;
	}

#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
    Ssc_Main_LastRequestResult_Counters = E_OK;
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
    for (i = 0; i < SSC_NUM_RX_SECURED_MESSAGES; i++)
    {
        /*[$Satisfies $SDD_SSC 421] [$Satisfies $SDD_SSC 420]*/
        Ssc_PN_DTC_Enabled_Flags[i]=FALSE;
    }
#endif

    /*Flag that indicates if at least one Cys Info Block has Valid Region Info (0x55)*/
    Ssc_Main_APSRKP_CysInfoBlock_valid = FALSE;

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_OFF)

    Ssc_Set_Ivmas(FALSE);

#else
    if(Ssc_check_IVMAS_init() == FALSE) //All protected messages are disabled.
    {
    	Ssc_Set_Ivmas(FALSE);
    }
    else //At least one protected message is enabled
    {
    	Ssc_Set_Ivmas(TRUE);
    }
#endif

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
#if (SSC_NUM_OF_MACT_ENTRIES > 0)
    Ssc_Main_CheckU19A3();
#endif
#endif
    /* PRQA S 2987 4 */ /* This function only a wrapped function and is used by integrators */
    Ssc_main_lookup_messageinfo();
    Ssc_Main_NotifyOverrideVerificationSts();
    write_cnt_at_shutdown_start=FALSE;

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    Ssc_Counter_Init();
#endif


#if ((SSC_PN_ACTIVE_COUNTER_RESYNC == STD_ON) && (SSC_NUM_RX_SECURED_MESSAGES > 0))
	Ssc_RxCounter_Resync_Init();   /* [$Satisfies $SDD_SSC 016] */
#endif
/* PRQA S 2987 1 # Function call could be empty w.r.t. configuration. */
  Ssc_main_nvm_readall();

  /* [$Satisfies $SDD_SSC 432] */
  Ssc_SBAT_Reset_SBI_MAC_Flag(FALSE);
  if(Ssc_Initialize_APSRKP_Info() != E_NOT_OK)
  {
	/*At least one Cys Info Block had Valid Region Info (0x55)*/
	Ssc_Main_APSRKP_CysInfoBlock_valid = TRUE;
  }
  /* [$Satisfies $SDD_SSC 430] */
  Ssc_EcuUnlock_Init();
  Ssc_Main_OneHourWriteTimer = SSC_ONE_HOUR_WRITE_TIMEOUT_IN_US / SSC_MAIN_EXECUTION_RATE_IN_US;
  Ssc_Main_NvmActivityTimer = SSC_NVM_ACTIVITY_TIMEOUT_IN_US / SSC_MAIN_EXECUTION_RATE_IN_US;

  Ssc_FVM_Init();
	Ssc_Main_Counter_DTC_U19A3_54 = 0u;
	Ssc_Main_Prev_MEC_Value = 0x00u;
    //Set the default values for all the 64-bit authoritative counters at startup.
    Ssc_SecOCSetDefaultAuthInfo();
	Ssc_Initialize_acceptance_window_mask();
}

/******************************************************************************
 * Function name : Ssc_Main_ShutdownHook_Write_Counters
 * Description   : Shutdown Routine called by the User Code for ensuring that
 *                 all counters are correctly stored during shutdown.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 333] */
/* PRQA S 1503 2 */ /* This function only a wrapped function and is used by integrators */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
FUNC(void, SUM_SSC_CODE) Ssc_Main_ShutdownHook_Write_Counters(void)
{
    /* Prepare for shutdown and ensure no other NvM write block operation is ongoing. [$Satisfies $SDD_SSC 335] */
	/* PRQA S 2987 4 */ /* This function only a wrapped function and is used by integrators */
    Ssc_Main_SetAllCountersRamblockChanged();
}
#endif

/******************************************************************************
 * Function name : Ssc_Main_ShutdownHook_Write_KSPSFlags
 * Description   : Shutdown Routine called by the User Code for ensuring that
 *                 all KSPS Flags are correctly stored during shutdown.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 336] */
/* PRQA S 1503 3 */ /* This function only a wrapped function and is used by integrators */
FUNC(void, SUM_SSC_CODE) Ssc_Main_ShutdownHook_Write_KSPSFlags(void)
{
    /* The NvM_WriteAll will take care of writing the data if no other NvM write block operation is ongoing. [$Satisfies $SDD_SSC 335] */
    if (E_PENDING != Ssc_Main_LastRequestResult_KspsFlags)
    {
        (void)Ssc_NVMKeySlotProvisionFlags_FP.Ssc_RteCallNvmSetRamBlockStatus_fp(TRUE);
    }
}


/******************************************************************************
 * Function name : Ssc_Main_ShutdownHook_Write_ShutdownStatus
 * Description   : User Code shall call this as last Shutdown Routine so that
 *                 at next init SSC can check if all counters and KSPS Flags
 *                 were correctly stored during previous shutdown.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 333] */
/* PRQA S 1503 3 */ /* This function only a wrapped function and is used by integrators */
FUNC(void, SUM_SSC_CODE) Ssc_Main_ShutdownHook_Write_ShutdownStatus(void)
{
    /* [$Satisfies $SDD_SSC 331] */
    Ssc_main_set_32bit_ramblock(Ssc_NVMShutdownStatus_FP.NvmRamBlock, SSC_NVM_SHUTDOWN_STATUS_SHUTDOWN);
    Ssc_NVMShutdownStatus_FP.Ssc_RteCallNvmSetRamBlockStatus_fp(TRUE);
    Rte_IrvWrite_Runnable_Ssc_Main_EIRV_ExecutionState((SSC_SHUTDOWN_MODE));
}

/*
 ******************************************************************************
 * Function:   Ssc_Main
 * Desc:       Periodic routine to manage the operating state of the SSC
 * Arguments:
 * Return:
 ******************************************************************************
 */
 /* [$Satisfies $SDD_SSC 563] */
/* PRQA S 1532 3 */ /* This function will be called by a periodic task */
FUNC(void, SUM_SSC_CODE) Ssc_Main(void)
{
	static uint8 SSC_NvM_write_sds_trg = 0u;
	static boolean shutdown_wr_status;
#if (SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
	uint32 dtcU19A3_54;
	uint8 Ssc_Main_Curr_MEC_Value;
	boolean Ssc_Main_MEC_Transition;
#endif
	/* Only at first run */
	if (SSC_NvM_write_sds_trg == 0u)
	{
        /* After reading NVM at Init, set the shutdown status to not shutdown.
    	** No retry is implemented for Shutdown status */
        (void)Ssc_main_set_nvm_shutdown_status(SSC_NVM_SHUTDOWN_STATUS_NOTSHUTDOWN);

        if (shutdownoffset != 0u)
        {
    		/* Set the current counter values to NVM.
    		** This is a special case where we need to write the authoritative
    		** counters to NVM after adding offset.  */
        	/* PRQA S 2987 4 */ /* This function only a wrapped function and is used by integrators */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
            Ssc_Main_NvmWrite_AllCounters();
#endif
        }

        SSC_NvM_write_sds_trg = 1u;
	}
    /* Process DiagSession [$Satisfies $SDD_SSC 106] */
    Ssc_EcuUnlock_PowerMode_Status();

	/*Handle GHSM*/
    Ssc_Main_ProcessGHSMStatus();


    if (permit_shutdown_count >= SSC_MAX_SHUTDOWN_COUNT)
    {
        permit_shutdown_count = SSC_MIN_SHUTDOWN_COUNT;
    }
    else
    {
        permit_shutdown_count++;
    }

#if (SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
	/* Check for MEC non-zero to 0x00 transition */
	Ssc_Main_MEC_Transition = FALSE;
	if (RTE_E_OK == Rte_Read_RP_MECData_GetMec(&Ssc_Main_Curr_MEC_Value))
	{
		if ((Ssc_Main_Prev_MEC_Value != 0x00u) && (Ssc_Main_Curr_MEC_Value == 0x00u))
		{
			Ssc_Main_MEC_Transition = TRUE;
		}
		Ssc_Main_Prev_MEC_Value = Ssc_Main_Curr_MEC_Value;
	}
	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    dtcU19A3_54 = Rte_CData_SUM_SSC_DTC19A354_Test_Freq();
    /* [$Satisfies $SDD_SSC 400] */
	if((Ssc_Main_Counter_DTC_U19A3_54 >= (dtcU19A3_54*1000u))
		|| (TRUE == Ssc_Main_MEC_Transition))
	{
	    Ssc_main_check_DTC_U19A3_54();
	    Ssc_Main_Counter_DTC_U19A3_54 = 0u;
	}
	else
	{
		Ssc_Main_Counter_DTC_U19A3_54+=SSC_MAIN_EXECUTION_RATE_IN_US;
	}
    if (Ssc_HSM_MonitorTimer_IsRunning())
    {
        Ssc_HSM_MonitorTimer_Increment(SSC_MAIN_EXECUTION_RATE_IN_MS);
    }
#endif

    /* Send periodic notification to SSFM */
    (void)Ssc_Update_SSFM_KPKeysProvisioned_flag();
	

	/* Increment Key Provisioning timer */
	Ssc_KP_TimerIncrement(SSC_MAIN_EXECUTION_RATE_IN_US);

    Ssc_Main_HandleExecutionState(&shutdown_wr_status);
}

/*
 ******************************************************************************
 * Function:   Ssc_Main_HandleInitMode
 * Desc:       This is a helper function for Ssc_Main, handle Init mode when RTE set to SSC_INIT_MODE
 ******************************************************************************
 */
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleInitMode(void)
{
    SUSD_SWC_ExecutionStatusType pe_status;
    /* Read permit execution port */
    pe_status = Rte_DRead_RP_PermitExecution_SUSD_SWC_ExecutionStatus();

    /* Check if Permit Execution is now allowed */
    if ((pe_status & ~SSC_PERMIT_EXECUTION_MASK) != 0u)
    {
        /* Permit execution = TRUE */
        Rte_IrvWrite_Runnable_Ssc_Main_EIRV_ExecutionState((SSC_RUN_MODE));
    }
    else
    {
        /* Vote for shutdown to SUSD */
        (void)Rte_Write_PP_SSC_ShutdownPermission_SUSD_UserRequest(SSC_PERMITSHUTDOWN);
    }
}
/*
 ******************************************************************************
 * Function:   Ssc_Main_HandleRunMode
 * Desc:       This is a helper function for Ssc_Main, handle Run mode when RTE set to SSC_RUN_MODE
 ******************************************************************************
 */
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleRunMode(void)
{
    SUSD_SWC_ExecutionStatusType pe_status;
    boolean nvmActive;
    /* Monitor for shutdown request from SUSD */
    pe_status = Rte_DRead_RP_PermitExecution_SUSD_SWC_ExecutionStatus();

    /* Check if shutdown has been requested
    ** The only supported shutdown is ECU_RESET.  For normal reset, the SSC has no indication. */
    if ((pe_status & ~SSC_DISABLEEXECUTION_MASK) == 0u)
    {
        /* Begin Shutdown */
        Rte_IrvWrite_Runnable_Ssc_Main_EIRV_ExecutionState((SSC_SHUTDOWN_REQUEST_MODE));
        permit_shutdown_count = SSC_MIN_SHUTDOWN_COUNT;
        (void)Rte_Write_PP_SSC_ShutdownPermission_SUSD_UserRequest(permit_shutdown_count);
    }
    else
    {

#if ((SSC_PN_ACTIVE_COUNTER_RESYNC == STD_ON) && (SSC_NUM_RX_SECURED_MESSAGES > 0))
        Ssc_RxCounter_Resync_Process(); /* [$Satisfies $SDD_SSC 017] */
#endif
        nvmActive = Ssc_Main_ManageHourlyNvmWrite();
        /* If something is wrong with the writes, don't want to keep the ECU awake forever */
        if ((FALSE == nvmActive) || (0u == Ssc_Main_NvmActivityTimer))
        {
            (void)Rte_Write_PP_SSC_ShutdownPermission_SUSD_UserRequest(SSC_PERMITSHUTDOWN);
        }
        else
        {
            Ssc_Main_NvmActivityTimer--;
            (void)Rte_Write_PP_SSC_ShutdownPermission_SUSD_UserRequest(permit_shutdown_count);
        }
    }
}
/*
 ******************************************************************************
 * Function:   Ssc_Main_HandleShutdownRequestMode
 * Desc:       This is a helper function for Ssc_Main, handle Shutdown request mode when RTE set to SSC_SHUTDOWN_REQUEST_MODE
 ******************************************************************************
 */
 /* [$Satisfies $SDD_SSC 305] [$Satisfies $SDD_SSC 321] */
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleShutdownRequestMode(boolean * shutdown_wr_status)
{

    /* Prepare for shutdown and ensure no critical on-going activities.  [$Satisfies $SDD_SSC 304]*/
    if(write_cnt_at_shutdown_start==FALSE)
    {
        /* PRQA S 2987 4 */ /* This function only a wrapped function and is used by integrators */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
        Ssc_Main_NvmWrite_AllCounters();
#endif
        /*If shutdown_wr_status==TRUE, ShutdownStatus updated with SSC_NVM_SHUTDOWN_STATUS_SHUTDOWN*/
        *shutdown_wr_status = Ssc_Main_NvmWrite_ShutdownStatus();
        write_cnt_at_shutdown_start = TRUE;
    }

#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
    if(Ssc_Main_LastRequestResult_Counters == E_PENDING)
    {
        Ssc_NvmGetErrorStatus(&ssc_NVMCountersBlock_FP,
                                    ERR_SSC_NVM_COUNTER_WRITE_FAIL,
                                    &Ssc_Main_LastRequestResult_Counters);
    }
#endif

    Ssc_NvmGetErrorStatus(&SSC_NVM_AddlAuth_Block_FP,
            ERR_SSC_NVM_ADDITIONAL_AUTH_WRITE_FAIL,
            &Ssc_Main_NvM_AddlAuth_Block_Status);
	Ssc_NvmGetErrorStatus(&SSC_NVM_SBIBOSecCounterValid_Block_FP,
			ERR_SSC_NVM_BOCFLAG_WRITE_FAIL,
			&Ssc_Main_NvM_SBIBOSecCounterValid_Block_Status);
    if(Ssc_Main_LastRequestResult_ShutdownStatus == E_PENDING)
    {
        /*ShutdownStatus updated with SSC_NVM_SHUTDOWN_STATUS_SHUTDOWN and writing still in progress*/
        if(*shutdown_wr_status == TRUE)
        {
            Ssc_NvmGetErrorStatus(&Ssc_NVMShutdownStatus_FP,
                                        ERR_SSC_NVM_SHUTDOWN_STATUS_WRITE_FAIL,
                                        &Ssc_Main_LastRequestResult_ShutdownStatus);
        }
        else
        {
            /*ShutdownStatus still not updated. Previous writing still pending*/
            *shutdown_wr_status = Ssc_Main_NvmWrite_ShutdownStatus();
        }

    }

	if (
		(((Ssc_Main_LastRequestResult_ShutdownStatus != E_PENDING) && (*shutdown_wr_status == TRUE))
	#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
		&& (Ssc_Main_LastRequestResult_Counters != E_PENDING)
	#endif


	/* Checking if additional authentication is supported */
		&& (Ssc_Main_NvM_AddlAuth_Block_Status != E_PENDING)
		)

	/* Checking if SBAT V2 support or additional authentication is supported */
		|| (Ssc_Main_NvM_SBIBOSecCounterValid_Block_Status != E_PENDING)
	)
    {
        Rte_IrvWrite_Runnable_Ssc_Main_EIRV_ExecutionState((SSC_SHUTDOWN_MODE));

        /* Vote for shutdown to SUSD */
        (void)Rte_Write_PP_SSC_ShutdownPermission_SUSD_UserRequest(SSC_PERMITSHUTDOWN);
    }
    else
    {
        /*Writing still in progress*/
        (void)Rte_Write_PP_SSC_ShutdownPermission_SUSD_UserRequest(permit_shutdown_count);
    }

}

/*
 ******************************************************************************
 * Function:   Ssc_main_nvm_readall
 * Desc:       Init routine to read all counters from NVM
 ******************************************************************************
 */
/* [$Satisfies $SDD_SSC 315] */
static FUNC(void, SUM_SSC_CODE) Ssc_main_nvm_readall(void)
{
    /* First read the NVM shutdown Status. */
    if (Ssc_main_get_nvm_shutdown_status() != SSC_NVM_SHUTDOWN_STATUS_SHUTDOWN)
    {
        /* if Previous shutdown was okay, no need to add configured value (default : 2 to power 22) to authoritative counters. */
		/* PRQA S 3469 3*/ /*Function-like macro defined by the RTE*/
		/* [$Satisfies $SDD_SSC 600]*/
        shutdownoffset = Rte_CData_SscImproperShutdownIncrement();
    }
     /* PRQA S 2987 4 */ /* This function only a wrapped function and is used by integrators */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    Ssc_main_get_nvm_active_counter();
#endif

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
    Ssc_main_get_nvm_authoritative_counter(shutdownoffset);
#endif

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
    /* Read Key Provision Flag from NVM */
    Ssc_KP_Init();
#endif
    Ssc_ReadSBI_BO_Count(ERR_SSC_NVM_BACKOFFICESECURITYCOUNTER_READ_FAIL);

    /* Read ECUID from NVM */
    /* EcuID will be read by EcuUnlock when required. */
}


/*
 ******************************************************************************
 * Function:   Ssc_main_get_nvm_active_counter
 * Desc:       Read all Active Counters from NVM
 ******************************************************************************
 */
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_main_get_nvm_active_counter(void)
{
    uint64 counter;
    uint32 index;
    uint8 i;

    /* PRQA S 2877 3*/ /* Depend on specific project configuration */
    for (index = 0; index < SSC_NUM_RX_SECURED_MESSAGES; index++)
    {
        counter = 0uLL;
        for(i=0; (counter==0uLL) && (i<Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber); i++)
        {
            /* Initialize to the NVM Active Counter value if the MACT entry is enabled. [$Satisfies $SDD_SSC 551]  */
            if (FALSE != Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[i].EntryEnabled())
            {
                /* SSC assumes data is available due to NvM_ReadAll execution. [$Satisfies $SDD_SSC 314] */
                /* All SSC can do is read the RamBlock. */
                counter = Ssc_main_get_64bit_ramblock(Ssc_RxMessage_Configuration[index].CounterNvmBlockptr);
            }
    		/* Initialize the local Active Counter in RAM. */
            Ssc_Counter_SetActiveCounterFromNVM(index, counter);
        }
    }
}
#endif

/*
 ******************************************************************************
 * Function:   Ssc_main_check_Rx_calibration_bypass
 * Desc:       Check if the message pointed by rx_message_index should be bypassed.
 * Arguments:  rx_message_index - Index of Rx message configuration to be checked
 * Return:     TRUE if Rx message authentication should be bypassed, FALSE otherwise
 ******************************************************************************
 */
/* PRQA S 1532 1 */ /* PRQA S 3206 1 */ /* PRQA S 1505 1 */  /* This function will be used in other functions */
FUNC(boolean, SUM_SSC_CODE) Ssc_main_check_Rx_calibration_bypass(Ssc_message_index rx_message_index)
{
    /* Default is FALSE */
	/*[$Satisfies $SDD_SSC 429][$Satisfies $SDD_SSC 434]*/
    boolean ret = FALSE;
#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
    /* The init code above makes sure that we don't need to check Ssc_MAC_OPS_CAL here, but
    ** doing it anyway, because it's a #define and will result in optimization.*/
	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    if(Rte_CData_MAC_OPS_CAL() == SSC_MAC_OPS_CAL_DEV_ONLY_CAL_ALLOWED)
	{
		if (rx_message_index < SSC_NUM_RX_SECURED_MESSAGES)
		{
			if (Ssc_RxMSG_MAC_STATUS[(uint16)rx_message_index] == SSC_MSG_MAC_STATUS_BYPASS)
			{
				/* if Waiting for SBAT, allow bypass
				 * if we shouldn't allow bypass in this case, then remove the check for sbat validation started. */
				if (Ssc_SBAT_Get_SBI_MAC_Flag()==TRUE)
				{
					ret = TRUE;
				}
			}
		}
	}
#endif
    return (ret);
}

/*
 ******************************************************************************
 * Function:   Ssc_main_get_nvm_authoritative_counter
 * Desc:       Read all Auth Counters from NVM
 ******************************************************************************
 */
/* PRQA S 3206 3*/ /* This function will be used in other functions */
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
static FUNC(void, SUM_SSC_CODE) Ssc_main_get_nvm_authoritative_counter(uint64 offset)
{
    Ssc_message_index index;
    uint64 counter;
    boolean pduDisabled;
    Std_ReturnType retRTE_DisTxPdu;

    /* PRQA S 2877 3*/ /* Depend on specific project configuration */
    for (index = 0; index < SSC_NUM_TX_SECURED_MESSAGES; index++)
    {
        counter = 1uLL;
        pduDisabled = TRUE;

        if(Ssc_TxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
        {
        	/* In case Service Protocol, disable Tx PDU is not applicable */
        	retRTE_DisTxPdu = RTE_E_OK;
        	pduDisabled = FALSE;
        }
        else
        {
        	retRTE_DisTxPdu = Ssc_TxMessage_Configuration[index].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
        }

        /* Initialize to the NVM Authoritative Counter value if the associated SSM_C_Disable_<PDU> is False.*/
        if ((RTE_E_OK == retRTE_DisTxPdu)
            && (FALSE == pduDisabled))
        {
            /* SSC assumes data is available due to NvM_ReadAll execution. [$Satisfies $SDD_SSC 314] */
            /* All SSC can do is read the RamBlock. */
            counter = Ssc_main_get_64bit_ramblock(Ssc_TxMessage_Configuration[index].CounterNvmBlockptr);
            counter += offset;
            /* if the new counter value is less than the offset, that means it's rolled over.
             * this should be an impossible case in real life but should be handled.
             */
            if (counter < offset)
            {
                counter = SSC_MAXIMUM_TX_COUNTER_VALUE;
            }
        }

        /* Set the Authoritative counter. */
        Ssc_Counter_SetAuthCounterFromNVM(index, counter);
    }
}
#endif
/*
 ******************************************************************************
 * Function:   Ssc_main_get_nvm_shutdown_status
 * Desc:       Read the shutdown status.
 ******************************************************************************
 */
static FUNC(Ssc_NVM_ShutdownStatusType, SUM_SSC_CODE) Ssc_main_get_nvm_shutdown_status(void)
{
    Ssc_NVM_ShutdownStatusType status ;

    /* SSC assumes data is available due to NvM_ReadAll execution. [$Satisfies $SDD_SSC 314] */
    status = (Ssc_NVM_ShutdownStatusType)Ssc_main_get_32bit_ramblock(Ssc_NVMShutdownStatus_FP.NvmRamBlock);
    return (status);
}

#if (SSC_ECUID_FROM_NVM != STD_OFF)
/******************************************************************************
 * Function name : Ssc_Main_GetNvm_ECUID
 * Description   : This function provides the ECU_ID by reading it from the
 *                 related RAM block.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : Pointer to the uint8 array containing the ECU_ID.
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 316] */
/* PRQA S 1532 3 */ /* Here for modularity */
FUNC(const uint8 *, SUM_SSC_CODE) Ssc_Main_GetNvm_ECUID(void)
{
    return Ssc_NVMECUID_FP.NvmRamBlock;
}
#endif

/*
 ******************************************************************************
 * Function:   Ssc_main_set_nvm_InitialReflashFlag
 * Desc:       Set the InitialReflashFlag.
 ******************************************************************************
 */
/* [$Satisfies $SDD_SSC 329] [$Satisfies $SDD_SSC 321] */
FUNC (void, SUM_SSC_CODE) Ssc_main_set_nvm_InitialReflashFlag(uint8 initialflag)
{
	/* Prepare InitialReflash flag RAM block */
	SSC_WRITE_SECURE_RAM(*Ssc_NVMInitialReflashFlag_FP.NvmRamBlock, initialflag);

	/* Get the last request result if still pending. */
	if (E_PENDING == Ssc_LastRequestResult_InitialReflashFlag)
	{
		Ssc_NvmGetErrorStatus(&Ssc_NVMInitialReflashFlag_FP,
					 	 	  ERR_SSC_NVM_INITIALREFLASHFLAG_WRITE_FAIL,
						      &Ssc_LastRequestResult_InitialReflashFlag);
	}

	/* Update RAM block and request NVM writing only if last request completed. */
	if (E_PENDING != Ssc_LastRequestResult_InitialReflashFlag)
	{
		/* Request NvM_WriteBlock. */
		Ssc_NvmWriteBlock(&Ssc_NVMInitialReflashFlag_FP,
						  ERR_SSC_NVM_INITIALREFLASHFLAG_WRITE_FAIL,
					      &Ssc_LastRequestResult_InitialReflashFlag);
	}
}

/******************************************************************************
 * Function name : Ssc_Main_GetInitialReflashFlagErrorStatus
 * Description   : It checks the status of all the pending InitialReflashFlag
 * 				   NvM_WriteBlock requests by calling the NvM_GetErrorStatus service.
 * Parameter in  : none
 * Parameter out : result - global result of the NvM_WriteBlock requests for
 *                 all the Anti-replay Counters: E_PENDING/E_NOT_OK if the
 *                 request is pending/failed, E_OK if the
 *                 request was completed successfully.
 * Return value  : none
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(void, SUM_SSC_CODE) Ssc_Main_GetInitialReflashFlagErrorStatus(Std_ReturnType * result)
{
    /* Request NvM_GetErrorStatus. */
	Ssc_NvmGetErrorStatus(&Ssc_NVMInitialReflashFlag_FP,
				 	 	  ERR_SSC_NVM_INITIALREFLASHFLAG_WRITE_FAIL,
					      &Ssc_LastRequestResult_InitialReflashFlag);

	*result = Ssc_LastRequestResult_InitialReflashFlag;
}

/******************************************************************************
 * Function name : Ssc_Main_GetNvm_InitialReflashFlag
 * Description   : This function provides the InitialReflashFlag by reading it
 *                 from the related RAM block.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : Boolean value of the InitialReflashFlag.
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 316] */
/* PRQA S 1532 1 */ //Here for modularity
FUNC (boolean, SUM_SSC_CODE) Ssc_Main_GetNvm_InitialReflashFlag(void)
{
    return ((*Ssc_NVMInitialReflashFlag_FP.NvmRamBlock) != 0u) ? TRUE : FALSE;
}

/*
 ******************************************************************************
 * Function:   Ssc_main_set_nvm_InitialSecurityLevelFlag
 * Desc:       Set the InitialSecurityLevelPassFlag.
 ******************************************************************************
 */
/* [$Satisfies $SDD_SSC 330] */
/* PRQA S 1532 1 */ //Here for modularity
FUNC (void, SUM_SSC_CODE) Ssc_main_set_nvm_InitialSecurityLevelFlag(uint8 securitylevel)
{
    static Std_ReturnType Ssc_LastRequestResult_InitialSecurityLevel = E_OK;

	/* Prepare InitialSecurityLevel flag RAM block */
	SSC_WRITE_SECURE_RAM(*Ssc_NVMInitialSecurityLevelPassed_FP.NvmRamBlock, securitylevel);

	/* Get the last request result if still pending. */
	if (E_PENDING == Ssc_LastRequestResult_InitialSecurityLevel)
	{
		Ssc_NvmGetErrorStatus(&Ssc_NVMInitialSecurityLevelPassed_FP,
							  ERR_SSC_NVM_INITIALSECURITYLEVELFLAG_WRITE_FAIL,
						      &Ssc_LastRequestResult_InitialSecurityLevel);
	}

	/* Update RAM block and request NVM writing only if last request completed. */
	if (E_PENDING != Ssc_LastRequestResult_InitialSecurityLevel)
	{
		/* Request NvM_WriteBlock. */
		Ssc_NvmWriteBlock(&Ssc_NVMInitialSecurityLevelPassed_FP,
						  ERR_SSC_NVM_INITIALSECURITYLEVELFLAG_WRITE_FAIL,
					      &Ssc_LastRequestResult_InitialSecurityLevel);
	}
}

/******************************************************************************
 * Function name : Ssc_Main_GetNvm_InitialSecurityAccessLevelPassed
 * Description   : This function provides the InitialSecurityAccessLevelPassed
 *                 by reading it from the related RAM block.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : Uint8 value of the InitialSecurityAccessLevelPassed.
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 316] */
/* PRQA S 1532 1 */ //Here for modularity
FUNC (uint8, SUM_SSC_CODE) Ssc_Main_GetNvm_InitialSecurityAccessLevelPassed(void)
{
    return (*Ssc_NVMInitialSecurityLevelPassed_FP.NvmRamBlock);
}

/******************************************************************************
 * Function name : Ssc_main_setAllCountersRamblockChanged
 * Description   : This function copies the current value of all counters into
 *                 their related RAM block and sets the RAM block state as
 *                 valid/changed.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 331] */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static FUNC(void, SUM_SSC_CODE) Ssc_Main_SetAllCountersRamblockChanged(void)
{
    Ssc_message_index index;
    uint8 i;
# if (SSC_NUM_TX_SECURED_MESSAGES > 0)
    boolean pduDisabled;
    Std_ReturnType retRTE_DisTxPdu;
# endif

	if (E_PENDING != Ssc_Main_LastRequestResult_Counters)
    {
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
		/* PRQA S 2877 3*/ /* Depend on specific project configuration */
	    for (index = 0; index < SSC_NUM_TX_SECURED_MESSAGES; index++)
	    {
	        pduDisabled = TRUE;

	        if(Ssc_TxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
	        {
	        	/* In case Service Protocol, disable Tx PDU is not applicable */
	        	retRTE_DisTxPdu = RTE_E_OK;
	        	pduDisabled = FALSE;
	        }
	        else
	        {
	        	retRTE_DisTxPdu = Ssc_TxMessage_Configuration[index].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
	        }

	        /* Check the Authoritative Counter status if the associated SSM_C_Disable_<PDU> is False.*/
	        if ((RTE_E_OK == retRTE_DisTxPdu)
	            && (FALSE == pduDisabled))
	        {
	            /* Copy data to RAM block.*/
	            Ssc_main_set_64bit_ramblock(Ssc_TxMessage_Configuration[index].CounterNvmBlockptr, Ssc_Counter_GetAuthCounter(index));
	        }
	    }
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
	    /* PRQA S 2877 3*/ /* Depend on specific project configuration */
	    for (index = 0; index < SSC_NUM_RX_SECURED_MESSAGES; index++)
	    {
	    	for(i=0; i<Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber; i++)
	    	{
		        /* Check the Active Counter status if the MACT entry is enabled. [$Satisfies $SDD_SSC 551]  */
		        if (FALSE != Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[i].EntryEnabled())
		        {
		            /* Copy data to RAM block. */
		            Ssc_main_set_64bit_ramblock(Ssc_RxMessage_Configuration[index].CounterNvmBlockptr, Ssc_Counter_GetActiveCounter(index));
		            break;
		        }
	    	}
	    }
#endif
		/* Set the RAM block as valid/changed. */
    	(void)ssc_NVMCountersBlock_FP.Ssc_RteCallNvmSetRamBlockStatus_fp(TRUE);
    }
}
#endif

/*
 ******************************************************************************
 * Function:   Ssc_main_set_nvm_shutdown_status
 * Desc:       Set Shutdown Status
 ******************************************************************************
 */
/* [$Satisfies $SDD_SSC 567] */
static FUNC(boolean, SUM_SSC_CODE) Ssc_main_set_nvm_shutdown_status(uint32 value)
{
	boolean ret = FALSE;
	DisableWrite DisableWriteData;

	/* Copy data to Ram Block first.  Then call WriteBlock. */
	Ssc_main_set_32bit_ramblock(Ssc_NVMShutdownStatus_FP.NvmRamBlock, value);

	/* Read Voltage operation range from SUM_SUSD to determine whether Voltage in range*/
	(void)Rte_Read_RP_SUSD_SSC_BatteryVoltage_DisableNVMWrite_DisableWriteData(&DisableWriteData);

	/* If Battery Voltage Operating in range */
	if(DisableWriteData == FALSE)
	{
		if (RTE_E_OK != Ssc_NVMShutdownStatus_FP.Ssc_RteCallNvmWriteBlock_fp(Ssc_NVMShutdownStatus_FP.NvmRamBlock))
		{
    			ret = TRUE;
    			Ssc_Internal_ErrorHook(ERR_SSC_NVM_SHUTDOWN_STATUS_WRITE_FAIL, 0u);
		}
		else
		{
   			 /* Successfully accepted for write. Result pending. */
    			Ssc_Main_LastRequestResult_ShutdownStatus = E_PENDING;
		}
	}
    return (ret);
}

#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
/******************************************************************************
 * Function name : Ssc_Main_RamWrite_AuthoritativeCounter
 * Description   : This function updates the RAM block of the Authoritative
 *                 Counter of the Tx Message indicated by index.
 * Parameter in  : index - index of Tx Message configuration array.
 *                 authCounterValue - new Authoritative Counter value to be
 *                 written in the related RAM block and NVM block.
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(void, SUM_SSC_CODE) Ssc_Main_RamWrite_AuthoritativeCounter(Ssc_message_index index,
                                                                uint64 authCounterValue)
{
	/* Copy data to Ram Block. */
	Ssc_main_set_64bit_ramblock(Ssc_TxMessage_Configuration[index].CounterNvmBlockptr, authCounterValue);

}
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0) || (SSC_NUM_TX_SECURED_MESSAGES > 0)
/******************************************************************************
 * Function name : Ssc_Main_NvmWrite_Counters
 * Description   : It updates the value counters in NvM from the value written in the
 *				   RAM block.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : Result from last writing in NvM.
 *				   E_PENDING if the NvM_WriteBlock request is accepted,
 *                 E_NOT_OK if the NvM_WriteBlock request isn't accepted or the previous
 *                 NvM request is still pending.
 *****************************************************************************/
 /* [$Satisfies $SDD_SSC 321] */
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Main_NvmWrite_Counters(void)
 {
     Std_ReturnType ret = E_NOT_OK;

     /* Get the last request result if still pending. */
     if (E_PENDING == Ssc_Main_LastRequestResult_Counters)
     {
         Ssc_NvmGetErrorStatus(&ssc_NVMCountersBlock_FP,
                                    ERR_SSC_NVM_COUNTER_WRITE_FAIL,
                                    &Ssc_Main_LastRequestResult_Counters);
     }
     /* Request NVM writing only if last request completed successfully. */
     if (E_OK == Ssc_Main_LastRequestResult_Counters)
     {
         /* Request NvM_WriteBlock. */
         Ssc_NvmWriteBlock(&ssc_NVMCountersBlock_FP,
                                ERR_SSC_NVM_COUNTER_WRITE_FAIL,
                                &Ssc_Main_LastRequestResult_Counters);
         ret = Ssc_Main_LastRequestResult_Counters;
     }
     return ret;
 }
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
/******************************************************************************
 * Function name : Ssc_Main_RamWrite_ActiveCounter
 * Description   : This function updates the RAM block of the Active Counter
 *                 of the Rx Message indicated by index.
 * Parameter in  : index - index of Rx Message configuration array.
 *                 activeCounterValue - new Active Counter value to be written
 *                 in the related RAM block and NVM block.
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(void, SUM_SSC_CODE) Ssc_Main_RamWrite_ActiveCounter(Ssc_message_index index,
                                                         uint64 activeCounterValue)
{
	/* Copy data to RAM block */
	Ssc_main_set_64bit_ramblock(Ssc_RxMessage_Configuration[index].CounterNvmBlockptr, activeCounterValue);

}
#endif
/******************************************************************************
 * Function name : Ssc_Main_GetCountersErrorStatus
 * Description   : It checks the status of all the pending Anti-replay
 *                 Counters NvM_WriteBlock requests by calling the
 *                 NvM_GetErrorStatus service.
 * Parameter in  : none
 * Parameter out : result - global result of the NvM_WriteBlock requests for
 *                 all the Anti-replay Counters: E_PENDING/E_NOT_OK if the
 *                 request is pending/failed, E_OK if the
 *                 request was completed successfully.
 * Return value  : none
 *****************************************************************************/
/* PRQA S 3206 3*/ /* PRQA S 1532 3*/ /* This function will be used in other functions */
FUNC(void, SUM_SSC_CODE) Ssc_Main_GetCountersErrorStatus(Std_ReturnType * result)
{
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))

    /* Request NvM_GetErrorStatus. */
    Ssc_NvmGetErrorStatus(&ssc_NVMCountersBlock_FP,
    						   ERR_SSC_NVM_COUNTER_WRITE_FAIL,
							   &Ssc_Main_LastRequestResult_Counters);

	*result = Ssc_Main_LastRequestResult_Counters;
#endif
}

/******************************************************************************
 * Function name : Ssc_Main_GetNvm_EkpsFlag
 * Description   : Returns the EKPSF value stored in the associated RAM block.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : EKPSF value stored in the RAM block.
 *****************************************************************************/
FUNC(uint8, SUM_SSC_CODE) Ssc_Main_GetNvm_EkpsFlag(void)
{
    return Ssc_NVMECUProvisionStateFlag_FP.NvmRamBlock[0];
}
/******************************************************************************
 * Function name : Ssc_Main_NvmWrite_EkpsFlag
 * Description   : If the previous NvM request is completed, this function
 *                 updates the RAM block of the EKPS Flag and calls
 *                 NvM_WriteBlock for the same NVM block.
 * Parameter in  : ekpsFlag - new value of the EKPS Flag.
 * Parameter out : none
 * Return value  : E_PENDING if the NvM_WriteBlock request is accepted,
 *                 E_NOT_OK if the NvM_WriteBlock request isn't accepted or
 *                 previous NvM request is still pending.
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Main_NvmWrite_EkpsFlag(uint8 ekpsFlag)
{
    Std_ReturnType ret = E_NOT_OK;

    /* Get the last request result if still pending. */
    if (E_PENDING == Ssc_Main_LastRequestResult_EkpsFlag)
    {
        Ssc_NvmGetErrorStatus(&Ssc_NVMECUProvisionStateFlag_FP,
                                   ERR_SSC_NVM_ECUPROVISIONFLAG_WRITE_FAIL,
                                   &Ssc_Main_LastRequestResult_EkpsFlag);
    }
    /* Update RAM block and request NVM writing only if last request completed. */
    if (E_PENDING != Ssc_Main_LastRequestResult_EkpsFlag)
    {
        /* Copy data to Ram Block. [$Satisfies $SDD_SSC 319] */
        Ssc_NVMECUProvisionStateFlag_FP.NvmRamBlock[0] = ekpsFlag;
        /* Request NvM_WriteBlock. */
        Ssc_NvmWriteBlock(&Ssc_NVMECUProvisionStateFlag_FP,
                               ERR_SSC_NVM_ECUPROVISIONFLAG_WRITE_FAIL,
                               &Ssc_Main_LastRequestResult_EkpsFlag);
        ret = Ssc_Main_LastRequestResult_EkpsFlag;
    }

    return ret;
}
/******************************************************************************
 * Function name : Ssc_Main_GetEkpsFlagsErrorStatus
 * Description   : It checks the status of the pending NvM_WriteBlock requests
 *                 for the EKPS Flag by calling the NvM_GetErrorStatus service.
 * Parameter in  : none
 * Parameter out : result - result of the NvM_WriteBlock requests for the EKPS
 *                 Flag: E_PENDING if it's still pending, E_NOT_OK if failed,
 *                 E_OK if completed successfully.
 * Return value  : none
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(void, SUM_SSC_CODE) Ssc_Main_GetEkpsFlagsErrorStatus(Std_ReturnType * result)
{
    /* Request NvM_GetErrorStatus. */
    Ssc_NvmGetErrorStatus(&Ssc_NVMECUProvisionStateFlag_FP,
                               ERR_SSC_NVM_ECUPROVISIONFLAG_WRITE_FAIL,
                               &Ssc_Main_LastRequestResult_EkpsFlag);

    *result = Ssc_Main_LastRequestResult_EkpsFlag;
}
/******************************************************************************
 * Function name : Ssc_Main_GetNvm_KspsFlags
 * Description   : Returns the KSPS Flags stored in the associated RAM block.
 * Parameter in  : none
 * Parameter out : kspsFlags - value of the KSPS Flags stored in the RAM block.
 * Return value  : none
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(void, SUM_SSC_CODE) Ssc_Main_GetNvm_KspsFlags(uint8 kspsFlags[SSC_KSPS_FLAGS_BYTE_SIZE])
{
    uint8 i;

    for (i = 0; i < SSC_KSPS_FLAGS_BYTE_SIZE; i++)
    {
        kspsFlags[i] = Ssc_NVMKeySlotProvisionFlags_FP.NvmRamBlock[i];
    }
}
/******************************************************************************
 * Function name : Ssc_Main_NvmWrite_KspsFlags
 * Description   : If the previous NvM request is completed, this function
 *                 updates the RAM block of the KSPS Flags and calls
 *                 NvM_WriteBlock for the same NVM block.
 * Parameter in  : kspsFlags - new value of the KSPS Flags.
 * Parameter out : none
 * Return value  : E_PENDING if the NvM_WriteBlock request is accepted,
 *                 E_NOT_OK if the NvM_WriteBlock request isn't accepted or
 *                 previous NvM request is still pending.
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(Std_ReturnType, SUM_SSC_CODE) Ssc_Main_NvmWrite_KspsFlags(const uint8 kspsFlags[SSC_KSPS_FLAGS_BYTE_SIZE])
{
    uint8 i;
    Std_ReturnType ret = E_NOT_OK;

    /* Get the last request result if still pending. */
    if (E_PENDING == Ssc_Main_LastRequestResult_KspsFlags)
    {
        Ssc_NvmGetErrorStatus(&Ssc_NVMKeySlotProvisionFlags_FP,
                                   ERR_SSC_NVM_KEYSLOTPROVISIONFLAGS_WRITE_FAIL,
                                   &Ssc_Main_LastRequestResult_KspsFlags);
    }
    /* Update RAM block and request NVM writing only if last request completed. */
    if (E_PENDING != Ssc_Main_LastRequestResult_KspsFlags)
    {
        /* Write the data to the RAM block. [$Satisfies $SDD_SSC 319] */
        for (i = 0; i < SSC_KSPS_FLAGS_BYTE_SIZE; i++)
        {
            Ssc_NVMKeySlotProvisionFlags_FP.NvmRamBlock[i] = kspsFlags[i];
        }
        /* Request NvM_WriteBlock. */
        Ssc_NvmWriteBlock(&Ssc_NVMKeySlotProvisionFlags_FP,
                               ERR_SSC_NVM_KEYSLOTPROVISIONFLAGS_WRITE_FAIL,
                               &Ssc_Main_LastRequestResult_KspsFlags);
        ret = Ssc_Main_LastRequestResult_KspsFlags;
    }

    return ret;
}
/******************************************************************************
 * Function name : Ssc_Main_GetKspsFlagsErrorStatus
 * Description   : It checks the status of the pending NvM_WriteBlock requests
 *                 for the KSPS Flags by calling the NvM_GetErrorStatus service.
 * Parameter in  : none
 * Parameter out : result - result of the NvM_WriteBlock requests for the KSPS
 *                 Flags: E_PENDING if it's still pending, E_NOT_OK if failed,
 *                 E_OK if completed successfully.
 * Return value  : none
 *****************************************************************************/
/* PRQA S 1532 3 */ /* This function will be used in other functions */
FUNC(void, SUM_SSC_CODE) Ssc_Main_GetKspsFlagsErrorStatus(Std_ReturnType * result)
{
    /* Request NvM_GetErrorStatus. */
    Ssc_NvmGetErrorStatus(&Ssc_NVMKeySlotProvisionFlags_FP,
                               ERR_SSC_NVM_KEYSLOTPROVISIONFLAGS_WRITE_FAIL,
                               &Ssc_Main_LastRequestResult_KspsFlags);

    *result = Ssc_Main_LastRequestResult_KspsFlags;
}

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
#if (SSC_NUM_OF_MACT_ENTRIES > 0)
/******************************************************************************
 * Function name : Ssc_Main_CheckU19A3
 * Description   : This function checks all the test fail conditions for
 *                 logging the DTC U19A3 57.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_Main_CheckU19A3(void)
{
    boolean errorFound = FALSE;
    uint16 i, j;
    uint16 mactIndexes[SSC_NUM_OF_MACT_ENTRIES] = {0u};
    /* Filter out all the disabled entries of the MACT. */
    uint16 mactIndexesLen = Ssc_KP_MACT_Select_Enabled_Entries(mactIndexes, SSC_NUM_OF_MACT_ENTRIES);
    uint8 multipleSubEntries;

	/* [$Satisfies $SDD_SSC 442] */
#if (SSC_NUMBER_KEYSLOTS_SUPPORTED<=0x00u)
	(void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_57_Status_DTC_U19A3_57_Status(TRUE);
	Ssc_Internal_ErrorHook(ERR_SSC_U19A3_SECP_NOKSS_INVALID, 0x00u);
	errorFound = TRUE;
#endif

	/* [$Satisfies $SDD_SSC 441] */
	/* Search for Key Slot number greater than NOKSS (SSC_NUMBER_KEYSLOTS_SUPPORTED) */
	if(!Ssc_Key_Slot_Numbers_Validity())
	{
		/* Key Slot number greater than NOKSS. Log DTC U19A3 57 . */
		(void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_57_Status_DTC_U19A3_57_Status(TRUE);
		Ssc_Internal_ErrorHook(ERR_SSC_U19A3_INVALID_KEY_SLOT, 0x00u);
		errorFound = TRUE;
	}

    for (i = 0; i<mactIndexesLen; i++)
    {
    	/* [$Satisfies $SDD_SSC 402] */
		/* Search for duplicated Authentication_ID among Entries */
        for (j = i + 1u; j < mactIndexesLen; j++)
        {
            if (Ssc_Message_Configuration_Table.Entries[mactIndexes[i]].AuthenticationId == Ssc_Message_Configuration_Table.Entries[mactIndexes[j]].AuthenticationId)
            {
                /* Duplicated Authentication_ID found in the list of enabled entries. Log DTC U19A3_57. */
                (void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_57_Status_DTC_U19A3_57_Status(TRUE);
				Ssc_Internal_ErrorHook(ERR_SSC_U19A3_DUPLICATED_AUTHENTICATION_ID, mactIndexes[i]);
                errorFound = TRUE;
                break;
            }
        }
		/* Search for duplicated Authentication_ID among Sub-Entries */
        if((!errorFound) && (!Ssc_MACT_MessageConfiguration[mactIndexes[i]].MessageTx) )
        {
        	multipleSubEntries = 0u;
			for (j=0u; j<Ssc_Message_Configuration_Table.Entries[mactIndexes[i]].VariableFieldsCollection.VariableFieldsNumber; j++)
			{
				if (Ssc_Message_Configuration_Table.Entries[mactIndexes[i]].VariableFieldsCollection.VariableFields[j].EntryEnabled())
				{
					multipleSubEntries += 1u;
					if(multipleSubEntries>1u)
					{
						/* Duplicated Authentication_ID found in the list of enabled entries. Log DTC U19A3 57. */
						(void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_57_Status_DTC_U19A3_57_Status(TRUE);
						Ssc_Internal_ErrorHook(ERR_SSC_U19A3_DUPLICATED_AUTHENTICATION_ID, mactIndexes[i]);
						errorFound = TRUE;
						break;
					}
				}
			}
        }
    }

    /*Clean eventual previous error*/
    if (FALSE == errorFound)
	{
		(void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_57_Status_DTC_U19A3_57_Status(FALSE);
	}
    /* [$Satisfies $SDD_SSC 403] */
}
#endif
#endif

/*
 ******************************************************************************
 * Function:   Ssc_main_lookup_messageinfo
 * Desc: This function is used to update the MSG_MAC_STATUS calibration bypass value
 configured for all secured messages.
 ******************************************************************************
 */
static FUNC(void, SUM_SSC_CODE) Ssc_main_lookup_messageinfo(void)
{
    uint32 i;
    uint16 j;
    boolean done;

#if ((SSC_NUM_RX_SECURED_MESSAGES > 0u)|| (SSC_NUM_TX_SECURED_MESSAGES > 0u))
    const MAC_MSG_CAL_Entry_Type* MAC_MSG_CAL_ptr;
#endif

# if (SSC_NUM_RX_SECURED_MESSAGES > 0u)
    /* PRQA S 2877 3*/ /* Depend on specific project configuration */
    for (i = 0; i < SSC_NUM_RX_SECURED_MESSAGES; i++)
    {
        done = FALSE;
        for (j = 0; j < MAC_MSG_CAL.NumAuthMessages; j++)
        {
            MAC_MSG_CAL_ptr = &MAC_MSG_CAL.MAC_MSG_CAL_Entry[j];

            if (MAC_MSG_CAL_ptr->AuthenticationMessageId == Ssc_RxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId)
            {
                /* Save msg info */
                Ssc_RxMSG_MAC_STATUS[i] = MAC_MSG_CAL_ptr->get_MSG_MAC_STATUS();
                done = TRUE;
                break;
            }
        }

        if (done == FALSE)
        {
            /* The message is not in the calibration table.  Throw error.
            ** But ssc can continue by setting MSG_MAC_STATUS to non-bypass. */
            Ssc_Internal_ErrorHook(ERR_SSC_MAC_MSG_CAL_NOT_FOUND, 0);
            Ssc_RxMSG_MAC_STATUS[i] = 0u;
        }
    }
#endif
# if (SSC_NUM_TX_SECURED_MESSAGES > 0u)
    /* PRQA S 2877 3*/ /* Depend on specific project configuration */
    for (i = 0; i < SSC_NUM_TX_SECURED_MESSAGES; i++)
	{
		done = FALSE;
		for (j = 0; j < (MAC_MSG_CAL.NumAuthMessages-SSC_NUM_RX_SECURED_MESSAGES); j++)
		{
			MAC_MSG_CAL_ptr = &MAC_MSG_CAL.MAC_MSG_CAL_Entry[(j+SSC_NUM_RX_SECURED_MESSAGES)];

			if (MAC_MSG_CAL_ptr->AuthenticationMessageId == Ssc_TxMessage_Configuration[i].Ssc_MACTEntry->AuthenticationId)
			{
				/* Save msg info */
				Ssc_TxMSG_MAC_STATUS[i] = MAC_MSG_CAL_ptr->get_MSG_MAC_STATUS();
				done = TRUE;
				break;
			}
		}

		if (done == FALSE)
		{
			/* The message is not in the calibration table.  Throw error.
			** But ssc can continue by setting MSG_MAC_STATUS to non-bypass. */
			Ssc_Internal_ErrorHook(ERR_SSC_MAC_MSG_CAL_NOT_FOUND, 0);
			Ssc_TxMSG_MAC_STATUS[i] = 0u;
		}
	}
# endif
}
/******************************************************************************
 * Function name : Ssc_Main_ManageHourlyNvmWrite
 * Description   : This function manage the hourly NVM writing of the counters.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : FALSE if no NVM write operation is ongoing on any counter,
 *                 TRUE otherwise.
 *****************************************************************************/
static FUNC(boolean, SUM_SSC_CODE) Ssc_Main_ManageHourlyNvmWrite(void)
{
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
    /* Check if one hour has passed and no write is ongoing */
    if (0u == Ssc_Main_OneHourWriteTimer)
    {
        /* PRQA S 3415 1 # Ssc_KeyProvisioning_IsActive() is a getter and does not generate any side effect. */
        if (FALSE == Ssc_KeyProvisioning_IsActive())
        {
            /* [$Satisfies $SDD_SSC 318] */
            Ssc_Main_OneHourWriteTimer = SSC_ONE_HOUR_WRITE_TIMEOUT_IN_US / SSC_MAIN_EXECUTION_RATE_IN_US;
            Ssc_Main_NvmWrite_AllCounters();
        }
    }
    else
    {
        Ssc_Main_OneHourWriteTimer--;
        /* Check for NVM writes in progress. */
        if (FALSE != Ssc_Main_HourlyNvmWritePending_Counters)
        {
        	/* Update the state of the NVM write in progress for all Counters */
			Ssc_Main_HourlyNvmWritePending_Counters = FALSE;

			/* Request NvM_GetErrorStatus. */
            Ssc_NvmGetErrorStatus(&ssc_NVMCountersBlock_FP,
                                       ERR_SSC_NVM_COUNTER_WRITE_FAIL,
                                       &Ssc_Main_LastRequestResult_Counters);
            if (E_PENDING == Ssc_Main_LastRequestResult_Counters)
            {
                Ssc_Main_HourlyNvmWritePending_Counters = TRUE;
            }

        }

    }
#endif
    return Ssc_Main_HourlyNvmWritePending_Counters;
}
/******************************************************************************
 * Function name : Ssc_Main_NvmWrite_AllCounters
 * Description   : This function updates the RAM block value and requests the
 *                 NvM_WriteBlock for every Counter if no other
 *                 write operation is ongoing on the counter NVM block.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
/* [$Satisfies $SDD_SSC 319] [$Satisfies $SDD_SSC 321] */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static FUNC(void, SUM_SSC_CODE) Ssc_Main_NvmWrite_AllCounters(void)
{
    Ssc_message_index index;
    boolean pduDisabled;
    uint8 i;
    Std_ReturnType retRTE_DisTxPdu;

	/* Get the last request result if still pending. */
    if (E_PENDING == Ssc_Main_LastRequestResult_Counters)
    {
        Ssc_NvmGetErrorStatus(&ssc_NVMCountersBlock_FP,
                                   ERR_SSC_NVM_COUNTER_WRITE_FAIL,
                                   &Ssc_Main_LastRequestResult_Counters);
    }

	/* Update RAM block and request NVM writing only if last request completed. */
    if (E_PENDING != Ssc_Main_LastRequestResult_Counters)
    {
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
      /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
      for (index = 0; index < SSC_NUM_TX_SECURED_MESSAGES; index++)
      {
    	  pduDisabled = TRUE;

    	  if(Ssc_TxMessage_Configuration[index].Ssc_MACTEntry->AuthenticationId >= START_AUTH_ID_SERVICE_PROTOCOL)
    	  {
    		  /* In case Service Protocol, disable Tx PDU is not applicable */
    		  retRTE_DisTxPdu = RTE_E_OK;
    		  pduDisabled = FALSE;
    	  }
    	  else
    	  {
    		  retRTE_DisTxPdu = Ssc_TxMessage_Configuration[index].Ssc_RteReadSsmCDisable_MessagePdu_fp(&pduDisabled);
    	  }

    	  /* Write the Authoritative Counter if the associated SSM_C_Disable_<PDU> is False.*/
    	  if ((RTE_E_OK == retRTE_DisTxPdu)
    			  && (FALSE == pduDisabled))
    	  {
    		  /* Copy auth counters data to Ram Block. */
    		  Ssc_main_set_64bit_ramblock(Ssc_TxMessage_Configuration[index].CounterNvmBlockptr, Ssc_Counter_GetAuthCounter(index));
    	  }
      }
#endif

#if (SSC_NUM_RX_SECURED_MESSAGES > 0)
      /* PRQA S 2877 3*/ // The number of iterations depends on the configuration
      for (index = 0; index < SSC_NUM_RX_SECURED_MESSAGES; index++)
      {
        for(i=0; i<Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFieldsNumber; i++)
        {
            /* Request NvM_WriteBlock for the Active Counter if the MACT entry is enabled. [$Satisfies $SDD_SSC 551]  */
            if (FALSE != Ssc_RxMessage_Configuration[index].Ssc_MACTEntry->VariableFieldsCollection.VariableFields[i].EntryEnabled())
            {
          /* Copy active counters data to Ram Block. */
                Ssc_main_set_64bit_ramblock(Ssc_RxMessage_Configuration[index].CounterNvmBlockptr, Ssc_Counter_GetActiveCounter(index));
                break;
            }
        }
      }
#endif

		/* Request NvM_WriteBlock. */
	    Ssc_NvmWriteBlock(&ssc_NVMCountersBlock_FP,
	                           ERR_SSC_NVM_COUNTER_WRITE_FAIL,
	                           &Ssc_Main_LastRequestResult_Counters);

		if (E_PENDING == Ssc_Main_LastRequestResult_Counters)
	    {
	        /* NvM_WriteBlock request accepted. */
	        Ssc_Main_HourlyNvmWritePending_Counters = TRUE;
	        Ssc_Main_NvmActivityTimer = SSC_NVM_ACTIVITY_TIMEOUT_IN_US / SSC_MAIN_EXECUTION_RATE_IN_US;
	    }
    }
}
#endif
/******************************************************************************
 * Function name : Ssc_Main_NvmWrite_ShutdownStatus
 * Description   : This function updates the RAM block value and requests the
 *                 NvM_WriteBlock for the ShutdownStatus flag if no other
 *                 write operation is ongoing on the ShutdownStatus NVM block.
 * Parameter in  : none
 * Parameter out : none
 * Return value  : none
 *****************************************************************************/
 /* [$Satisfies $SDD_SSC 319] [$Satisfies $SDD_SSC 321] */
/* PRQA S 1532 3 */ /* PRQA S 1505 3 */ /* This function will be used in other functions */
FUNC(boolean, SUM_SSC_CODE) Ssc_Main_NvmWrite_ShutdownStatus(void)
{
	boolean ret = FALSE;
	/* Get the last request result if still pending. */
    if (E_PENDING == Ssc_Main_LastRequestResult_ShutdownStatus)
    {
        Ssc_NvmGetErrorStatus(&Ssc_NVMShutdownStatus_FP,
        						   ERR_SSC_NVM_SHUTDOWN_STATUS_WRITE_FAIL,
        						   &Ssc_Main_LastRequestResult_ShutdownStatus);
    }

	/* Update RAM block and request NVM writing only if last request completed. */
    if (E_PENDING != Ssc_Main_LastRequestResult_ShutdownStatus)
    {
    	Ssc_main_set_32bit_ramblock(Ssc_NVMShutdownStatus_FP.NvmRamBlock, SSC_NVM_SHUTDOWN_STATUS_SHUTDOWN);

		/* Request NvM_WriteBlock. */
    	Ssc_NvmWriteBlock(&Ssc_NVMShutdownStatus_FP,
							   ERR_SSC_NVM_SHUTDOWN_STATUS_WRITE_FAIL,
							   &Ssc_Main_LastRequestResult_ShutdownStatus);

    	/*Write request done*/
		ret = TRUE;
	}

    return ret;
}

#if(SSC_INVEHICLE_MESSAGEAUTHENTICTN_SUPPRTED == STD_ON)
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
static FUNC(void, SUM_SSC_CODE) Ssc_main_check_DTC_U19A3_54(void)
{
    uint32 ErrorCode;
    uint8 mecValue;
    uint8 Ssc_KP_EKPS_Flag;
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
    Ssc_message_index counter;
#endif
    boolean EKPS_Error_Flag = FALSE ;
    boolean SECP_KeyEmpty_Error_Flag = FALSE;
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
    boolean AuthCouters_Error_Flag = FALSE;
#endif

    /*[$Satisfies $SDD_SSC 436]*/
    if(Ssc_Get_Ivmas()==TRUE)
    {
    	/* [$Satisfies $SDD_SSC 397] */
		Ssc_KP_EKPS_Flag = Ssc_Main_GetNvm_EkpsFlag();
		if ((RTE_E_OK == Rte_Read_RP_MECData_GetMec(&mecValue))
			&& (0u == mecValue)
			&& (0u == Ssc_KP_EKPS_Flag))
		{
			EKPS_Error_Flag=TRUE;
			ErrorCode = ERR_SSC_U19A3_54_MEC_EKPSF_ZERO;
		}
		else
		{
		}
		if(RTE_MODE_SECP_Error_Status_SUM_ERC_KEY_EMPTY == Rte_Mode_RP_ErrorStatus_SUM_ERC())
		{
			SECP_KeyEmpty_Error_Flag = TRUE;
			ErrorCode = ERR_SSC_U19A3_54_SECP_KEY_EMPTY;
		}
		else
		{
		}
		/* PRQA S 2994 6*/ /* The value of SSC_NUM_TX_SECURED_MESSAGES is meant to be zero in this project */
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
		/* PRQA S 2877 3*/ /* Depend on specific project configuration */
		for(counter = 0 ; counter < SSC_NUM_TX_SECURED_MESSAGES; counter++)
		{
			/* [$Satisfies $SDD_SSC 396] */
			/* PRQA S 2880 6*/ /* it is not reachable because of the project configuration */
			if(FALSE == Ssc_Counter_GetAuthCounter_Validity(counter))
			{
				AuthCouters_Error_Flag = TRUE;
				ErrorCode = ERR_SSC_U19A3_54_AUTHCOUNTER_INVALID;
				break;
			}
			else{}
		}
#endif

		if( (TRUE == EKPS_Error_Flag) ||
			(TRUE == SECP_KeyEmpty_Error_Flag)
#if (SSC_NUM_TX_SECURED_MESSAGES > 0)
			||(TRUE == AuthCouters_Error_Flag)
#endif
			)
		{
			(void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_54_Status_status(TRUE);

			Ssc_Internal_ErrorHook(ErrorCode, (uint32)0x01u);
		}
		else
		{
			(void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_54_Status_status(FALSE);
		}
    }
    else
    {
    	(void)Rte_Write_PP_SSC_ERRH_DTC_U19A3_54_Status_status(FALSE);
    }
}
#endif
/*
 ******************************************************************************
 * Function:   Ssc_main_get_64bit_ramblock
 * Desc:       converts Ramblock to 64 bit number
 ******************************************************************************
 */
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static uint64 Ssc_main_get_64bit_ramblock(const uint8 * ramblock)
{
    uint64 value = 0ULL;
    uint8 i;

    /* Written and read as Little Endian.  Even if the processor is Big Endian,
     ** since the data is written and read from NVM the same way it doesn't matter. */
    for (i = 0; i < 8u; i++)
    {
        value <<= 8;
        value += ramblock[7u - i];
    }

    return (value);
}
#endif
/*
 ******************************************************************************
 * Function:   Ssc_main_set_64bit_ramblock
 * Desc:       converts 64 bit number to ramblock
 ******************************************************************************
 */
/* PRQA S 3219 3*/ /* This function only a wrapped function and is used by integrators */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
static void Ssc_main_set_64bit_ramblock(uint8 * ramblock, uint64 value)
{
    uint8 i;
    uint64 localValue = value;

    /* Written and read as Little Endian.  Even if the processor is Big Endian,
     * since the data is written and read from NVM the same way it doesn't matter. */
    SSC_UNLOCK_RAM();
    for (i = 0; i < 8u; i++)
    {
        ramblock[i] = (uint8)localValue;
        localValue /= 256u;
    }
    SSC_LOCK_RAM();
}
#endif
/*
 ******************************************************************************
 * Function:   Ssc_main_get_32bit_ramblock
 * Desc:       converts Ramblock to 32 bit number
 ******************************************************************************
 */
static uint32 Ssc_main_get_32bit_ramblock(const uint8 * ramblock)
{
    uint32 value = 0U;
    uint8 i;

    /* Written and read as Little Endian.  Even if the processor is Big Endian,
     * since the data is written and read from NVM the same way it doesn't matter. */
    for (i = 0; i < 4u; i++)
    {
        value <<= 8;
        value += ramblock[3u - i];
    }

    return (value);
}

/*
 ******************************************************************************
 * Function:   Ssc_main_set_32bit_ramblock
 * Desc:       converts 32 bit number to ramblock
 ******************************************************************************
 */
static void Ssc_main_set_32bit_ramblock(uint8 * ramblock, uint32 value)
{
    uint8 i;
    uint32 localValue = value;

    /* Written and read as Little Endian.  Even if the processor is Big Endian,
     * since the data is written and read from NVM the same way it doesn't matter. */
    for (i = 0; i < 4u; i++)
    {
        ramblock[i] = (uint8)localValue;
        localValue /= 256u;
    }
}

/*
 ******************************************************************************
 * Function:   Ssc_Main_WrapperNvMWrite_AllCounters
 * Desc:       This function is a wrapped function for Ssc_Main_NvmWrite_AllCounters.
 * 			   In case users want to write all counters to NvM in some specific situations.
 ******************************************************************************
 */
/* PRQA S 1503 3 */ /* This function only a wrapped function and is used by integrators */
FUNC(void, SUM_SSC_CODE) Ssc_Main_WrapperNvMWrite_AllCounters(void)
{
    /* PRQA S 2987 4 */ /* This function only a wrapped function and is used by integrators */
#if ((SSC_NUM_TX_SECURED_MESSAGES > 0) || (SSC_NUM_RX_SECURED_MESSAGES > 0))
	Ssc_Main_NvmWrite_AllCounters();
#endif
}

/*
******************************************************************************
* Function:   Ssc_Main_Get_APSRKP_CysInfoBlock_valid
* Desc:       Called to check if at least one Cys Info Block had valid Region info at init.
* Inputs:     none.
* Return:     boolean - APSRKP_CysInfoBlock_valid.

******************************************************************************
*/
/* [$Satisfies $SDD_SSC 485] [$Satisfies $SDD_SSC 487]*/
/* PRQA S 1503 3 */ /* This function is intended to be used for the implementation of DIDs and other logic related to APSRKP*/
FUNC(boolean, SUM_SSC_CODE) Ssc_Main_Get_APSRKP_CysInfoBlock_valid(void)
{
	return Ssc_Main_APSRKP_CysInfoBlock_valid;
}

/*
******************************************************************************
* Function:   Ssc_Main_NotifyOverrideVerificationSts
* Desc:       Update and notify override status verification to SecOC.
* Inputs:     none.
* Return:     none.
******************************************************************************
*/
/* [$Satisfies $SDD_SSC 559] */
FUNC(void, SUM_SSC_CODE) Ssc_Main_NotifyOverrideVerificationSts(void)
{
    SecOC_OverrideStatusType overrideStatus;
    uint32 msg_index;
    uint8 ValueID[5];

    /* PRQA S 2877 3*/ /* Depend on specific project configuration */
    for(msg_index = 0; msg_index < SSC_NUM_RX_SECURED_MESSAGES; msg_index++)
    {
        if(TRUE == Ssc_main_check_Rx_calibration_bypass(msg_index))
        {
            overrideStatus = (SecOC_OverrideStatusType)SECOC_OVERRIDE_SKIP_UNTIL_NOTICE;
             /* Rx message authentication should be bypassed, notify SSFM */
            Ssc_RxMessage_Configuration[msg_index].Ssc_FPRteMsgAuthBypassed(TRUE);
        }
        else
        {
            overrideStatus = (SecOC_OverrideStatusType)SECOC_OVERRIDE_CANCEL;
	        /* Rx message authentication should not be bypassed, notify SSFM */
            Ssc_RxMessage_Configuration[msg_index].Ssc_FPRteMsgAuthBypassed(FALSE);
        }

        /* In case non-Service Protocol, the FVID is using to pass into SecOC_VerifyStatusOverride()  */
        if(Ssc_RxMessage_Configuration[msg_index].Ssc_MACTEntry->AuthenticationId < START_AUTH_ID_SERVICE_PROTOCOL)
        {
            Ssc_Parse_Uint64ToUint8(Ssc_RxMessage_Configuration[msg_index].SecOC_FreshnessValueId, ValueID);
        }
        /* In case Service Protocol, the Auth_ID is used since it includes the KSN instead of directly taking FVID
         * to pass into SecOC_VerifyStatusOverride()*/
        else
        {
            Ssc_Parse_Uint64ToUint8(Ssc_RxMessage_Configuration[msg_index].Ssc_MACTEntry->AuthenticationId, ValueID);
        }

        /* Pass the override status into SecOC_VerifyStatusOverride() to notify to SecOC */
        (void)Rte_Call_SUM_SSC_IVNA_RP_SSC_SecOC_VerifyStatusConfiguration_VerifyStatusOverride(ValueID, overrideStatus, 0);
    }
}
/**
 * @brief Handles the execution state of the SSC main function.
 *
 * This function processes the current execution state of the SSC,
 * invoking the appropriate handler based on the state.
 *
 * @param shutdown_wr_status Pointer to a boolean variable indicating
 *        the shutdown write status. This variable can be modified
 *        within the function.
 */
static FUNC(void, SUM_SSC_CODE) Ssc_Main_HandleExecutionState(boolean* shutdown_wr_status)
{
	/* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    switch (Rte_IrvRead_Runnable_Ssc_Main_EIRV_ExecutionState())
    {
        case SSC_INIT_MODE:
            Ssc_Main_HandleInitMode();
            break;

        case SSC_RUN_MODE:
            Ssc_Main_HandleRunMode();
            break;

        case SSC_SHUTDOWN_REQUEST_MODE:
            Ssc_Main_HandleShutdownRequestMode(shutdown_wr_status);
            break;

        case SSC_SHUTDOWN_MODE:
            /* Vote for shutdown to SUSD */
            (void)Rte_Write_PP_SSC_ShutdownPermission_SUSD_UserRequest(SSC_PERMITSHUTDOWN);
            break;

        default:
            /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
            Ssc_Internal_ErrorHook(ERR_SSC_MODE_VAR_OUT_OF_RANGE, (uint32) Rte_IrvRead_Runnable_Ssc_Main_EIRV_ExecutionState());
            break;
    }
}

/***********************************************************************************
 * Function name    : Ssc_Main_ProcessGHSMStatus
 * Description      : This function verifies and updates the GHSM status, and
 *                    handles SBAT validation if necessary.
 * Parameter in     : void
 * Return value     : void
 ************************************************************************************/
static FUNC(void, SUM_SSC_CODE) Ssc_Main_ProcessGHSMStatus(void)
{
    /* [$Satisfies $SDD_SSC 113][$Satisfies $SDD_SSC 582] [$Satisfies $SDD_SSC 581] */
    boolean tempWriteValidationCondition;
    /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
    tempWriteValidationCondition = Rte_IrvRead_RE_SSC_DID_SBAT_WriteData_EIRV_SSC_WriteValidationCondition();

    /* Verifies and updates the GHSM status */
    Ssc_VerifyGHSMStatus();

    /*
     * In case SBAT V1 or V2 is supported along with Secure Boot enabled, 
     * Before performing the SBAT validation, it is necessary to check the GHSM and Region Info validation statuses. 
    */
    if ((boolean)SSC_GHSM_SP_INIT_RESULT_OK == Ssc_GetGHSMStatus())
    {
        if ((boolean)SSC_GHSM_SP_PROCESS_COMPLETION == Ssc_GetGHSMCheckFinish())
        {
	        /* Check if a SBAT validation has not yet been performed */
            if (Ssc_GetSBATValidationTriggered() == FALSE)

            {
                 /*Start the validation  process for the first time during system startup. */
                 /* PRQA S 3469 1*/ /*Function-like macro defined by the RTE*/
                if ((Rte_CData_MAC_OPS_CAL() == SSC_MAC_OPS_CAL_DEV_ONLY_CAL_ALLOWED))
                {
                    SSC_Populate_SBAT_Image_Buffer_at_Init();
                    if(tempWriteValidationCondition == FALSE)
                    {
                        SSC_ValidationProcess(); 
                    }
                }
            }
            else
            {
                /*
                 * To cover when CSM returns CSM_BUSY.
                 * In cases where the CSM return value is not CSM_BUSY, the function can still be called
                 * according to runtime, but the internal logic will not process any actions.
                 */
                /* The validation process in progress.*/
                if(tempWriteValidationCondition == FALSE)
                {
                    SSC_ValidationProcess(); 
                }
            }

        }
    }

}
