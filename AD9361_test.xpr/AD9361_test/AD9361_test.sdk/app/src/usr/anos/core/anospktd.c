//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-26 14:39:03
 * File Name: anospktd.c
 * Module Name: anos network packet description
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-26
 * ------------------
 * Description:
 * 网络包描述符相关代码,包含了网络包的数据结构,包调度管理等内容(包内容等函数在anospktgen.c/h内)
 *
 * 1. 802.11 PHY + MAC 帧头结构简图
 * 		(16 Bytes)	          (36 Bytes)
 * 		PHY Ctrl            802.11 ETH Hdr            Data (x Bytes)
 * |------------------|-----------------------|----------------------------------->
 * 0 xxxxxxxxxxxxxx 15 16 xxxxxxxxxxxxxxxxx 51 52 xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx	End / Byte
 * |------------------|-----------------------|----------------------------------->
 *    802.3 PHY + MAC 帧头结构简图
 * 	   (16 Bytes)	                (14 Bytes)
 * 		PHY Ctrl                   802.3 ETH Hdr            Data (x Bytes)
 * |------------------|-----------|-----------|----------------------------------->
 * 0----------------15 16-------37 38 xxxxx 51 52  xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx	End / Byte
 * |------------------|-----------|-----------|----------------------------------->
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
            Include
\*---------------------------*/
#include "anospktd.h"
#include "anostask.h"
#include "anoslist.h"
#include "anoscore.h"
#include "anospktgen.h"
#include "xil_printf.h"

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

    //* 链表实例定义
    /**
     * @brief 初始化 网络包描述符(pktd) 内存池链表
     * @param g_anosPktdList 网络包描述符链表头实例
     * @param g_anosPktdList_ptr 网络包描述符链表头指针
     */
    ANOS_LIST_CREAT_INST_AND_PTR(anos_list_t, g_anosPktdList, g_anosPktdList_ptr);

    /**
     * @brief anos 等待接收DMA传输链表
     * @param g_anosRxWaitRcvList 等待接收DMA传输链表头实例
     * @param g_anosRxWaitRcvList_ptr 等待接收DMA传输链表头指针
     */
    ANOS_LIST_CREAT_INST_AND_PTR(anos_list_t, g_anosRxWaitRcvList, g_anosRxWaitRcvList_ptr);

    /**
     * @brief anos 等待发送链表
     * @param g_anosTxWaitProcList 等待处理链表头实例
     * @param g_anosTxWaitProcList_ptr 等待处理链表头指针
     */
    ANOS_LIST_CREAT_INST_AND_PTR(anos_list_t, g_anosTxWaitProcList, g_anosTxWaitProcList_ptr);

    //* 队列实例定义
    // 接收包处理队列及其指针
    ANOS_QUEUE_CREAT_INST_AND_PTR(rcvq, g_anosRxWaitProcQ, g_anosRxWaitProcQ_ptr);
    // 接收包确认队列及其指针
    ANOS_QUEUE_CREAT_INST_AND_PTR(rcv_ackq, g_anosRxWaitAckQ, g_anosRxWaitAckQ_ptr);

    // cat 8个优先级 发送包队列及其指针
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_ctrl0, g_anosTxWaitTransQ_ctrl0_ptr);
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_ctrl1, g_anosTxWaitTransQ_ctrl1_ptr);
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_ctrl2, g_anosTxWaitTransQ_ctrl2_ptr);
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_ctrl3, g_anosTxWaitTransQ_ctrl3_ptr);

    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_data0, g_anosTxWaitTransQ_data0_ptr);
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_data1, g_anosTxWaitTransQ_data1_ptr);
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_data2, g_anosTxWaitTransQ_data2_ptr);
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_transq, g_anosTxWaitTransQ_data3, g_anosTxWaitTransQ_data3_ptr);

    // rat 发送包队列及其指针
    ANOS_QUEUE_CREAT_INST_AND_PTR(rat_transq, g_anosTxWaitTransQ_rat, g_anosTxWaitTransQ_rat_ptr);

    // cat 发送包发送完成队列及其指针
    ANOS_QUEUE_CREAT_INST_AND_PTR(cat_doneq, g_anosTxWaitDoneQ_cat, g_anosTxWaitDoneQ_cat_ptr);

    // rat 发送包发送完成队列及其指针
    ANOS_QUEUE_CREAT_INST_AND_PTR(rat_doneq, g_anosTxWaitDoneQ_rat, g_anosTxWaitDoneQ_rat_ptr);

    /*-------------------------------------------------------*\
                          Static PV
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Static fun declaration
    \*-------------------------------------------------------*/

/**
 * @brief _anos_pkt_clean_pktd 清理 pktd
 * @param f_pktd_ptr pktd 模版指针
 * @note 仅将 sizeof(anos_pktd_t) 大小的内存 清0, 仅建议在 DDR
 * 		或 片上内存使用,不要在 AXI外设地址上使用
 */
