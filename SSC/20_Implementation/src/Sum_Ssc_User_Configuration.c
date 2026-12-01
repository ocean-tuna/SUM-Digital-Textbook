
/* SUM_SSC  User Configuration File. */
#include "Sum_Ssc_Private.h"

boolean Ssc_user_IpduSend_Callback(uint32 index);
void Ssc_ErrorHook(uint32 errorcode, uint32 data);

/* ErrorHook is called for numerous error conditions defined in sum_ssc.h.  */
/* PRQA S 3206 3*/ /* This function is being used by customers and the arguments are used. */
void Ssc_ErrorHook(uint32 errorcode, uint32 data)
{
	/* User defined Function */
	/* if the errorcode indicates that a fatal error has occurred, the SSC cannot continue. */
	if  ((errorcode & ERR_SSC_FATAL_ERROR_BIT) != 0u)
	{
		/* Fatal error, the SSC cannot continue executing.  Perhaps a reset makes sense based on 
		** the specific error. */
		while(1){}
	}
	else
	{
		/* Non Fatal Error, SSC can continue, but a DTC may need to be logged. */
	}
}

/*
** The application needs to populate this function to allow the SSC access to a microsecond timebase.
** This function is used when the CSM is busy.
** Ideally, the application should switch to another active task for the time specified.
** NOTE:  This function MUST be re-entrant.
*/
/* PRQA S 3206 3*/ /* PRQA S 1532 1*/ /* This function is being used by customers and the arguments are used. */
void Ssc_external_time_delay(uint32 microseconds)
{
    /* temporary  */
	uint32 i;
	for (i = 0; i < 200U; i++)
	{
		Ssc_ErrorHook(0U,0U);
	}
}

/**********************************************************************
* Callback in Async case for Event-Periodic messages.
* allows SSC to understand if IpduSend should be called or not.
* Ssc passes in index of message.  User can indicate whether IpduSend should be
* called or not.  FALSE = Do not call IpduSend.
***********************************************************************/
 /* PRQA S 1503 3*/ /* This function is being used by customers and the arguments are used. */
 /* PRQA S 3206 3*/ /* This function is being used by customers and the arguments are used. */
 /* PRQA S 2996 3*/ /* This function is being used by customers so the content can be changed. */
boolean Ssc_user_IpduSend_Callback(uint32 index)
{
	return (FALSE);
}
