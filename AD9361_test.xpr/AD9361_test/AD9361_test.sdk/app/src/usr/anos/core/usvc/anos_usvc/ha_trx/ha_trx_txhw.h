#ifndef __HA_TRX_TXHW_H_PROTECT
#define __HA_TRX_TXHW_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anostask.h"
#include "anosusvc.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++
#ifdef DEBUG_LOCAL_LOG_OUTPUT
#undef DEBUG_LOCAL_LOG_OUTPUT
#endif
#ifdef LOCAL_PRINTF
#undef LOCAL_PRINTF
#endif
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

    /*-------------------------------------------------------*\
                            Define
    \*-------------------------------------------------------*/
#define DISTINGUISH_CAT_RAT_MASK (0x0c)
    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_taskmd_t *Ha_TRX_TxHw_Task_Get_Taskmd(void);
    extern anos_err_t Ha_TRX_TxHw_Task_Add_To(anos_usvcd_t *thisSvc_ptr);
    extern anos_err_t Ha_TRX_TxHw_Task_Delete_From(anos_usvcd_t *thisSvc_ptr);
    extern anos_err_t Ha_TRX_TxHw_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr);
    extern anos_err_t Ha_TRX_TxHw_Task_Resum_From(anos_usvcd_t *thisSvc_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HA_TRX_TXHW_H_PROTECT

/*-------------------------------------------------------*\
                    Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/