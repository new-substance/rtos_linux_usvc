//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-06 20:18:26
 * File Name: anos_pktddump.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-06
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anos_pktddump.h"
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

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 网络包描述符内存资源监视器
	 * @param void 无输入参数,依赖全局链表和队列指针
	 * @return void 无返回值,状态通过 LOCAL_PRINTF 输出
	 * @note
	 *       - 监视以下链表和队列的内存使用情况:
	 *         - 链表:PktdList(包描述符内存池) RxWaitRcvList(待接收包) TxWaitProcList(待处理发送包)
	 *         - 队列:RxWaitAckQ(接收确认) RxWaitProcQ(待处理接收) TxWaitTransQ_ctrl0-3(控制通道) TxWaitTransQ_data0-3(数据通道) TxWaitTransQ_rat(速率控制)
	 *       - 门限检查:
	 *         - PktdList:节点数不得超过 ANOS_PKTD_LIST_ASSERT_MAXNUM * (1.0 - ANOS_PKTD_LIST_CAP_ASSERT_GATE)(95%)
	 *         - RxWaitRcvList/TxWaitProcList:节点数不得超过 ANOS_PKTD_LIST_ASSERT_MAXNUM * ANOS_PKTD_LIST_CAP_ASSERT_GATE(5%)
	 *         - 队列:已用容量不得超过对应容量(如 ANOS_RX_WAIT_ACKQ_CAP)的 ANOS_PKTD_QUEUE_CAP_ASSERT_GATE(5%)
	 *       - 使用 ANOS_DASSERT 检查门限,超限时输出警告(如 CWR: PktdList Cap Almost Runs Out!)
	 *       - 检查队列错误码(m_q_errCode),非 ANOS_QEOK 时输出错误并返回
	 *       - 输出通过 LOCAL_PRINTF,换行符 \n\r,正常结束输出 INF: ANOS Pktd Resource OK
	 *       - 使用临界区(_critical_sec_start/end)保护访问,确保线程安全
	 *       - 适配 Zynq-7000 Cortex-A9,需 XBSP_PSUart_Init 初始化 UART
	 *       - 未测试,需验证门限值和错误码处理
	 */
	void ANOS_Pktd_Resource(void)
	{
		uint32_t tmp_anosPktdList_count = 0;
		uint32_t tmp_anosRxWaitRcvList_count = 0;
		uint32_t tmp_anosTxWaitProcList_count = 0;

		uint32_t tmp_anosRxWaitAckQ_used = 0;
		uint32_t tmp_anosRxWaitProcQ_used = 0;
		uint32_t tmp_anosTxWaitTransQ_ctrl0_used = 0;
		uint32_t tmp_anosTxWaitTransQ_ctrl1_used = 0;
		uint32_t tmp_anosTxWaitTransQ_ctrl2_used = 0;
		uint32_t tmp_anosTxWaitTransQ_ctrl3_used = 0;
		uint32_t tmp_anosTxWaitTransQ_data0_used = 0;
		uint32_t tmp_anosTxWaitTransQ_data1_used = 0;
		uint32_t tmp_anosTxWaitTransQ_data2_used = 0;
		uint32_t tmp_anosTxWaitTransQ_data3_used = 0;
		uint32_t tmp_anosTxWaitTransQ_rat_used = 0;
		uint32_t tmp_anosTxWaitDownQ_cat_used = 0;
		uint32_t tmp_anosTxWaitDownQ_rat_used = 0;

		_critical_sec_start(1);
		tmp_anosPktdList_count = anos_list_count(g_anosPktdList_ptr);
		_critical_sec_end(1);

		_critical_sec_start(2);
		tmp_anosRxWaitRcvList_count = anos_list_count(g_anosRxWaitRcvList_ptr);
		_critical_sec_end(2);

		_critical_sec_start(3);
		tmp_anosTxWaitProcList_count = anos_list_count(g_anosTxWaitProcList_ptr);
		_critical_sec_end(3);

		_critical_sec_start(4);
		tmp_anosRxWaitAckQ_used = anos_queue_get_used(g_anosRxWaitAckQ_ptr);
		tmp_anosRxWaitProcQ_used = anos_queue_get_used(g_anosRxWaitProcQ_ptr);
		tmp_anosTxWaitTransQ_ctrl0_used = anos_queue_get_used(g_anosTxWaitTransQ_ctrl0_ptr);
		tmp_anosTxWaitTransQ_ctrl1_used = anos_queue_get_used(g_anosTxWaitTransQ_ctrl1_ptr);
		tmp_anosTxWaitTransQ_ctrl2_used = anos_queue_get_used(g_anosTxWaitTransQ_ctrl2_ptr);
		tmp_anosTxWaitTransQ_ctrl3_used = anos_queue_get_used(g_anosTxWaitTransQ_ctrl3_ptr);
		tmp_anosTxWaitTransQ_data0_used = anos_queue_get_used(g_anosTxWaitTransQ_data0_ptr);
		tmp_anosTxWaitTransQ_data1_used = anos_queue_get_used(g_anosTxWaitTransQ_data1_ptr);
		tmp_anosTxWaitTransQ_data2_used = anos_queue_get_used(g_anosTxWaitTransQ_data2_ptr);
		tmp_anosTxWaitTransQ_data3_used = anos_queue_get_used(g_anosTxWaitTransQ_data3_ptr);
		tmp_anosTxWaitTransQ_rat_used = anos_queue_get_used(g_anosTxWaitTransQ_rat_ptr);
		tmp_anosTxWaitDownQ_cat_used = anos_queue_get_used(g_anosTxWaitDoneQ_cat_ptr);
		tmp_anosTxWaitDownQ_rat_used = anos_queue_get_used(g_anosTxWaitDoneQ_rat_ptr);
		_critical_sec_end(4);

		LOCAL_PRINTF("DBG: PktdList_count:%d/inf\n\r", tmp_anosPktdList_count);
		LOCAL_PRINTF("DBG: RxWaitRcvList_count:%d/inf\n\r", tmp_anosRxWaitRcvList_count);
		LOCAL_PRINTF("DBG: TxWaitProcList_count:%d/inf\n\r", tmp_anosTxWaitProcList_count);

		LOCAL_PRINTF("DBG: RxWaitAckQ_used:%d/%d\n\r", tmp_anosRxWaitAckQ_used, ANOS_RX_WAIT_ACKQ_CAP);
		LOCAL_PRINTF("DBG: RxWaitProcQ_used:%d/%d\n\r", tmp_anosRxWaitProcQ_used, ANOS_RX_WAIT_PROCQ_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_ctrl0_used:%d/%d\n\r", tmp_anosTxWaitTransQ_ctrl0_used, ANOS_TX_WAIT_TRANSQ_CTRL0_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_ctrl1_used:%d/%d\n\r", tmp_anosTxWaitTransQ_ctrl1_used, ANOS_TX_WAIT_TRANSQ_CTRL1_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_ctrl2_used:%d/%d\n\r", tmp_anosTxWaitTransQ_ctrl2_used, ANOS_TX_WAIT_TRANSQ_CTRL2_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_ctrl3_used:%d/%d\n\r", tmp_anosTxWaitTransQ_ctrl3_used, ANOS_TX_WAIT_TRANSQ_CTRL3_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_data0_used:%d/%d\n\r", tmp_anosTxWaitTransQ_data0_used, ANOS_TX_WAIT_TRANSQ_DATA0_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_data1_used:%d/%d\n\r", tmp_anosTxWaitTransQ_data1_used, ANOS_TX_WAIT_TRANSQ_DATA1_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_data2_used:%d/%d\n\r", tmp_anosTxWaitTransQ_data2_used, ANOS_TX_WAIT_TRANSQ_DATA2_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_data3_used:%d/%d\n\r", tmp_anosTxWaitTransQ_data3_used, ANOS_TX_WAIT_TRANSQ_DATA3_CAP);
		LOCAL_PRINTF("DBG: TxWaitTransQ_rat_used:%d/%d\n\r", tmp_anosTxWaitTransQ_rat_used, ANOS_TX_WAIT_TRANSQ_RAT_CAP);
		LOCAL_PRINTF("DBG: TxWaitDownQ_cat_used:%d/%d\n\r", tmp_anosTxWaitDownQ_cat_used, ANOS_TX_WAIT_DONE_CAP);
		LOCAL_PRINTF("DBG: TxWaitDownQ_rat_used:%d/%d\n\r", tmp_anosTxWaitDownQ_rat_used, ANOS_TX_WAIT_DONE_CAP);

		if (g_anosRxWaitAckQ_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: RxWaitAckQ Error, ErrorCode = %d\n\r", g_anosRxWaitAckQ_ptr->m_q_errCode);
			return;
		}
		if (g_anosRxWaitProcQ_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: RxWaitProcQ Error, ErrorCode = %d\n\r", g_anosRxWaitProcQ_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_ctrl0_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl0 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl0_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_ctrl1_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl1 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl1_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_ctrl2_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl2 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl2_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_ctrl3_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_ctrl3 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_ctrl3_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_data0_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_data0 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_data0_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_data1_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_data1 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_data1_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_data2_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_data2 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_data2_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_data3_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_data3 Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_data3_ptr->m_q_errCode);
			return;
		}
		if (g_anosTxWaitTransQ_rat_ptr->m_q_errCode != ANOS_QEOK)
		{
			LOCAL_PRINTF("ERR: TxWaitTransQ_rat Error, ErrorCode = %d\n\r", g_anosTxWaitTransQ_rat_ptr->m_q_errCode);
			return;
		}

		LOCAL_PRINTF("INF: ANOS Pktd Resource OK\n\r");

		// LOCAL_PRINTF("%d,%d\n\r", tmp_anosPktdList_count, (uint32_t)(ANOS_PKTD_LIST_ASSERT_MAXNUM * (1.0 - ANOS_PKTD_LIST_CAP_ASSERT_GATE)));
		// LOCAL_PRINTF("%d,%d\n\r", tmp_anosRxWaitRcvList_count, (uint32_t)(ANOS_PKTD_LIST_ASSERT_MAXNUM * ANOS_PKTD_LIST_CAP_ASSERT_GATE));
		// LOCAL_PRINTF("%d,%d\n\r", tmp_anosTxWaitProcList_count, (uint32_t)(ANOS_PKTD_LIST_ASSERT_MAXNUM * ANOS_PKTD_LIST_CAP_ASSERT_GATE));

		ANOS_DASSERT(tmp_anosPktdList_count > (uint32_t)(ANOS_PKTD_LIST_ASSERT_MAXNUM * (1.0 - ANOS_PKTD_LIST_CAP_ASSERT_GATE)), "CWR: PktdList Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosRxWaitRcvList_count < (uint32_t)(ANOS_PKTD_LIST_ASSERT_MAXNUM * ANOS_PKTD_LIST_CAP_ASSERT_GATE), "CWR: RxWaitRcvList Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitProcList_count < (uint32_t)(ANOS_PKTD_LIST_ASSERT_MAXNUM * ANOS_PKTD_LIST_CAP_ASSERT_GATE), "CWR: TxWaitProcList Cap Almost Runs Out!\n\r", ANOS_EOK);

		ANOS_DASSERT(tmp_anosRxWaitAckQ_used < (uint32_t)(ANOS_RX_WAIT_ACKQ_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: RxWaitAckQ Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosRxWaitProcQ_used < (uint32_t)(ANOS_RX_WAIT_PROCQ_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: RxWaitProcQ Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_ctrl0_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_RAT_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_ctrl0 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_ctrl1_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_CTRL0_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_ctrl1 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_ctrl2_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_CTRL1_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_ctrl2 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_ctrl3_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_CTRL2_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_ctrl3 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_data0_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_CTRL3_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_data0 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_data1_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_DATA0_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_data1 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_data2_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_DATA1_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_data2 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_data3_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_DATA2_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_data3 Cap Almost Runs Out!\n\r", ANOS_EOK);
		ANOS_DASSERT(tmp_anosTxWaitTransQ_rat_used < (uint32_t)(ANOS_TX_WAIT_TRANSQ_DATA3_CAP * ANOS_PKTD_QUEUE_CAP_ASSERT_GATE), "CWR: TxWaitTransQ_rat Cap Almost Runs Out!\n\r", ANOS_EOK);

		return;
	}

#ifdef __cplusplus
}
#endif // Compatible C++