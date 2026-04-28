/*---------------------------*\
            Include
\*---------------------------*/
#include "anoscore.h"
#include "anosratlmac.h"
#include "xbsp_sgdma.h"
#include "xbsp_scutimer.h"
#include "csma_lmac.h"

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

    anos_err_t ANOS_RAT_LMAC_Trans(anos_pktd_t *f_enqElem_ptr)
    {

        anos_err_t r;
        // uint16_t signal_len;

        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: the pkt is going to trans is NULL in ANOS_RAT_LMAC_Trans !\n\r");
            return ANOS_ERROR;
        }

        r = ANOS_Pktd_RAT_Tx_Wait_TransQ_Enq(f_enqElem_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: RAT Tx Wait Trans Queue enqueue failed in ANOS_RAT_LMAC_Trans !\n\r");
            return ANOS_ERROR;
        }

        return ANOS_EOK;
    }

    // /** 
    //  * @brief xxx
    //  * @param f_xxx xxx
    //  *        有效参数: 
    //  *        - \b XXX
    //  * @return None
    //  * @note 未测试
    //  */
    // anos_err_t ANOS_RAT_LMAC_Recv_Proc(anos_pktd_t *f_pktd_ptr){

    // }

#ifdef __cplusplus
}
#endif // Compatible C++
