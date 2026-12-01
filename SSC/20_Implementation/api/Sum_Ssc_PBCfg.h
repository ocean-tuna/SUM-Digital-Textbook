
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
 * Description : Module configuration header file for post-build configuration
 *-----------------------------------------------------------------------------
 * END: Banner
 ******************************************************************************
 */

#ifndef Sum_Ssc_PBCfg_H
#define Sum_Ssc_PBCfg_H

#include "Rte_SUM_SSC_IVNA.h"

/*Functions to return which entries are enabled in the MACT*/

extern FUNC(boolean, SUM_SSC_CODE) Ssc_Rte_CData_Farm_17179871423(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Rte_CData_IO_Aggregator2_17179869287(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Rte_CData_IO_Aggregator2_17179869288(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Rte_CData_Farm_17179871522(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Rte_CData_IO_Aggregator2_25769804890(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Rte_CData_Farm_25769804880(void);
extern FUNC(boolean, SUM_SSC_CODE) Ssc_Rte_CData_Farm_25769804990(void);


#endif /* Sum_Ssc_PBCfg_H */
