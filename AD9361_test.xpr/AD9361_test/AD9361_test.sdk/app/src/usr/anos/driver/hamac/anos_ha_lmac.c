/*---------------------------*\
            Include
\*---------------------------*/
#include "anos_ha_lmac.h"
#include "anos_ha_lmacdef.h"
#include "anospktd.h"    // 数据包描述符处理
#include "xbsp_scugic.h" // 中断控制器驱动
#include "anossem.h"
#include "csma_lmac.h"
#include "ha_cat_lmac_tx.h"
#include "anos_arbiter.h"
#include "ha_lmac_rx_reg.h"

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

    /**
     * @brief 收端接收包信号量
     * @note 用于在 hy_rxfilter_svc 内的 hy_dorx 任务查看接收待传
     * 		输队列内部包数量
     * @see 接收等待传输队列 g_anosRxWaitRcvList_ptr
     */
    anos_sem_t g_anos_HaRxSrSem = {0};

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    // 中断服务例程声明
    static void _anos_ha_lmac_rx_sr_handler(void);  // 接收正常中断处理
    static void _anos_ha_lmac_rx_err_handler(void); // 接收错误中断处理
    static anos_err_t _anos_ha_lmac_rx_sr_it_init(void);
    static anos_err_t _anos_ha_lmac_rx_err_it_init(void);
    static anos_err_t _anos_ha_lmac_rx_it_init(void);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    // /**
    //  * @brief 接收正常中断服务例程
    //  * @param None
    //  * @return None
    //  * @note 该函数处理 ANOS 系统中 802.11 MAC 层的接收正常中断,用于接收数据包并加入接收等待队列:
    //  *       - 主要处理流程:
    //  *         1. 设置接收忙状态(通过 `ANOS_HA_Set_Rx_Ack_Status`).
    //  *         2. 获取接收参数,包括总数据长度(`len`) 当前包序号(`pkt_num`)和剩余包数量(`left_pkt_num`).
    //  *         3. 分配数据包缓冲区(扣除 802.11 MAC 头长度).
    //  *         4. 将数据包加入接收等待队列(`ANOS_Pktd_Rx_Wait_RcvL_Add`).
    //  *         5. 设置信号量(通过 `_anos_cat_rx_sr_set_sem`),通知接收任务.
    //  *         6. 触发下一次接收请求(通过 `ANOS_HA_Set_Rx_Require_Status`).
    //  *       - 该函数为中断服务例程,需保持高效执行,避免复杂操作.
    //  *       - 错误处理:
    //  *         - 若数据包分配失败,记录错误日志.
    //  *         - 若队列添加失败,记录错误日志.
    //  *       - 前置条件:
    //  *         - 全局中断控制器已初始化.
    //  *         - `ANOS_Pktd_Alloc` 和 `ANOS_Pktd_Rx_Wait_RcvL_Add` 函数可用.
    //  *       - 不建议在非中断上下文调用.
    //  */
    // static void _anos_ha_lmac_rx_sr_handler(void)
    // {
    //     uint16_t len;
    //     uint8_t left_pkt_num;
    //     uint8_t pkt_num;
    //     anos_err_t r;
    //     anos_pktd_t *pktd_rx_wait_trans;

    //     // 更新接收状态
    //     ANOS_HA_Set_Rx_Ack_Status();

    //     // 获取接收参数
    //     len = ANOS_HA_Get_Rx_Len();                    // MAC 帧总数据长度
    //     left_pkt_num = ANOS_HA_Get_Rx_Left_Capacity(); // FIFO 剩余容量

    //     // 分配数据包缓冲区(扣除MAC头长度)
    //     pktd_rx_wait_trans = ANOS_Pktd_Alloc(e_pktd_alloc_80211mac, len - ANOS_80211_MAC_HDR_LEN);
    //     if (pktd_rx_wait_trans == ANOS_NULL)
    //     {
    //         LOCAL_PRINTF("ERR: allocate new pktd failed in Rx handler!\n\r");
    //         return;
    //     }

    //     // 将数据包加入接收队列
    //     r = ANOS_Pktd_Rx_Wait_RcvL_Add(pktd_rx_wait_trans);
    //     if (r != ANOS_EOK)
    //     {
    //         LOCAL_PRINTF("ERR: add new pktd to Rx_Wait_RcvL failed in Rx handler!\n\r");
    //         return;
    //     }

    //     // 设置接收等待传输信号量,等待其他任务开启DMA传输
    //     _anos_cat_rx_sr_set_sem();

    //     // 触发下一次接收请求
    //     ANOS_HA_Set_Rx_Require_Status();

    //     return;
    // }

    // /**
    //  * @brief 接收错误中断处理
    //  * @param None
    //  * @return None
    //  * @note 该函数处理 ANOS 系统中 802.11 MAC 层的接收错误中断,用于捕获和清除接收错误:
    //  *       - 操作流程:
    //  *         1. 读取错误代码(通过 `ANOS_HA_Get_Rx_Err_Code`),记录接收错误类型.
    //  *         2. 清除中断标志(通过 `ANOS_HA_Rx_It_Clear`),防止重复触发.
    //  *       - 该函数为中断服务例程,需保持高效执行,避免复杂操作.
    //  *       - 错误处理:当前仅读取错误代码,建议后续添加错误日志或恢复机制.
    //  *       - 前置条件:
    //  *         - 全局中断控制器已初始化.
    //  *         - `ANOS_HA_Get_Rx_Err_Code` 和 `ANOS_HA_Rx_It_Clear` 函数可用.
    //  *       - 不建议在非中断上下文调用.
    //  */
    // static void _anos_ha_lmac_rx_err_handler(void)
    // {
    //     uint8_t rx_error_code = ANOS_HA_Get_Rx_Err_Code();
    //     LOCAL_PRINTF("ERR: catch lmac rx error, the error code is %d.\n\r", rx_error_code);
    //     ANOS_HA_Rx_It_Clear(); // 必须清除中断标志
    //     return;
    // }

    // /**
    //  * @brief xxx
    //  * @param f_xxx xxx
    //  *        有效参数:
    //  *        - \b XXX
    //  * @return None
    //  * @note 未测试
    //  */
    // static anos_err_t _anos_ha_lmac_rx_sr_it_init(void)
    // {
    //     uint32_t r;
    //     // 初始化信号量
    //     anos_sem_init(&g_anos_HaRxSrSem, 0);

    //     // 接收上报中断配置
    //     XScuGic_SetPriorityTriggerType(&g_scugic, ANOS_CAT_RX_INTC_ID,
    //                                    ANOS_CAT_RX_INFO_INTC_PRIORITY, // 优先级 (0x00-0xF8, step 0x08)
    //                                    ANOS_CAT_RX_INFO_INTC_TRIGGER   // 触发类型 (0x1=上升沿触发)
    //     );
    //     r = XScuGic_Connect(&g_scugic, ANOS_CAT_RX_INTC_ID,
    //                         (Xil_ExceptionHandler)_anos_ha_lmac_rx_sr_handler,
    //                         ANOS_NULL);
    //     if (r != XST_SUCCESS)
    //     {
    //         LOCAL_PRINTF("ERR: Rx LMAC Sr Init failed in _anos_ha_lmac_rx_sr_it_init !\n\r");
    //         return ANOS_ERROR;
    //     }

    //     XScuGic_Enable(&g_scugic, ANOS_CAT_RX_INTC_ID);
    //     // 初始化接收状态机(允许PL上报包长)
    //     ANOS_HA_Set_Rx_Require_Status();

    //     return ANOS_EOK;
    // }

    // /**
    //  * @brief xxx
    //  * @param f_xxx xxx
    //  *        有效参数:
    //  *        - \b XXX
    //  * @return None
    //  * @note 未测试
    //  */
    // static anos_err_t _anos_ha_lmac_rx_err_it_init(void)
    // {

    //     uint32_t r;
    //     // 接收错误中断配置
    //     XScuGic_SetPriorityTriggerType(&g_scugic, ANOS_CAT_RX_ERROR_INTC_ID, ANOS_CAT_RX_ERR_INTC_PRIORITY, ANOS_CAT_RX_ERR_INTC_TRIGGER);
    //     r = XScuGic_Connect(&g_scugic, ANOS_CAT_RX_ERROR_INTC_ID,
    //                         (Xil_ExceptionHandler)_anos_ha_lmac_rx_err_handler,
    //                         ANOS_NULL);
    //     if (r != XST_SUCCESS)
    //     {
    //         LOCAL_PRINTF("ERR: Rx LMAC Err Init failed in _anos_ha_lmac_rx_err_it_init !\n\r");
    //         return ANOS_ERROR;
    //     }
    //     XScuGic_Enable(&g_scugic, ANOS_CAT_RX_ERROR_INTC_ID);

    //     return ANOS_EOK;
    // }

    // /**
    //  * @brief xxx
    //  * @param f_xxx xxx
    //  *        有效参数:
    //  *        - \b XXX
    //  * @return None
    //  * @note 未测试
    //  */
    // static anos_err_t _anos_ha_lmac_rx_it_init(void){

    //     anos_err_t r;

    //     r = _anos_ha_lmac_rx_err_it_init();
    //     if(r != ANOS_EOK){
    //         LOCAL_PRINTF("ERR: Rx LMAC Err Init failed!\n\r");
    //         return ANOS_ERROR;
    //     }

    //     r = _anos_ha_lmac_rx_sr_it_init();
    //     if(r != ANOS_EOK){
    //         LOCAL_PRINTF("ERR: Rx LMAC Sr Init failed!\n\r");
    //         return ANOS_ERROR;
    //     }

    //     return ANOS_EOK;
    // }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /**
     * @brief MAC 中断系统初始化
     * @param None
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 初始化成功
     *         - ANOS_ERROR: 初始化失败(如全局中断控制器未初始化或信号量初始化失败)
     * @note 该函数初始化 ANOS 系统中 802.11 MAC 层的中断系统,配置接收 错误和发送相关的中断通道:
     *       - 初始化流程:
     *         1. 初始化接收信号量 `g_anos_HaRxSrSem`,初始值为 0,用于同步接收任务.
     *         2. 配置四个中断通道(接收上报 接收错误 仲裁器错误 发送错误).
     *         3. 设置中断优先级和触发类型.
     *         4. 连接中断处理函数(分别指向 `_anos_ha_lmac_rx_sr_handler` `_anos_ha_lmac_rx_err_handler` `_anos_cat_lmac_tx_err_handler`).
     *         5. 初始化接收状态机,触发初始接收请求(通过 `ANOS_HA_Set_Rx_Require_Status`).
     *       - 该函数为系统初始化函数,需在 MAC 层硬件初始化后调用.
     *       - 错误处理:当前未检查中断控制器状态,建议添加 `g_scugic` 初始化验证.
     *       - 前置条件:
     *         - 全局中断控制器 `g_scugic` 必须已初始化.
     *         - MAC 层硬件已完成基本配置.
     */
    anos_err_t anos_ha_lmac_hw_init(void)
    {

        anos_err_t r;

        r = _anos_arbiter_err_it_init();
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: arbiter intc init failed in anos_ha_lmac_hw_init !\n\r");
            return ANOS_ERROR;
        }

        // r = _anos_ha_lmac_rx_it_init();
        // if(r != ANOS_EOK){
        //     LOCAL_PRINTF("ERR: anos ha lmac intc init failed in anos_ha_lmac_hw_init !\n\r");
        //     return ANOS_ERROR;
        // }

        r = _anos_cat_lmac_tx_err_it_init();
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: anos ha cat lmac tx intc init failed in anos_ha_lmac_hw_init !\n\r");
            return ANOS_ERROR;
        }

        //        rat_lowmac_hw_init();
        ANOS_HA_RAT_Init();
        // uint8_t bssid[6] = {0x22, 0xcc, 0x25, 0x71, 0x06, 0xbb};

        // ANOS_HA_Rx_Beacon_Cfg_Data(bssid, 6 - 1);

        return ANOS_EOK;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
