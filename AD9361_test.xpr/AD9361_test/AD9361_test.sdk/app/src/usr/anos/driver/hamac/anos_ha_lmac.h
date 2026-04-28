#ifndef __ANOS_HA_LMAC_H_PROTECT
#define __ANOS_HA_LMAC_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "anosdef.h" // 包含ANOS基础类型定义
#include "anossem.h" // 包含ANOS信号量定义
#include "csma_lmac.h"
#include "ha_cat_lmac_tx.h"
#include "anos_arbiter.h"
#include "ha_lmac_rx_reg.h"
#include "ha_xat_dma_fifo.h"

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

/**
 * @brief 设置接收待传输队列信号量
 * @see 接收等待传输队列 g_anosRxWaitRcvList_ptr hy_rxfilter_svc
 * 		hy_dorx
 */
#define _anos_cat_rx_sr_set_sem() anos_sem_set(&g_anos_HaRxSrSem)

/**
 * @brief 获取待传输队列信号量
 * @see 接收等待传输队列 g_anosRxWaitRcvList_ptr hy_rxfilter_svc
 * 		hy_dorx
 */
#define _anos_cat_rx_sr_get_sem() anos_sem_get(&g_anos_HaRxSrSem, 0)

    extern anos_sem_t g_anos_HaRxSrSem;



    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    extern anos_err_t anos_ha_lmac_hw_init(void);


#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_HA_LMAC_H_PROTECT
