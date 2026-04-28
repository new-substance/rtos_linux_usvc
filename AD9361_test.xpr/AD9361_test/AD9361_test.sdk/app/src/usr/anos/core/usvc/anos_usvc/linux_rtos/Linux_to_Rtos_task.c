/*---------------------------*\
            Include
\*---------------------------*/
#include "Linux_to_Rtos_Task.h"	  //"this_task.h"
#include "Linux_to_Rtos_svc.h" //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"
#include "anospktd.h"
#include "anoslist.h"

#include "amp_service.h"
#include "amp_printf.h"
#include "cmm_ocm.h"
#include "cmm_block.h"
#include "platform.h"

#include "xpseudo_asm_gcc.h"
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

#define Linux_to_Rtos_Task_TASK_NAME "svct#-Linux_to_Rtos_Task"
#define Linux_to_Rtos_Task_TASK_TYPE e_tType_autoDelete
#define Linux_to_Rtos_Task_TASK_PRIORITY e_tPriority_1
#define LEN_CONFIG_REG 8
#define LEN_PHY_HEADER 16
    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /**
     * @brief 本主线程任务管理描述符
     */
    static anos_taskmd_t *fg_taskmd_ptr = ANOS_NULL;

    /*
    * pktd_uid -> blk_idx
    * Linux 发来的 AMP block 在这里先绑定到 pktd，
    * 后续 RAT DMA 提交时再 detach，放进 BD->ID。
    */
    static uint32_t g_linux_amp_pktd_blk_map[ANOS_PKTD_MAXNUM + 1] = {0};

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

    static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr);
    static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
    static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

    static anos_bool_t linux_amp_ring_has_data(void);
    static int linux_amp_ring_peek(ipc_block_handle_t *blk_ptr);
    static void linux_amp_ring_consume(void);

    static anos_err_t linux_amp_drain_to_wait_proc(anos_usvcd_t *thisSvc_ptr);
    static anos_err_t linux_amp_block_to_pktd(ipc_block_handle_t blk, anos_pktd_t **pktd_pptr);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    static anos_bool_t linux_amp_ring_has_data(void)
    {
        if (ocm == ANOS_NULL)
            return ANOS_FALSE;

        dsb();
        return (ocm->C1_net_ring.head != ocm->C1_net_ring.tail) ? ANOS_TRUE : ANOS_FALSE;
    }

    static int linux_amp_ring_peek(ipc_block_handle_t *blk_ptr)
    {
        if (blk_ptr == ANOS_NULL || ocm == ANOS_NULL)
            return -1;

        dsb();
        if (ocm->C1_net_ring.head == ocm->C1_net_ring.tail)
            return -1;

        *blk_ptr = (ipc_block_handle_t)ocm->C1_net_ring.pkts_idx[ocm->C1_net_ring.tail];
        return 0;
    }

    static void linux_amp_ring_consume(void)
    {
        if (ocm == ANOS_NULL)
            return;

        ocm->C1_net_ring.tail = QUICK_MOD(ocm->C1_net_ring.tail + 1, NUM_NBUF);
        dsb();
    }

    /*
    * Linux 发来的 raw 数据布局：
    * [ dma_reg(4) | rts_cts_reg(4) | phy_hdr(16) | 80211_mac... | pad ]
    *
    * 这里按你前面规划的 WiFi/RAT 路径来组 pktd：
    * - m_pbuf_start_offset_ptr 指向 phy_hdr 起点
    * - 前面保留 8 字节给 [dma_reg|rts_cts_reg]
    */
    static anos_err_t linux_amp_block_to_pktd(ipc_block_handle_t blk, anos_pktd_t **pktd_pptr)
    {
        uint32_t total_len = 0;
        uint32_t actual_len = 0;
        anos_pktd_t *pktd_ptr = ANOS_NULL;
        uint8_t *raw_dst_ptr = ANOS_NULL;

        if (pktd_pptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: linux_amp_block_to_pktd invalid out ptr\n\r");
            return ANOS_ERROR;
        }

        *pktd_pptr = ANOS_NULL;

        total_len = ipc_block_get_total_len(blk);
        if (total_len == 0)
        {
            LOCAL_PRINTF("ERR: linux_amp_block_to_pktd total_len=0\n\r");
            return ANOS_ERROR;
        }

        pktd_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, total_len);
        if (pktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: linux_amp_block_to_pktd alloc pktd failed\n\r");
            return ANOS_ERROR;
        }

        /*
        * 关键点：
        * raw 数据前 8 字节是 config header，
        * 所以复制起始地址放在 m_pbuf_start_offset_ptr 前面 8 字节。
        *
        * 如果你的 pktd allocator 没有给足 headroom，
        * 这里要改成你真实的“包首地址”成员。
        */
        raw_dst_ptr = ((uint8_t *)pktd_ptr->m_pbuf_start_offset_ptr) ;

        if (ipc_block_read_data(blk, raw_dst_ptr, total_len, &actual_len) < 0 || actual_len != total_len)
        {
            LOCAL_PRINTF("ERR: linux_amp_block_to_pktd read AMP block failed\n\r");
            ANOS_Pktd_Free_ItMask(pktd_ptr);
            return ANOS_ERROR;
        }

        /*
        * 下面这些字段按你前面规划的 Linux WiFi -> baremetal RAT 路径设置。
        */
        pktd_ptr->m_payload_start_ptr = pktd_ptr->m_pbuf_start_offset_ptr;
        pktd_ptr->m_payloadLen = total_len ;
        pktd_ptr->m_payload_end_ptr = pktd_ptr->m_payload_start_ptr + pktd_ptr->m_payloadLen - 1;

        /* 修改处 1: 绑定 SDR 配置头 (前 8 字节) */
        pktd_ptr->m_rat_cfg_hdr_ptr = (rat_cfg_hdr *)(pktd_ptr->m_pbuf_start_offset_ptr);

        /* 修改处 2: 绑定混合物理头 (偏移 8 字节) */
        pktd_ptr->m_hyPhyCtrl_ptr =
            (hybrid_phy_ctrl_t *)(pktd_ptr->m_pbuf_start_offset_ptr + LEN_CONFIG_REG);

        /* 修改处 3: 绑定 802.11 MAC 头 (偏移 8+16=24 字节) */
        pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr =
            (ieee80211_mac_hdr_t *)(pktd_ptr->m_pbuf_start_offset_ptr + LEN_CONFIG_REG + LEN_PHY_HEADER);

        /* 修改处 4: 补全包状态标记, 确保后续 RAT 硬件驱动能正确识别包属性 */
        // 标记含有 PHY 头和 MAC 头组份
        anos_pkt_set_pkt_csts(pktd_ptr, ANOS_PKTD_COMPONENTS_WITH_HPHYHDR_DATA_MASK | ANOS_PKTD_COMPONENTS_WITH_MACHDR_DATA_MASK);
        // 标记为 802.11 协议包
        anos_pkt_set_pkt_psts(pktd_ptr, ANOS_PKTD_PROTOCOL_IS_80211_PKT);
        // 标记为待发送(Outgoing)模式
        anos_pkt_set_pkt_comm_mod(pktd_ptr, ANOS_PACKET_COMM_MOD_OUTGOING);
        // 记录 Trace 信息: 已进入 TX 待处理链表
        anos_pktd_process_trace(pktd_ptr, ANOS_PKTD_PROCESS_IN_TX_WAIT_PROC_LIST_MASK);

        *pktd_pptr = pktd_ptr;
        return ANOS_EOK;
    }

    static anos_err_t linux_amp_drain_to_wait_proc(anos_usvcd_t *thisSvc_ptr)
    {
        while (linux_amp_ring_has_data() == ANOS_TRUE)
        {
            ipc_block_handle_t blk;
            anos_pktd_t *pktd_ptr = ANOS_NULL;
            anos_err_t r;

            if (linux_amp_ring_peek(&blk) != 0)
                break;

            if (blk == INVALID_BLOCK_HANDLE)
            {
                LOCAL_PRINTF("ERR: linux_amp_drain_to_wait_proc invalid blk\n\r");
                return ANOS_ERROR;
            }

            r = linux_amp_block_to_pktd(blk, &pktd_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: linux_amp_drain_to_wait_proc block_to_pktd failed\n\r");
                return ANOS_ERROR;
            }

            r = Linux_to_Rtos_Amp_Blk_Bind(pktd_ptr, (uint32_t)blk);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: linux_amp_drain_to_wait_proc bind blk failed\n\r");
                ANOS_Pktd_Free_ItMask(pktd_ptr);
                return ANOS_ERROR;
            }

            /*
            * 这里先只入统一待处理发送链表，
            * 后续继续交给 ha_trx_txhw：
            *   Tx_Wait_ProcL -> CAT/RAT wait trans -> SGDMA -> HW
            */
            r = ANOS_Pktd_Tx_Wait_ProcL_Add(pktd_ptr);
            if (r != ANOS_EOK)
            {
                LOCAL_PRINTF("ERR: linux_amp_drain_to_wait_proc add wait proc failed\n\r");
                (void)Linux_to_Rtos_Amp_Blk_Detach(pktd_ptr);
                ANOS_Pktd_Free_ItMask(pktd_ptr);
                return ANOS_ERROR;
            }

            linux_amp_ring_consume();
        }

        return ANOS_EOK;
    }


    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
     */
    static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
        anos_err_t r;

        if (f_thisTaskmd_ptr == ANOS_NULL || thisSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Linux_to_Rtos_AmpRx _task invalid\n\r");
            return;
        }

        r = linux_amp_drain_to_wait_proc(thisSvc_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Linux_to_Rtos_AmpRx drain failed\n\r");
            return;
        }

        if (linux_amp_ring_has_data() == ANOS_FALSE)
            Linux_to_Rtos_svc_Clear_AmpRx_Pending();

        return;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
     */
    static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr)
    {
        anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_para_ptr;

        if (thisSvc_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Linux_to_Rtos_AmpRx _task_ast invalid\n\r");
            return e_tAssert_err;
        }

        if (Linux_to_Rtos_svc_Is_AmpRx_Pending() == ANOS_TRUE)
            return e_tAssert_run;

        return e_tAssert_wait;
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
     */
    static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        if (f_thisTaskmd_ptr == ANOS_NULL ||
            f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL ||
            f_usrPara_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _task_init[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
            return;
        }
        int i;
        for (i = 0; i <= ANOS_PKTD_MAXNUM; i++)
        {
            g_linux_amp_pktd_blk_map[i] = INVALID_BLOCK_HANDLE;
        }
        anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

        /* Usr Init */
    }

    /**
     * @brief xxx
     * @param f_xxx xxx
     *        有效参数:
     *        - \b XXX
     * @return None
     * @note 未测试
     */
    static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
    {
        if (f_thisTaskmd_ptr == ANOS_NULL ||
            f_thisTaskmd_ptr->m_taskd_ptr == ANOS_NULL ||
            f_usrPara_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: _task_deinit[%s:%d] Invalid Error!\n\r", __FILE__, __LINE__);
            return;
        }
        anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

        /* Usr Deinit */
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/
    
    /**
     * @brief 获取任务描述符
     * @note
     */
    anos_taskmd_t *Linux_to_Rtos_AmpRx_Task_Get_Taskmd(void)
    {
        return (fg_taskmd_ptr);
    }

    /**
     * @brief 在服务中注册并添加此任务
     * @note
     */
    anos_err_t Linux_to_Rtos_AmpRx_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
    {
        anos_err_t r = ANOS_EOK;
        // 主线程任务
        fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
                                           Linux_to_Rtos_Task_TASK_NAME,
                                           Linux_to_Rtos_Task_TASK_TYPE,
                                           Linux_to_Rtos_Task_TASK_PRIORITY,
                                           _task,
                                           thisSvc_ptr,
                                           _task_ast,
                                           thisSvc_ptr,
                                           _task_init,
                                           thisSvc_ptr,
                                           _task_deinit,
                                           thisSvc_ptr);
        if (fg_taskmd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", Linux_to_Rtos_Task_TASK_NAME);
            return ANOS_ERROR;
        }

        // 调用微服务版本任务添加
        r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
        if (r != ANOS_EOK)
        {
            LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", Linux_to_Rtos_Task_TASK_NAME);
            return ANOS_ERROR;
        }

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中删除此任务
     * @note
     */
    anos_err_t Linux_to_Rtos_AmpRx_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
        fg_taskmd_ptr = ANOS_NULL;

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 在服务中挂起此任务
     * @note
     */
    anos_err_t Linux_to_Rtos_AmpRx_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /**
     * @brief 从服务中恢复此任务
     * @note
     */
    anos_err_t Linux_to_Rtos_AmpRx_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
    {
        ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

        /* Other Usr Logic */

        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                blk map bind / detach
    \*-------------------------------------------------------*/

    anos_err_t Linux_to_Rtos_Amp_Blk_Bind(anos_pktd_t *pktd_ptr, uint32_t blk_idx)
    {
        if (pktd_ptr == ANOS_NULL)
            return ANOS_ERROR;

        if (pktd_ptr->m_uid > ANOS_PKTD_MAXNUM)
            return ANOS_ERROR;

        g_linux_amp_pktd_blk_map[pktd_ptr->m_uid] = blk_idx;
        return ANOS_EOK;
    }


    uint32_t Linux_to_Rtos_Amp_Blk_Detach(anos_pktd_t *pktd_ptr)
    {
        uint32_t blk_idx;

        if (pktd_ptr == ANOS_NULL)
            return INVALID_BLOCK_HANDLE;

        if (pktd_ptr->m_uid > ANOS_PKTD_MAXNUM)
            return INVALID_BLOCK_HANDLE;

        blk_idx = g_linux_amp_pktd_blk_map[pktd_ptr->m_uid];
        g_linux_amp_pktd_blk_map[pktd_ptr->m_uid] = INVALID_BLOCK_HANDLE;
        return blk_idx;
    }

    /**
     * @brief 通知 Linux 释放指定的 AMP Block
     * @param blk_idx 要释放的 Block 索引
     * @note 此函数通常在硬件发送完成中断中调用
     */
    void Linux_to_Rtos_Notify_Linux_Free(uint32_t blk_idx)
    {
        struct mailbox_event ev;
        ev.tag = MB_EVENT_AMP_FREE;
        ev.val_l = blk_idx;
        ev.val_h = 0;

        (void)mailbox_push(&ev);
    }

#ifdef __cplusplus
}
#endif // Compatible C++