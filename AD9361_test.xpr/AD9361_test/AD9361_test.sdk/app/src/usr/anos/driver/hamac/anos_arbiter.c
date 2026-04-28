/*---------------------------*\
            Include
\*---------------------------*/
#include "anos_arbiter.h"    // 仲裁器驱动
#include "anos_ha_lmacdef.h" // MAC层基础定义
#include "xbsp_scugic.h"     // 中断控制器驱动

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

    static void _anos_arbiter_error_handler(void); // 仲裁器错误中断处理

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief 仲裁器错误中断处理
     * @note 操作流程:
     *       1. 读取仲裁错误代码
     *       2. 复位基带
     *       3. 清除中断标志
     */
    static void _anos_arbiter_error_handler(void)
    {
        uint32_t arbiter_error_code = ANOS_Arbiter_Read_Info_Code();
        uint32_t arbiter_to_bb_info = (arbiter_error_code & CREG_ARBITER_TO_BASEBAND_INFO_MASK) >> CREG_ARBITER_TO_BASEBAND_INFO_OFFSET;

        if (arbiter_error_code & CREG_ARBITER_BRAM_ERROR_MASK)
        {
            LOCAL_PRINTF("ERR: catch arbiter error the error code is 0x%x, the info to baseband is 0x%x\n\r", (arbiter_error_code & CREG_ARBITER_BRAM_ERROR_MASK), arbiter_to_bb_info);
        }
        if (arbiter_error_code & CREG_ARBITER_BASEBAND_ERROR_MASK)
        {
            LOCAL_PRINTF("ERR: catch arbiter error the error code is 0x%x, the info to baseband is 0x%x\n\r", (arbiter_error_code & CREG_ARBITER_BASEBAND_ERROR_MASK), arbiter_to_bb_info);
        }
        if (arbiter_error_code & CREG_ARBITER_LENGTH_ERROR_MASK)
        {
            LOCAL_PRINTF("ERR: catch arbiter error the error code is 0x%x, the info to baseband is 0x%x\n\r", (arbiter_error_code & CREG_ARBITER_LENGTH_ERROR_MASK), arbiter_to_bb_info);
        }
        if (arbiter_error_code & CREG_ARBITER_REQUEST_ERROR_MASK)
        {
            LOCAL_PRINTF("ERR: catch arbiter error the error code is 0x%x, the info to baseband is 0x%x\n\r", (arbiter_error_code & CREG_ARBITER_REQUEST_ERROR_MASK), arbiter_to_bb_info);
        }
        if (arbiter_error_code & CREG_ARBITER_STATE_ERROR_MASK)
        {
            LOCAL_PRINTF("ERR: catch arbiter error the error code is 0x%x, the info to baseband is 0x%x\n\r", (arbiter_error_code & CREG_ARBITER_STATE_ERROR_MASK), arbiter_to_bb_info);
        }

        ANOS_Arbiter_Baseband_Soft_Do_Reset();
        ANOS_Arbiter_Baseband_Soft_Undo_Reset();

        ANOS_Arbiter_It_Clear();

        return;
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief 仲裁器中断初始化
     * @param None
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 初始化成功
     *         - ANOS_ERROR: 初始化失败(如全局中断控制器未初始化)
     * @note 该函数初始化仲裁器的中断配置,包括错误中断的优先级 触发类型和处理函数:
     *       - 配置仲裁器错误中断(BRAM 基带 长度错误)到全局中断控制器(GIC).
     *       - 操作流程:
     *         1. 设置仲裁器错误中断的优先级(0x20)和触发类型(上升沿触发,0x1).
     *         2. 连接错误中断处理函数 `_anos_arbiter_error_handler`.
     *         3. 启用仲裁器错误中断.
     *         4. 初始化仲裁器中断状态:先禁用所有错误中断(BRAM 基带 长度),再重新启用.
     *       - 不建议在中断上下文调用,因可能涉及复杂的中断控制器操作.
     *       - 前置条件:全局中断控制器 `g_scugic` 必须已初始化.
     */
    anos_err_t _anos_arbiter_err_it_init(void)
    {
        uint32_t r;
        /*---------- 仲裁器错误中断配置 ----------*/
        XScuGic_SetPriorityTriggerType(&g_scugic, ARBITER_ERROR_INTC_ID, ANOS_CAT_ARBITER_ERR_INTC_PRIORITY, ANOS_CAT_ARBITER_ERR_INTC_TRIGGER);

        r = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic, ARBITER_ERROR_INTC_ID,
                                          (Xil_ExceptionHandler)_anos_arbiter_error_handler,
                                          ANOS_NULL);
        if (r != XST_SUCCESS)
        {
            LOCAL_PRINTF("ERR: Arbiter Init failed in _anos_arbiter_err_it_init !\n\r");
            return ANOS_ERROR;
        }

        XScuGic_Enable(&g_scugic, ARBITER_ERROR_INTC_ID);

        /*---------- 仲裁器中断状态初始化 ----------*/
        // 先禁用所有仲裁器错误中断
        ANOS_Arbiter_Bram_Err_Intc_Disable();     // BRAM错误
        ANOS_Arbiter_Baseband_Err_Intc_Disable(); // 基带错误
        ANOS_Arbiter_Length_Err_Intc_Disable();   // 长度错误
        ANOS_Arbiter_Req_Err_Intc_Disable();      // CAT 请求错误
        ANOS_Arbiter_State_Err_Intc_Disable();    // 仲裁器状态错误

        // 重新启用仲裁器错误中断
        ANOS_Arbiter_Bram_Err_Intc_Enable();
        ANOS_Arbiter_Baseband_Err_Intc_Enable();
        ANOS_Arbiter_Length_Err_Intc_Enable();
        ANOS_Arbiter_Req_Err_Intc_Enable();
        ANOS_Arbiter_State_Err_Intc_Enable();

        ANOS_Set_RAT_CH_IDLE_Period(CREG_RAT_ACTURAL_USED);

        ANOS_Set_PHY_Trans_Wait_Time(CREG_PHY_MAX_TRANS_WAIT_TIME);

        ANOS_Set_PHY_Trans_Inter(10);

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
