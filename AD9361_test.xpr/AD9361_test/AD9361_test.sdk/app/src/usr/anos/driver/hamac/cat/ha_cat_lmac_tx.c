/*---------------------------*\
            Include
\*---------------------------*/
#include "ha_cat_lmac_tx.h"
#include "anos_ha_lmacdef.h"
#include "xbsp_scugic.h" // 中断控制器驱动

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
                          Static PV
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static void _anos_cat_lmac_tx_err_handler(void); // 发送错误中断处理

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief 发送错误中断处理
     * @param None
     * @return None
     * @note 该函数处理 ANOS 系统中 802.11 MAC 层的发送错误中断,用于捕获和清除发送错误:
     *       - 操作流程:
     *         1. 读取发送错误代码(通过 `ANOS_CAT_Get_Tx_Err_Code`),记录发送错误类型.
     *         2. 清除中断标志(通过 `ANOS_CAT_Tx_It_Clear`),防止重复触发.
     *       - 该函数为中断服务例程,需保持高效执行,避免复杂操作.
     *       - 错误处理:当前仅读取错误代码,建议后续添加错误日志或恢复机制.
     *       - 前置条件:
     *         - 全局中断控制器已初始化.
     *         - `ANOS_CAT_Get_Tx_Err_Code` 和 `ANOS_CAT_Tx_It_Clear` 函数可用.
     *       - 不建议在非中断上下文调用.
     */
    static void _anos_cat_lmac_tx_err_handler(void)
    {
        int tx_error_code = ANOS_CAT_Get_Tx_Err_Code();
        LOCAL_PRINTF("ERR: catch cat lmac tx error, the error code is %d.\n\r", tx_error_code);
        ANOS_CAT_Tx_It_Clear();
        return;
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    anos_err_t _anos_cat_lmac_tx_err_it_init(void)
    {
        uint32_t r;
        // 发送错误中断配置
        XScuGic_SetPriorityTriggerType(&g_scugic, ANOS_CAT_TX_ERROR_INTC_ID, ANOS_CAT_TX_ERR_INTC_PRIORITY, ANOS_CAT_TX_ERR_INTC_TRIGGER);
        r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic, ANOS_CAT_TX_ERROR_INTC_ID,
                                          (Xil_ExceptionHandler)_anos_cat_lmac_tx_err_handler,
                                          ANOS_NULL);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Hybrid Access CAT LMAC Tx Init failed in _anos_cat_lmac_tx_err_it_init !\n\r");
            return ANOS_ERROR;
        }

        XScuGic_Enable(&g_scugic, ANOS_CAT_TX_ERROR_INTC_ID);

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
