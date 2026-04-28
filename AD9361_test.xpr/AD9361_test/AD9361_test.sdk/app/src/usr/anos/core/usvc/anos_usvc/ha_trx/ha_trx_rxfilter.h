#ifndef __HA_TRX_RXFILTER_H_PROTECT
#define __HA_TRX_RXFILTER_H_PROTECT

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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

    /*-------------------------------------------------------*\
                            Define
    \*-------------------------------------------------------*/
#define CAT_FRAME_MAIN_TYPE ANOS_CAT_FARME_MAIN_TYPE//(0xc)
#define PKTGEN_MAC_80211_CTRL_UNCOMPRESSED_BA_HDR_LEN (148U)
#define PKTGEN_MAC_80211_CTRL_COMPRESSED_BA_HDR_LEN (28U)
#define PKTGEN_MAC_80211_CTRL_BAR_HDR_LEN (20U)
    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_taskmd_t *Ha_TRX_RxFilter_Task_Get_Taskmd(void);
    extern anos_err_t Ha_TRX_RxFilter_Task_Add_To(anos_usvcd_t *thisSvc_ptr);
    extern anos_err_t Ha_TRX_RxFilter_Task_Delete_From(anos_usvcd_t *thisSvc_ptr);
    extern anos_err_t Ha_TRX_RxFilter_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr);
    extern anos_err_t Ha_TRX_RxFilter_Task_Resum_From(anos_usvcd_t *thisSvc_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HA_TRX_RXFILTER_H_PROTECT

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