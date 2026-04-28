#ifndef ___H_PROTECT
#define ___H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h"
#include "anostask.h"
#include "anosusvc.h"
#include "anospktd.h"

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

    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

extern anos_taskmd_t *Linux_to_Rtos_AmpRx_Task_Get_Taskmd(void);
extern anos_err_t Linux_to_Rtos_AmpRx_Task_Add_To(anos_usvcd_t *thisSvc_ptr);
extern anos_err_t Linux_to_Rtos_AmpRx_Task_Delete_From(anos_usvcd_t *thisSvc_ptr);
extern anos_err_t Linux_to_Rtos_AmpRx_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr);
extern anos_err_t Linux_to_Rtos_AmpRx_Task_Resum_From(anos_usvcd_t *thisSvc_ptr);
/*
 * 给后续 RAT DMA 提交路径使用：
 * Linux AMP block 在这里先和 pktd 绑定，
 * 到 XBSP_SGDMA_RAT_Tx_BDRing_To_Hw() 再 detach 出来，放进 BD->ID。
 */
extern anos_err_t Linux_to_Rtos_Amp_Blk_Bind(anos_pktd_t *pktd_ptr, uint32_t blk_idx);
extern uint32_t Linux_to_Rtos_Amp_Blk_Detach(anos_pktd_t *pktd_ptr);
extern void Linux_to_Rtos_Notify_Linux_Free(uint32_t blk_idx);
#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif ___H_PROTECT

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