#define _anos_pkt_clean_pktd(f_pktd_ptr) memset((uint8_t *)f_pktd_ptr, 0, sizeof(anos_pktd_t))

    static anos_err_t anos_pktd_other_list_and_queue_init(void);

    /*-------------------------------------------------------*\
                    Static function body
    \*-------------------------------------------------------*/

    /**
     * @brief anos_pktd_other_list_and_queue_init
     * @param none
     * @return anos_err_t
     * @note 除了pktd 外的其他链表和队列初始化
     */
    static anos_err_t anos_pktd_other_list_and_queue_init(void)
    {
        if (g_anosRxWaitRcvList_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: g_anosRxWaitRcvList_ptr Init Error.\n\r");
            return ANOS_ERROR;
        }
        anos_list_init(g_anosRxWaitRcvList_ptr);
        if (g_anosTxWaitProcList_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitProcList_ptr Init Error.\n\r");
            return ANOS_ERROR;
        }
        anos_list_init(g_anosTxWaitProcList_ptr);

        anos_queue_init(g_anosRxWaitProcQ_ptr, ANOS_RX_WAIT_PROCQ_CAP, ANOS_QUEUE_PRIORITY_NULL);
        if (g_anosRxWaitProcQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosRxWaitProcQ_ptr Init Error. ErrorCode = %d\n\r", g_anosRxWaitProcQ_ptr->m_q_errCode);
            return ANOS_ERROR;
        }

        anos_queue_init(g_anosRxWaitAckQ_ptr, ANOS_RX_WAIT_ACKQ_CAP, ANOS_QUEUE_PRIORITY_NULL);
        if (g_anosRxWaitAckQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosRxWaitAckQ_ptr Init Error. ErrorCode = %d\n\r", g_anosRxWaitAckQ_ptr->m_q_errCode);
            return ANOS_ERROR;
        }

        anos_queue_init(g_anosTxWaitTransQ_rat_ptr, ANOS_TX_WAIT_TRANSQ_RAT_CAP, ANOS_QUEUE_PRIORITY_NULL);
        if (g_anosTxWaitTransQ_rat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_rat_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_rat_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_ctrl0_ptr, ANOS_TX_WAIT_TRANSQ_CTRL0_CAP, e_txQ_priority_ctrl0);
        if (g_anosTxWaitTransQ_ctrl0_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_ctrl0_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl0_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_ctrl1_ptr, ANOS_TX_WAIT_TRANSQ_CTRL1_CAP, e_txQ_priority_ctrl1);
        if (g_anosTxWaitTransQ_ctrl1_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_ctrl1_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl1_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_ctrl2_ptr, ANOS_TX_WAIT_TRANSQ_CTRL2_CAP, e_txQ_priority_ctrl2);
        if (g_anosTxWaitTransQ_ctrl2_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_ctrl2_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl2_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_ctrl3_ptr, ANOS_TX_WAIT_TRANSQ_CTRL3_CAP, e_txQ_priority_ctrl3);
        if (g_anosTxWaitTransQ_ctrl3_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_ctrl3_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl3_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_data0_ptr, ANOS_TX_WAIT_TRANSQ_DATA0_CAP, e_txQ_priority_data0);
        if (g_anosTxWaitTransQ_data0_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_data0_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_data0_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_data1_ptr, ANOS_TX_WAIT_TRANSQ_DATA1_CAP, e_txQ_priority_data1);
        if (g_anosTxWaitTransQ_data1_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_data1_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_data1_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_data2_ptr, ANOS_TX_WAIT_TRANSQ_DATA2_CAP, e_txQ_priority_data2);
        if (g_anosTxWaitTransQ_data2_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_data2_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_data2_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitTransQ_data3_ptr, ANOS_TX_WAIT_TRANSQ_DATA3_CAP, e_txQ_priority_data3);
        if (g_anosTxWaitTransQ_data3_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitTransQ_data3_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitTransQ_data3_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitDoneQ_cat_ptr, ANOS_TX_WAIT_DONE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        if (g_anosTxWaitDoneQ_cat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitDoneQ_cat_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitDoneQ_cat_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        anos_queue_init(g_anosTxWaitDoneQ_rat_ptr, ANOS_TX_WAIT_DONE_CAP, ANOS_QUEUE_PRIORITY_NULL);
        if (g_anosTxWaitDoneQ_rat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: g_anosTxWaitDoneQ_rat_ptr Init Error. ErrorCode = %d\n\r", g_anosTxWaitDoneQ_rat_ptr->m_q_errCode);
            return ANOS_ERROR;
        }
        return ANOS_EOK;
    }

    /*-------------------------------------------------------*\
                    Extern function body
    \*-------------------------------------------------------*/

    /*---------------------*\
          //l0 用户包跟踪
    \*---------------------*/

    /**
     * @brief 追踪 pktd 处理状态变化函数
     * @param f_pktd_ptr xxx
     * @param f_recentSts xxx
     *        有效参数:
     *        - \b ANOS_PKTD_PROCESS_IN_PBUF_POOL_MASK
     *        - \b ANOS_PKTD_PROCESS_FLOAT_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_RX_WAIT_RCV_LIST_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_RX_WAIT_ACK_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_RX_WAIT_ACK_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_RX_WAIT_PROC_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_RX_WAIT_PROC_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_TX_WAIT_PROC_LIST_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_TRANS_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_TRANS_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_DONE_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_DONE_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_TRANS_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_TRANS_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_DONE_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_DONE_QUEUE_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_TRANS_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH_OUT_TX_WAIT_TRANS_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH_IN_TX_WAIT_DONE_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_RECV_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_RECV_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH_IN_RX_WAIT_PROC_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH_OUT_RX_WAIT_PROC_MASK
     *        - \b ANOS_PKTD_PROCESS_ETH2HA_MASK
     *        - \b ANOS_PKTD_PROCESS_HA2ETH_MASK
     * @return anos_err_t
     * @note 根据设定追踪深度保存 pktd 处理流程变化信息,且更新 pktd 的处理状态
     * 		f_recentSts[0] - 现态
     */
    anos_err_t anos_pktd_process_trace(anos_pktd_t *f_pktd_ptr, pktd_proc_sts_t f_recentSts)
    {
        if (f_pktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Pktd Process Trace - Pktd NULL!\n\r");
            return ANOS_ERROR;
        }
        uint32_t ix = 0;
        for (ix = (ANOS_PKTD_PROCESS_TRACE_DEEPTH - 1); ix > 0; ix--)
        {
            f_pktd_ptr->m_pktd_proc_sts[ix] = f_pktd_ptr->m_pktd_proc_sts[ix - 1];
        }
        f_pktd_ptr->m_pktd_proc_sts[0] = f_recentSts;
        return ANOS_EOK;
    }

    /*---------------------*\
          //l0 用户包操作
    \*---------------------*/

    /**
     * @brief ANOS_Pktd_Init
     * @param none
     * @return anos_err_t
     * @note 上电初始化网络包相关内容
     * 本函数会初始化 g_anosPktdList 链表,并初始化各 pktd uid,
     * 然后每个 pktd 中的 m_pbuf_start_offset_ptr 和 m_pbuf_end_ptr
     * 会被指向自己的 pbuf 的起始地址
     * 此外还将初始化以下链表和队列:
     *  g_anosRxWaitRcvList
     *	g_anosTxWaitProcList
     *	g_anosRxWaitProcQ
     *	g_anosTxWaitTransQ_rat
     *	g_anosTxWaitTransQ_ctrl0
     *	g_anosTxWaitTransQ_ctrl1
     *	g_anosTxWaitTransQ_ctrl2
     *	g_anosTxWaitTransQ_ctrl3
     *	g_anosTxWaitTransQ_data0
     *	g_anosTxWaitTransQ_data1
     *	g_anosTxWaitTransQ_data2
     *	g_anosTxWaitTransQ_data3
     * 此外还会对申请和释放包做一次测试(可选,如果选择测试,实际收发包时
     * 申请的首个 pktd 的uid将不是 0)
     */
    anos_err_t ANOS_Pktd_Init(void)
    {
        ANOS_DASSERT(sizeof(anos_pktd_t) < ANOS_PKTD_PER_SIZE,
                     "ERR: PKTD Size is too Large !\n\r", ANOS_EASSERT); // 要求网络包描述符不能超过其存放内存大小

        anos_pktd_t *pktdTmp_ptr;
        uint8_t *u8_pktdTmp_ptr = g_anosPktd_mpd.m_baseAddr;
        uint8_t *u8_pbuf_ptr = g_anosPbuf_mpd.m_baseAddr;
        uint32_t pbufBlockPairNum;
        uint32_t ix = 0, jx = 0;

        //* 初始化 pktd 链表
        anos_list_init(g_anosPktdList_ptr);
        if (g_anosPktd_mpd.m_blockTotalNum != g_anosPbuf_mpd.m_blockTotalNum)
        {
            LOCAL_PRINTF("ERR: Block Total Num Not Match!\n\r");
            return ANOS_ERROR;
        }
        pbufBlockPairNum = g_anosPktd_mpd.m_blockTotalNum;
        memset(u8_pktdTmp_ptr, 0, g_anosPktd_mpd.m_totalSize);

        for (ix = 0, u8_pktdTmp_ptr = g_anosPktd_mpd.m_baseAddr; ix < pbufBlockPairNum; ix++, u8_pktdTmp_ptr += ANOS_PKTD_PER_SIZE)
        {
            pktdTmp_ptr = (anos_pktd_t *)u8_pktdTmp_ptr;
            ANOS_LIST_INIT_NODE(&(pktdTmp_ptr->m_pktdNode));

            pktdTmp_ptr->m_pbuf_start_ptr = u8_pbuf_ptr + (ix * g_anosPbuf_mpd.m_blockPerSize);
            pktdTmp_ptr->m_pbuf_start_offset_ptr = pktdTmp_ptr->m_pbuf_start_ptr + ANOS_PBUF_START_OFFSET_SIZE;
            pktdTmp_ptr->m_hyPhyCtrl_ptr = ANOS_NULL;
            pktdTmp_ptr->m_appload_start_ptr = ANOS_NULL;
            pktdTmp_ptr->m_apploadLen = 0;
            pktdTmp_ptr->m_appload_end_ptr = ANOS_NULL;
            pktdTmp_ptr->m_emptyLen = 0;
            pktdTmp_ptr->m_pbuf_end_ptr = pktdTmp_ptr->m_pbuf_start_offset_ptr + g_anosPbuf_mpd.m_blockPerSize - 1;
            pktdTmp_ptr->m_uid = ix;
            pktdTmp_ptr->m_isUsed = 0;
            pktdTmp_ptr->m_recOpTimestamp = 0; // pktdTmp_ptr->m_recOpTimestamp = get_ktime;
            pktdTmp_ptr->m_pktTransTime = 0;
            pktdTmp_ptr->m_rat_cfg_hdr_ptr = pktdTmp_ptr->m_pbuf_start_ptr + 2;
            anos_pkt_set_pkt_comm_mod(pktdTmp_ptr, ANOS_PACKET_COMM_MOD_UNKNOWN);
            anos_pkt_set_pkt_lsts(pktdTmp_ptr, ANOS_PKTD_LOCATION_IS_IDLE_INP_BUF_MASK);
            anos_pkt_set_pkt_csts(pktdTmp_ptr, ANOS_PKTD_COMPONENTS_IDLE_DATA_MASK);
            anos_pkt_set_pkt_psts(pktdTmp_ptr, ANOS_PKTD_PROTOCOL_IS_OTHER_PKT);
            for (jx = 0; jx < ANOS_PKTD_PROCESS_TRACE_DEEPTH; jx++)
            {
                pktdTmp_ptr->m_pktd_proc_sts[jx] = ANOS_PKTD_PROCESS_FLOAT_MASK;
            }

            anos_pkt_list_add_tail(g_anosPktdList_ptr, &(pktdTmp_ptr->m_pktdNode));
        }

        ANOS_DCacheFlushRange(g_anosPktd_mpd.m_baseAddr, g_anosPktd_mpd.m_totalSize);
        // anos_list_dump_entry_member(g_anosPktdList_ptr, anos_pktd_t, m_pktdNode, m_uid, "%d");

        //* 其他链表队列初始化
        anos_pktd_other_list_and_queue_init();

//* 包申请释放测试
#if (ANOS_PKTD_TEST_PKTD_ALLOC == 1)
        anos_pktd_t *tmp_ptr[ANOS_PKTD_TEST_PKTD_ALLOC_NUM];
        uint32_t tmp_cnt_old;
        uint32_t tmp_cnt;

        tmp_cnt_old = anos_list_count(g_anosPktdList_ptr);
        LOCAL_PRINTF("DBG: Pktd List Init Cnt = %d\n\r", tmp_cnt_old);
        for (uint32_t i = 0; i < ANOS_PKTD_TEST_PKTD_ALLOC_NUM; i++)
        {
            tmp_ptr[i] = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_dbg, 1);
        }

        tmp_cnt = anos_list_count(g_anosPktdList_ptr);
        if (tmp_cnt == (tmp_cnt_old - ANOS_PKTD_TEST_PKTD_ALLOC_NUM))
        {
            LOCAL_PRINTF("DBG: Pktd List After Alloc %d Cnt = %d\n\r",
                         ANOS_PKTD_TEST_PKTD_ALLOC_NUM,
                         tmp_cnt);
        }
        else
        {
            LOCAL_PRINTF("ERR: Pktd List Alloc Test Error!\n\r");
            return (ANOS_ERROR);
        }

        for (uint32_t i = 0; i < ANOS_PKTD_TEST_PKTD_ALLOC_NUM; i++)
        {
            ANOS_Pktd_Free_ItMask(tmp_ptr[i]);
        }

        tmp_cnt = anos_list_count(g_anosPktdList_ptr);
        if (tmp_cnt == tmp_cnt_old)
        {
            LOCAL_PRINTF("DBG: Pktd List After free %d Cnt = %d\n\r",
                         ANOS_PKTD_TEST_PKTD_ALLOC_NUM,
                         tmp_cnt);
        }
        else
        {
            LOCAL_PRINTF("ERR: Pktd List Free Test Error!\n\r");
            return (ANOS_ERROR);
        }
#endif

        return (ANOS_EOK);
    }

    /**
     * @brief ANOS_Pktd_Alloc (无中断安全)
     * @param f_atype (anos_pktd_atype_t)
     *        有效参数:
     *        - \b e_pktd_alloc_dbg	一般包括所有有效数据
     *        - \b e_pktd_alloc_transport_v4
     *        - \b e_pktd_alloc_transport_v6
     *        - \b e_pktd_alloc_network_v4
     *        - \b e_pktd_alloc_network_v6
     *        - \b e_pktd_alloc_8023mac
     *        - \b e_pktd_alloc_80211mac
     * 		  - \b e_pktd_alloc_hphy
     *        - \b e_pktd_alloc_phy
     * @param f_payloadLen (uint16_t)
     * @return ANOS_NULL (断言错误或其它错误); r_pktd_ptr (申请到的 pktd 指针)
     * @note 从 pktd pool内申请空闲的(m_isUsed == 0) pktd,此函数一般在 中断内 调用
     */
    anos_pktd_t *ANOS_Pktd_Alloc(anos_pktd_atype_t f_atype, uint16_t f_payloadLen)
    {
        ANOS_DASSERT(f_atype == e_pktd_alloc_dbg ||
                         f_atype == e_pktd_alloc_transport_v4 ||
                         f_atype == e_pktd_alloc_transport_v6 ||
                         f_atype == e_pktd_alloc_network_v4 ||
                         f_atype == e_pktd_alloc_network_v6 ||
                         f_atype == e_pktd_alloc_8023mac ||
                         f_atype == e_pktd_alloc_80211mac_manage ||
                         f_atype == e_pktd_alloc_80211mac_ctrl_ba ||
                         f_atype == e_pktd_alloc_80211mac_ctrl_bar ||
                         f_atype == e_pktd_alloc_80211mac ||
                         f_atype == e_pktd_alloc_hphy ||
                         f_atype == e_pktd_alloc_phy,
                     "ERR: No Such Pktd Alloc Type\n\r", ANOS_NULL);
        ANOS_DASSERT(__anos_likely(f_payloadLen != 0) &&
                         (f_payloadLen <= ANOS_PBUF_BUFFER_PER_SIZE),
                     "ERR: Alloc Npkt Lenth Error\n\r", ANOS_NULL);

        anos_pktd_t *r_pktd_ptr;
        anos_list_t *tmpNode_ptr;
        uint32_t tmpLen = 0;

        tmpNode_ptr = anos_pkt_list_pop_head(g_anosPktdList_ptr);
        if (tmpNode_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Alloc Pktd list_pop_head Error, Pktd Pool used out!\n\r");
            return ANOS_NULL;
        }
        r_pktd_ptr = anos_pkt_list_entry(tmpNode_ptr);
        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_FLOAT_MASK);
        if (r_pktd_ptr->m_isUsed == 1)
        {
            LOCAL_PRINTF("ERR: Alloc a Locked Pktd Error!\n\r");
            return ANOS_NULL;
        }
        r_pktd_ptr->m_isUsed = 1;

        switch (f_atype)
        {
        case e_pktd_alloc_dbg:
        {
            r_pktd_ptr->m_payload_start_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr;
            r_pktd_ptr->m_appload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            break;
        }
        case e_pktd_alloc_transport_v4:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;
            r_pktd_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV4_HDR_OFFSET;
            r_pktd_ptr->m_udpHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_TRANS_UDP_V4_HDR_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->m_udpHdr_ptr) + UDP_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->m_udpHdr_ptr) + UDP_HDR_LEN;
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;

            r_pktd_ptr->m_appload_start_ptr = r_pktd_ptr->m_payload_start_ptr;
            r_pktd_ptr->m_apploadLen = f_payloadLen;
            r_pktd_ptr->m_appload_end_ptr = r_pktd_ptr->m_appload_start_ptr + f_payloadLen - 1;
            break;
        }
        case e_pktd_alloc_transport_v6:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;
            r_pktd_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV6_HDR_OFFSET;
            r_pktd_ptr->m_udpHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_TRANS_UDP_V6_HDR_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->m_udpHdr_ptr) + UDP_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->m_udpHdr_ptr) + UDP_HDR_LEN;
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;

            r_pktd_ptr->m_appload_start_ptr = r_pktd_ptr->m_payload_start_ptr;
            r_pktd_ptr->m_apploadLen = f_payloadLen;
            r_pktd_ptr->m_appload_end_ptr = r_pktd_ptr->m_appload_start_ptr + f_payloadLen - 1;
            break;
        }
        case e_pktd_alloc_network_v4:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;
            r_pktd_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV4_HDR_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr) + IPV4_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr) + IPV4_HDR_LEN;
            // 用户申请的是ipv4的pkt,至于v4头后面是什么,以及appload起始地址是多少,用户自己决定
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }
        case e_pktd_alloc_network_v6:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;
            r_pktd_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV6_HDR_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr) + IPV6_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr) + IPV6_HDR_LEN;
            // 用户申请的是ipv6的pkt,至于v6头后面是什么,以及appload起始地址是多少,用户自己决定
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }
        case e_pktd_alloc_8023mac:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_8023_HDR_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr) + ANOS_ETH_PAD_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr) + ANOS_ETH_PAD_HDR_LEN;
            // 用户申请的是8023mac的pkt,至于eth头后面是什么,以及appload起始地址是多少,用户自己决定
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }
        case e_pktd_alloc_80211mac:
        {
            // t_bug 只要不是标准802.11数据帧头的长度都不是标准的,可能需要改正
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + IEEE80211_MAC_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + IEEE80211_MAC_HDR_LEN;
            // 用户申请的是80211mac的pkt,至于80211mac头后面是什么,以及appload起始地址是多少,用户自己决定
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }
        case e_pktd_alloc_80211mac_manage:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;

            uint32_t frame_hdr_length = 0;
            frame_hdr_length = IEEE80211_MAC_HDR_LEN -
                               IEEE80211_ADDR_4_FILED_LENGTH -
                               IEEE80211_QOS_LENGTH -
                               IEEE80211_HT_CTRL_LENGTH;

            if (((uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + frame_hdr_length + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + frame_hdr_length;
            // 用户申请的是80211mac的pkt,至于80211mac头后面是什么,以及appload起始地址是多少,用户自己决定
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }

        case e_pktd_alloc_80211mac_ctrl_ba:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;

            uint32_t frame_hdr_length = 0;

            if (((uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + frame_hdr_length + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + frame_hdr_length;
            // 用户申请的是80211mac的 BA 帧的 pkt,后续会转换成 ieee80211_BAR_frm_t 类型这里只申请空间
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }

        case e_pktd_alloc_80211mac_ctrl_bar:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;

            uint32_t frame_hdr_length = 0;

            if (((uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + frame_hdr_length + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + frame_hdr_length;
            // 用户申请的是80211mac的 BAR 帧的 pkt,后续会转换成 ieee80211_BAR_frm_t 类型这里只申请空间
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
            break;
        }

            // case e_pktd_alloc_80211mac_ctrl:
            // {
            //	// t_bug 控制帧帧头长度不一致
            // 	r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;
            // 	r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_MAC_80211_HDR_OFFSET;

            // 	if (((uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr) + IEEE80211_MAC_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            // 	{
            // 		// 报错
            // 		LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
            // 		return ANOS_NULL;
            // 	}
            // 	r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->mu_macHdr_ptr.ieee80211MacHdr_ptr)\
		// 										+ IEEE80211_MAC_HDR_LEN \ 
		// 										- IEEE80211_ADDR_4_FILED_LENGTH \ 
		// 										- IEEE80211_QOS_LENGTH \ 
		// 										- IEEE80211_HT_CTRL_LENGTH;
            // 	// 用户申请的是80211mac的pkt,至于80211mac头后面是什么,以及appload起始地址是多少,用户自己决定
            // 	r_pktd_ptr->m_payloadLen = f_payloadLen;
            // 	r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            // 	break;
            // }

        case e_pktd_alloc_hphy:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->m_hyPhyCtrl_ptr) + HYBRID_PHY_CTRL_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->m_hyPhyCtrl_ptr) + HYBRID_PHY_CTRL_LEN;
            // 用户申请的是hy_phy的pkt,至于hy_phy头后面是什么,以及appload起始地址是多少,用户自己决定
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }
        case e_pktd_alloc_phy:
        {
            r_pktd_ptr->m_hyPhyCtrl_ptr = r_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_HY_PHY_CTRL_OFFSET;

            if (((uint8_t *)(r_pktd_ptr->m_hyPhyCtrl_ptr) + IEEE_80211_PHY_HDR_LEN + f_payloadLen - 1) > r_pktd_ptr->m_pbuf_end_ptr)
            {
                // 报错
                LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:Pktd hdr wrong.\n\r");
                return ANOS_NULL;
            }
            r_pktd_ptr->m_payload_start_ptr = (uint8_t *)(r_pktd_ptr->m_hyPhyCtrl_ptr) + IEEE_80211_PHY_HDR_LEN;
            r_pktd_ptr->m_payloadLen = f_payloadLen;
            // 用户申请的是80211_phy的pkt,至于80211_phy头后面是什么,以及appload起始地址是多少,用户自己决定
            r_pktd_ptr->m_payload_end_ptr = r_pktd_ptr->m_payload_start_ptr + f_payloadLen - 1;
            break;
        }
        default:
        {
            LOCAL_PRINTF("ERR:ANOS_Pktd_Alloc:f_atype wrong.\n\r");
            return ANOS_NULL;
            break;
        }
        }

        _critical_sec_start();
        g_anosPktd_mpd.m_blockFreeNum--;
        _critical_sec_end();

        return (r_pktd_ptr);
    }

    /**
     * @brief ANOS_Pktd_Free (无中断安全)
     * @param f_pktd_ptr (anos_pktd_t *) 已占用的(m_isUsed == 1) pktd 指针
     * @return anos_err_t
     * @note 释放申请的 pktd,并且重新加入 g_anosPktdList_ptr 链表, 此函数一般在 中断内 调用
     */
    anos_err_t ANOS_Pktd_Free(anos_pktd_t *f_pktd_ptr)
    {
        if (f_pktd_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Free An Empty Pktd Error!\n\r");
            return ANOS_ERROR;
        }

        if (f_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: Free An Unlocked Pktd Error!\n\r");
            return ANOS_ERROR;
        }

        if (f_pktd_ptr->m_uid < 0 || f_pktd_ptr->m_uid > ANOS_PKTD_MAXNUM)
        {
            LOCAL_PRINTF("ERR: Free pktd has Illegal uid, OOC Risk!\n\r");
            return ANOS_ERROR;
        }

        // f_pktd_ptr->m_pbuf_start_offset_ptr = f_pktd_ptr->m_pbuf_start_offset_ptr;
        f_pktd_ptr->m_hyPhyCtrl_ptr = ANOS_NULL;
        f_pktd_ptr->m_appload_start_ptr = ANOS_NULL;
        f_pktd_ptr->m_apploadLen = 0;
        f_pktd_ptr->m_appload_end_ptr = ANOS_NULL;
        f_pktd_ptr->m_emptyLen = 0;
        // f_pktd_ptr->m_pbuf_end_ptr = f_pktd_ptr->m_pbuf_start_offset_ptr + g_anosPbuf_mpd.m_blockPerSize - 1;
        // f_pktd_ptr->m_uid = f_pktd_ptr->m_uid;
        f_pktd_ptr->m_isUsed = 0;
        f_pktd_ptr->m_recOpTimestamp = 0; // f_pktd_ptr->m_recOpTimestamp = get_ktime;
        f_pktd_ptr->m_pktTransTime = 0;
        anos_pkt_set_pkt_comm_mod(f_pktd_ptr, ANOS_PACKET_COMM_MOD_UNKNOWN);
        anos_pkt_set_pkt_lsts(f_pktd_ptr, ANOS_PKTD_LOCATION_IS_IDLE_INP_BUF_MASK);
        anos_pkt_set_pkt_csts(f_pktd_ptr, ANOS_PKTD_COMPONENTS_IDLE_DATA_MASK);
        anos_pkt_set_pkt_psts(f_pktd_ptr, ANOS_PKTD_PROTOCOL_IS_OTHER_PKT);

        anos_pkt_list_add_tail(g_anosPktdList_ptr, &(f_pktd_ptr->m_pktdNode));
        anos_pktd_process_trace(f_pktd_ptr, ANOS_PKTD_PROCESS_IN_PBUF_POOL_MASK);

        _critical_sec_start();
        g_anosPktd_mpd.m_blockFreeNum++;
        _critical_sec_end();

        return ANOS_EOK;
    }

    /**
     * @brief ANOS_Pktd_Alloc_ItMask (中断安全)
     * @param f_atype (anos_pktd_atype_t)
     *        有效参数:
     *        - \b e_pktd_alloc_dbg
     *        - \b e_pktd_alloc_appload
     *        - \b e_pktd_alloc_transport
     *        - \b e_pktd_alloc_network
     *        - \b e_pktd_alloc_mac
     *        - \b e_pktd_alloc_hphy
     *        - \b e_pktd_alloc_phy
     * @param f_payloadLen (uint16_t)
     * @return ANOS_NULL (断言错误或其它错误); r_pktd_ptr (申请到的 pktd 指针)
     * @note 注意,最好不要嵌套使用队列链表的 ItMask 操作函数, 此函数一般在 中断外 调用
     */
    anos_pktd_t *ANOS_Pktd_Alloc_ItMask(anos_pktd_atype_t f_atype, uint16_t f_payloadLen)
    {
        anos_pktd_t *r_pktd_ptr;
        _critical_sec_start();
        r_pktd_ptr = ANOS_Pktd_Alloc(f_atype, f_payloadLen);
        _critical_sec_end();
        return r_pktd_ptr;
    }

    /**
     * @brief ANOS_Pktd_Free_ItMask (中断安全)
     * @param f_pktd_ptr (anos_pktd_t *) 已占用的(m_isUsed == 1) pktd 指针
     * @return anos_err_t
     * @note 注意,最好不要嵌套使用队列链表的 ItMask 操作函数, 此函数一般在 中断外 调用
     * 调用该函数时应该注意，是否被重复调用！！
     */
    anos_err_t ANOS_Pktd_Free_ItMask(anos_pktd_t *f_pktd_ptr)
    {
        anos_err_t r;
        _critical_sec_start();
        r = ANOS_Pktd_Free(f_pktd_ptr);
        _critical_sec_end();
        return r;
    }

    /*-------------------------------------------------*\
          //l0 ANOS 包调度相关链表操作(全部为中断屏蔽)
    \*-------------------------------------------------*/

    /**
     * @brief 将数据包加入接收等待传输链表
     * @param f_enqElem_ptr 待加入链表的数据包描述符指针 (anos_pktd_t *)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入 g_anosRxWaitRcvList
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包处理状态不是 ANOS_PKTD_PROCESS_FLOAT_MASK
     * @note 该函数将处于 Float 状态的数据包加入全局接收等待传输链表 g_anosRxWaitRcvList.
     *       - 通常在 DMA 接收中断中调用,操作全程屏蔽中断.
     *       - 成功加入链表后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_RX_WAIT_RCV_LIST_MASK.
     *       - 若失败,数据包会被释放.
     */
    anos_err_t ANOS_Pktd_Rx_Wait_RcvL_Add(anos_pktd_t *f_enqElem_ptr)
    {
        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_RcvL_Add NULL!\n\r");
            return ANOS_ERROR;
        }
        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Add Rx_Wait_RcvL!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_FLOAT_MASK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_RcvL_Add - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_pkt_list_add_tail(g_anosRxWaitRcvList_ptr, &(f_enqElem_ptr->m_pktdNode));
        _critical_sec_end();

        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_RX_WAIT_RCV_LIST_MASK);

        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief 从接收等待传输链表中弹出数据包
     * @return anos_pktd_t* 弹出的数据包指针
     *         - 非 NULL: 成功弹出数据包
     *         - ANOS_NULL: 链表为空或弹出失败
     * @note 从 g_anosRxWaitRcvList 链表中弹出头部数据包.
     *       - 操作全程屏蔽中断.
     *       - 通常用于将数据包移入接收等待处理队列 (g_anosRxWaitProcQ).
     *       - 成功弹出后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK.
     *       - 若弹出数据包状态异常,则释放并返回 NULL.
     */
    anos_pktd_t *ANOS_Pktd_Rx_Wait_RcvL_Pop(void)
    {
        anos_pktd_t *r_pktd_ptr;
        anos_list_t *tmpNode_ptr;

        _critical_sec_start();
        tmpNode_ptr = anos_pkt_list_pop_head(g_anosRxWaitRcvList_ptr);
        _critical_sec_end();

        if (tmpNode_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_RcvL_Pop list_pop_head Error!\n\r");
            return ANOS_NULL;
        }
        r_pktd_ptr = anos_pkt_list_entry(tmpNode_ptr);
        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Pop Rx_Wait_RcvL!\n\r");
            goto TAG_PKTD_Free;
        }
        if (r_pktd_ptr->m_pktd_proc_sts != ANOS_PKTD_PROCESS_IN_RX_WAIT_RCV_LIST_MASK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_RcvL_Pop - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK);

        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief 将数据包加入接收等待确认队列
     * @param f_enqElem_ptr 待加入队列的数据包描述符指针 (anos_pktd_t *)
     *                          通常是从 g_anosRxWaitRcvList 弹出的数据包
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入 g_anosRxWaitAckQ
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包状态不是 ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK
     *                       - 队列已满
     * @note 该函数将数据包加入全局接收等待确认队列 g_anosRxWaitAckQ.
     *       - 通常在 CPU 轮询 DMA 接收传输时调用,为数据包分配 BDs 并加入队列.
     *       - 操作全程屏蔽中断.
     *       - 成功加入后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_RX_WAIT_ACK_QUEUE_MASK.
     */
    anos_err_t ANOS_Pktd_Rx_Wait_AckQ_Enq(anos_pktd_t *f_enqElem_ptr)
    {

        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_AckQ Enq NULL!\n\r");
            return ANOS_ERROR;
        }
        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq Rx_Wait_AckQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_RX_WAIT_RCV_LIST_MASK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_AckQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(g_anosRxWaitAckQ_ptr, f_enqElem_ptr);
        _critical_sec_end();

        if (g_anosRxWaitAckQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_AckQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_RX_WAIT_ACK_QUEUE_MASK);
        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief 从接收等待确认队列中移除数据包
     * @return anos_pktd_t* 移除的数据包指针
     *         - 非 NULL: 成功移除数据包
     *         - ANOS_NULL: 队列为空或移除失败
     * @note 从 g_anosRxWaitAckQ 队列中移除数据包并确认.
     *       - 通常在 Rx DMA 接收中断中调用.
     *       - 操作全程屏蔽中断.
     *       - 成功移除后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_RX_WAIT_ACK_QUEUE_MASK.
     *       - 下一步通常将数据包送入 g_anosRxWaitProcQ 等待 CPU 处理.
     */
    anos_pktd_t *ANOS_Pktd_Rx_Wait_AckQ_Deq(void)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(g_anosRxWaitAckQ_ptr);
        _critical_sec_end();

        if (g_anosRxWaitAckQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_AckQ Empty!\n\r");
            return ANOS_NULL;
        }
        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq Rx_Wait_AckQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_IN_RX_WAIT_ACK_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_AckQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_RX_WAIT_ACK_QUEUE_MASK);

        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief 将数据包加入接收等待处理队列
     * @param f_enqElem_ptr 待加入队列的数据包描述符指针 (anos_pktd_t *)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入 g_anosRxWaitProcQ
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包状态不是 ANOS_PKTD_PROCESS_OUT_RX_WAIT_ACK_QUEUE_MASK
     *                       - 队列已满
     * @note 该函数将已确认的数据包加入全局接收等待处理队列 g_anosRxWaitProcQ.
     *       - 通常在 DMA 数据传输完成后的接收轮询中调用.
     *       - 操作全程屏蔽中断.
     *       - 成功加入后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_RX_WAIT_PROC_QUEUE_MASK.
     */
    anos_err_t ANOS_Pktd_Rx_Wait_ProcQ_Enq(anos_pktd_t *f_enqElem_ptr)
    {
        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_ProcQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }
        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq Rx_Wait_ProcQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_RX_WAIT_ACK_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_ProcQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(g_anosRxWaitProcQ_ptr, f_enqElem_ptr);
        _critical_sec_end();

        if (g_anosRxWaitProcQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_ProcQ Full!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_RX_WAIT_PROC_QUEUE_MASK);

        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief 从接收等待处理队列中移除数据包
     * @return anos_pktd_t* 移除的数据包指针
     *         - 非 NULL: 成功移除数据包
     *         - ANOS_NULL: 队列为空或移除失败
     * @note 从 g_anosRxWaitProcQ 队列中移除数据包.
     *       - 与 ANOS_Pktd_Rx_Wait_ProcQ_Enq 配对使用.
     *       - 操作全程屏蔽中断.
     *       - 成功移除后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_RX_WAIT_PROC_QUEUE_MASK.
     */
    anos_pktd_t *ANOS_Pktd_Rx_Wait_ProcQ_Deq(void)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(g_anosRxWaitProcQ_ptr);
        _critical_sec_end();

        if (g_anosRxWaitProcQ_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_ProcQ Empty!\n\r");
            return ANOS_NULL;
        }
        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq Rx_Wait_ProcQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_IN_RX_WAIT_PROC_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: Rx_Wait_ProcQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_RX_WAIT_PROC_QUEUE_MASK);

        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief 将数据包加入发送等待处理链表
     * @param f_enqElem_ptr 待加入链表的数据包描述符指针 (anos_pktd_t *)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入 g_anosTxWaitProcList
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包状态不是 ANOS_PKTD_PROCESS_FLOAT_MASK
     * @note 该函数将处于 Float 状态的数据包加入全局发送等待处理链表 g_anosTxWaitProcList.
     *       - 操作全程屏蔽中断.
     *       - 成功加入后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_TX_WAIT_PROC_LIST_MASK.
     *       - 通常等待 CPU 处理和调度.
     */
    anos_err_t ANOS_Pktd_Tx_Wait_ProcL_Add(anos_pktd_t *f_enqElem_ptr)
    {

        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Tx_Wait_ProcL_Add NULL!\n\r");
            return ANOS_ERROR;
        }
        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Add Tx_Wait_ProcL!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_FLOAT_MASK)
        {
            LOCAL_PRINTF("ERR: Tx_Wait_ProcL_Add - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_pkt_list_add_tail(g_anosTxWaitProcList_ptr, &(f_enqElem_ptr->m_pktdNode));
        _critical_sec_end();

        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_TX_WAIT_PROC_LIST_MASK);

        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief 从发送等待处理链表中弹出数据包
     * @return anos_pktd_t* 弹出的数据包指针
     *         - 非 NULL: 成功弹出数据包
     *         - ANOS_NULL: 链表为空或弹出失败
     * @note 从 g_anosTxWaitProcList 链表中弹出头部数据包.
     *       - 操作全程屏蔽中断.
     *       - 成功弹出后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK.
     *       - 通常下一步由轮询任务送入 g_anosTxWaitTransQ_ctrl0-3/data0-3 或 g_anosTxWaitTransQ_rat.
     */
    anos_pktd_t *ANOS_Pktd_Tx_Wait_ProcL_Pop(void)
    {
        anos_pktd_t *r_pktd_ptr;
        anos_list_t *tmpNode_ptr;

        _critical_sec_start();
        tmpNode_ptr = anos_pkt_list_pop_head(g_anosTxWaitProcList_ptr);
        _critical_sec_end();

        if (tmpNode_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: Tx_Wait_ProcL_Pop Empty!\n\r");
            return ANOS_NULL;
        }
        r_pktd_ptr = anos_pkt_list_entry(tmpNode_ptr);
        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Pop Tx_Wait_ProcL!\n\r");
            goto TAG_PKTD_Free;
        }
        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_IN_TX_WAIT_PROC_LIST_MASK)
        {
            LOCAL_PRINTF("ERR: Tx_Wait_ProcL_Pop - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK);

        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief 将数据包加入 RAT 发送等待传输队列
     * @param f_enqElem_ptr 待加入队列的数据包描述符指针 (anos_pktd_t *)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入 g_anosTxWaitTransQ_rat
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包状态不是 ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK
     *                       - 队列已满
     * @note 该函数将处理完成的数据包加入全局 RAT 发送等待传输队列 g_anosTxWaitTransQ_rat.
     *       - 通常由 CPU 在非中断上下文中调用,从 g_anosTxWaitProcList 弹出后加入.
     *       - 操作全程屏蔽中断.
     *       - 成功加入后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_TRANS_QUEUE_MASK.
     */
    anos_err_t ANOS_Pktd_RAT_Tx_Wait_TransQ_Enq(anos_pktd_t *f_enqElem_ptr)
    {

        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_TransQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq RAT_Tx_Wait_TransQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_TransQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(g_anosTxWaitTransQ_rat_ptr, f_enqElem_ptr);
        _critical_sec_end();

        if (g_anosTxWaitTransQ_rat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_TransQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_TRANS_QUEUE_MASK);

        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief 从 RAT 发送等待传输队列中移除数据包
     * @return anos_pktd_t* 移除的数据包指针
     *         - 非 NULL: 成功移除数据包
     *         - ANOS_NULL: 队列为空或移除失败
     * @note 从 g_anosTxWaitTransQ_rat 队列中移除数据包.
     *       - 操作全程屏蔽中断.
     *       - 成功移除后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_TRANS_QUEUE_MASK.
     */
    anos_pktd_t *ANOS_Pktd_RAT_Tx_Wait_TransQ_Deq(void)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_rat_ptr);
        _critical_sec_end();

        if (g_anosTxWaitTransQ_rat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_TransQ Empty!\n\r");
            return ANOS_NULL;
        }

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq RAT_Tx_Wait_TransQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_TRANS_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_TransQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_TRANS_QUEUE_MASK);
        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief 将数据包加入 RAT 等待发送完成队列
     * @param f_enqElem_ptr 待加入队列的数据包描述符指针 (anos_pktd_t *)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入 g_anosTxWaitDoneQ_rat
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包状态不是 ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_TRANS_QUEUE_MASK
     *                       - 队列已满
     * @note 该函数将已传输给DMA的数据包加入全局 RAT 等待发送完成队列 g_anosTxWaitDoneQ_rat.
     *       - 通常由 CPU 在非中断上下文中调用,从 g_anosTxWaitTransQ_rat 弹出后加入.
     *       - 操作全程屏蔽中断.
     *       - 成功加入后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_DONE_QUEUE_MASK.
     */
    anos_err_t ANOS_Pktd_RAT_Tx_Wait_DoneQ_Enq(anos_pktd_t *f_enqElem_ptr)
    {
        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_DoneQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq RAT_Tx_Wait_DoneQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_TRANS_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_DoneQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(g_anosTxWaitDoneQ_rat_ptr, f_enqElem_ptr);
        _critical_sec_end();

        if (g_anosTxWaitDoneQ_rat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_DoneQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_DONE_QUEUE_MASK);

        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }
    /**
     * @brief 从 RAT 等待发送完成队列中移除数据包
     * @return anos_pktd_t* 移除的数据包指针
     *         - 非 NULL: 成功移除数据包
     *         - ANOS_NULL: 队列为空或移除失败
     * @note 从 g_anosTxWaitDoneQ_rat 队列中移除数据包.
     *       - 操作全程屏蔽中断.
     *       - 成功移除后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_DONE_QUEUE_MASK.
     */
    anos_pktd_t *ANOS_Pktd_RAT_Tx_Wait_DoneQ_Deq(void)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(g_anosTxWaitDoneQ_rat_ptr);
        _critical_sec_end();

        if (g_anosTxWaitDoneQ_rat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_DoneQ Empty!\n\r");
            return ANOS_NULL;
        }

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq RAT_Tx_Wait_DoneQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_IN_RAT_TX_WAIT_DONE_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: RAT_Tx_Wait_TransQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_RAT_TX_WAIT_DONE_QUEUE_MASK);
        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief 将数据包加入 CAT 发送等待传输队列
     * @param[in] f_qPriority 发送队列优先级 (anos_tx_queue_prority_t)
     *                有效值:
     *                - e_txQ_priority_ctrl0 (最高优先级)
     *                - e_txQ_priority_ctrl1
     *                - e_txQ_priority_ctrl2
     *                - e_txQ_priority_ctrl3
     *                - e_txQ_priority_data0
     *                - e_txQ_priority_data1
     *                - e_txQ_priority_data2
     *                - e_txQ_priority_data3 (最低优先级)
     * @param[in] f_enqElem_ptr 待加入队列的数据包描述符指针 (anos_pktd_t *)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入指定的 g_anosTxWaitTransQ_ctrl0-3/data0-3 队列
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包状态不是 ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK
     *                       - 队列已满
     *                       - 优先级无效
     * @note 该函数将处理完成的数据包加入指定的 CAT 发送等待传输队列 (g_anosTxWaitTransQ_ctrl0-3/data0-3).
     *       - 通常由 CPU 在非中断上下文中调用,从 g_anosTxWaitProcList 弹出后加入.
     *       - 操作全程屏蔽中断.
     *       - 成功加入后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_TRANS_QUEUE_MASK.
     *       - 使用 ANOS_DASSERT 验证优先级有效性,若无效则触发调试断言.
     * @warning 调用者需确保优先级参数在有效范围内,ANOS_DASSERT 在发布模式下可能被禁用.
     */

    anos_err_t ANOS_Pktd_CAT_Tx_Wait_TransQ_Enq(anos_tx_queue_prority_t f_qPriority,
                                                anos_pktd_t *f_enqElem_ptr)
    {
        ANOS_DASSERT(f_qPriority == e_txQ_priority_ctrl0 ||
                         f_qPriority == e_txQ_priority_ctrl1 ||
                         f_qPriority == e_txQ_priority_ctrl2 ||
                         f_qPriority == e_txQ_priority_ctrl3 ||
                         f_qPriority == e_txQ_priority_data0 ||
                         f_qPriority == e_txQ_priority_data1 ||
                         f_qPriority == e_txQ_priority_data2 ||
                         f_qPriority == e_txQ_priority_data3,
                     "ERR: No Such Queue Priority Error CAT_Tx_Wait_TransQ_Enq\n\r", ANOS_ERROR);

        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: CAT_Tx_Wait_TransQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq CAT_Tx_Wait_TransQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_TX_WAIT_PROC_LIST_MASK &&
            f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_CAT_RESTRANS_MASK)
        {
            LOCAL_PRINTF("ERR: CAT_Tx_Wait_TransQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        switch (f_qPriority)
        {
        case e_txQ_priority_ctrl0:
        {
            anos_queue_enq(g_anosTxWaitTransQ_ctrl0_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl0_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl0 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }
        case e_txQ_priority_ctrl1:
        {
            anos_queue_enq(g_anosTxWaitTransQ_ctrl1_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl1_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl1 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }
        case e_txQ_priority_ctrl2:
        {
            anos_queue_enq(g_anosTxWaitTransQ_ctrl2_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl2_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl2 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }
        case e_txQ_priority_ctrl3:
        {
            anos_queue_enq(g_anosTxWaitTransQ_ctrl3_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl3_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl3 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }
        case e_txQ_priority_data0:
        {
            anos_queue_enq(g_anosTxWaitTransQ_data0_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data0_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data0 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }
        case e_txQ_priority_data1:
        {
            anos_queue_enq(g_anosTxWaitTransQ_data1_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data1_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data1 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }
        case e_txQ_priority_data2:
        {
            anos_queue_enq(g_anosTxWaitTransQ_data2_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data2_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data2 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }
        case e_txQ_priority_data3:
        {
            anos_queue_enq(g_anosTxWaitTransQ_data3_ptr, f_enqElem_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data3_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data3 Full!\n\r");
                goto TAG_PKTD_Free;
            }
            break;
        }

        default:
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: WTF?! How the fuck did you get here?\n\r");
            goto TAG_PKTD_Free;
            break;
        }
        }

        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_TRANS_QUEUE_MASK);
        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }

    /**
     * @brief 从 CAT 发送等待传输队列中移除数据包
     * @param f_qPriority 发送队列优先级 (anos_tx_queue_prority_t)
     *                有效值:
     *                - e_txQ_priority_ctrl0 (最高优先级)
     *                - e_txQ_priority_ctrl1
     *                - e_txQ_priority_ctrl2
     *                - e_txQ_priority_ctrl3
     *                - e_txQ_priority_data0
     *                - e_txQ_priority_data1
     *                - e_txQ_priority_data2
     *                - e_txQ_priority_data3 (最低优先级)
     * @return anos_pktd_t* 移除的数据包指针
     *         - 非 NULL: 成功移除数据包
     *         - ANOS_NULL: 队列为空 优先级无效或移除失败
     * @note 该函数从指定的 CAT 发送等待传输队列 (g_anosTxWaitTransQ_ctrl0-3/data0-3) 中移除数据包.
     *       - 操作全程屏蔽中断.
     *       - 成功移除后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_TRANS_QUEUE_MASK.
     *       - 使用 ANOS_DASSERT 验证优先级有效性,若无效则触发调试断言.
     * @warning 调用者需确保优先级参数在有效范围内,ANOS_DASSERT 在发布模式下可能被禁用.
     */
    anos_pktd_t *ANOS_Pktd_CAT_Tx_Wait_TransQ_Deq(anos_tx_queue_prority_t f_qPriority)
    {
        ANOS_DASSERT(f_qPriority == e_txQ_priority_ctrl0 ||
                         f_qPriority == e_txQ_priority_ctrl1 ||
                         f_qPriority == e_txQ_priority_ctrl2 ||
                         f_qPriority == e_txQ_priority_ctrl3 ||
                         f_qPriority == e_txQ_priority_data0 ||
                         f_qPriority == e_txQ_priority_data1 ||
                         f_qPriority == e_txQ_priority_data2 ||
                         f_qPriority == e_txQ_priority_data3,
                     "ERR: No Such Queue Priority Error CAT_Tx_Wait_TransQ_Deq\n\r", ANOS_NULL);

        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        switch (f_qPriority)
        {
        case e_txQ_priority_ctrl0:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_ctrl0_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl0_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl0 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }
        case e_txQ_priority_ctrl1:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_ctrl1_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl1_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl1 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }
        case e_txQ_priority_ctrl2:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_ctrl2_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl2_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl2 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }
        case e_txQ_priority_ctrl3:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_ctrl3_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_ctrl3_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl3 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }
        case e_txQ_priority_data0:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_data0_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data0_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data0 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }
        case e_txQ_priority_data1:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_data1_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data1_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data1 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }
        case e_txQ_priority_data2:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_data2_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data2_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data2 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }
        case e_txQ_priority_data3:
        {
            r_pktd_ptr = anos_queue_deq(g_anosTxWaitTransQ_data3_ptr);
            _critical_sec_end();
            if (g_anosTxWaitTransQ_data3_ptr->m_q_errCode != ANOS_QEOK)
            {
                LOCAL_PRINTF("ERR: TxWaitTransQ_data3 Empty!\n\r");
                return ANOS_NULL;
            }
            break;
        }

        default:
        {
            _critical_sec_end();
            LOCAL_PRINTF("ERR: WTF?! How the fuck did you get here?\n\r");
            return ANOS_NULL;
            break;
        }
        }

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq TxWaitTransQ_ctrl0-3/data0-3!\n\r");
            goto TAG_PKTD_Free;
        }

        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_TRANS_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl0-3/data0-3_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_TRANS_QUEUE_MASK);

        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

    /**
     * @brief 将数据包加入 CAT 等待发送完成队列
     * @param f_enqElem_ptr 待加入队列的数据包描述符指针 (anos_pktd_t *)
     * @return anos_err_t 操作结果
     *         - ANOS_EOK: 成功加入 g_anosTxWaitDoneQ_cat
     *         - ANOS_ERROR: 操作失败,可能原因:
     *                       - f_enqElem_ptr 为 NULL
     *                       - 数据包未被锁定 (m_isUsed != 1)
     *                       - 数据包状态不是 ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_TRANS_QUEUE_MASK
     *                       - 队列已满
     * @note 该函数将已传输给DMA的数据包加入全局 RAT 等待发送完成队列 g_anosTxWaitDoneQ_cat.
     *       - 通常由 CPU 在非中断上下文中调用,从 anos_queue_cat_transq_t 弹出后加入.
     *       - 操作全程屏蔽中断.
     *       - 成功加入后,数据包状态更新为 ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_DONE_QUEUE_MASK.
     */
    anos_err_t ANOS_Pktd_CAT_Tx_Wait_DoneQ_Enq(anos_pktd_t *f_enqElem_ptr)
    {
        if (f_enqElem_ptr == ANOS_NULL)
        {
            LOCAL_PRINTF("ERR: CAT_Tx_Wait_DoneQ_Enq Enq NULL!\n\r");
            return ANOS_ERROR;
        }

        if (f_enqElem_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Enq CAT_Tx_Wait_DoneQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (f_enqElem_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_TRANS_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: CAT_Tx_Wait_DoneQ_Enq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        _critical_sec_start();
        anos_queue_enq(g_anosTxWaitDoneQ_cat_ptr, f_enqElem_ptr);
        _critical_sec_end();

        if (g_anosTxWaitDoneQ_cat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: CAT_Tx_Wait_DoneQ_Enq Full!\n\r");
            goto TAG_PKTD_Free;
        }
        anos_pktd_process_trace(f_enqElem_ptr, ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_DONE_QUEUE_MASK);

        return ANOS_EOK;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(f_enqElem_ptr);
        return ANOS_ERROR;
    }
    /**
     * @brief 从 CAT 发送等待传输队列中移除数据包
     * @return anos_pktd_t* 移除的数据包指针
     *         - 非 NULL: 成功移除数据包
     *         - ANOS_NULL: 队列为空 优先级无效或移除失败
     * @note 该函数从指定的 CAT 等待发送完成队列 (g_anosTxWaitDoneQ_cat_ptr) 中移除数据包.
     *       - 操作全程屏蔽中断.
     *       - 成功移除后,数据包状态更新为 ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_DONE_QUEUE_MASK.
     *       - 使用 ANOS_DASSERT 验证优先级有效性,若无效则触发调试断言.
     * @warning 调用者需确保优先级参数在有效范围内,ANOS_DASSERT 在发布模式下可能被禁用.
     */
    anos_pktd_t *ANOS_Pktd_CAT_Tx_Wait_DoneQ_Deq(void)
    {
        anos_pktd_t *r_pktd_ptr;

        _critical_sec_start();
        r_pktd_ptr = anos_queue_deq(g_anosTxWaitDoneQ_cat_ptr);
        _critical_sec_end();

        if (g_anosTxWaitDoneQ_cat_ptr->m_q_errCode != ANOS_QEOK)
        {
            LOCAL_PRINTF("ERR: CAT_Tx_Wait_DoneQ Empty!\n\r");
            return ANOS_NULL;
        }

        if (r_pktd_ptr->m_isUsed != 1)
        {
            LOCAL_PRINTF("ERR: An Unlocked Pktd Deq CAT_Tx_Wait_DoneQ!\n\r");
            goto TAG_PKTD_Free;
        }
        if (r_pktd_ptr->m_pktd_proc_sts[0] != ANOS_PKTD_PROCESS_IN_CAT_TX_WAIT_DONE_QUEUE_MASK)
        {
            LOCAL_PRINTF("ERR: CAT_Tx_Wait_TransQ_Deq - Error Process Status!\n\r");
            goto TAG_PKTD_Free;
        }

        anos_pktd_process_trace(r_pktd_ptr, ANOS_PKTD_PROCESS_OUT_CAT_TX_WAIT_DONE_QUEUE_MASK);
        return r_pktd_ptr;

    TAG_PKTD_Free:
        ANOS_Pktd_Free_ItMask(r_pktd_ptr);
        return ANOS_NULL;
    }

#ifdef __cplusplus
}
#endif // Compatible C++
