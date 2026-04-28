/*---------------------------*\
			Include
\*---------------------------*/
#include "ha_trx_test.h" //"this_task.h"
#include "ha_trx_svc.h"	 //"father_svc.h"
#include "anostask.h"
#include "anosusvc.h"

#include "anostwtim.h"
#include "anos_ha_lmac.h"
#include "anostime_ex.h"
#include "anos80211frm.h"
#include "anospktd.h"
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

#define _TASK_NAME "svct#-ha_trx_test"
#define _TASK_TYPE e_tType_resident
#define _TASK_PRIORITY e_tPriority_1

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 本主线程任务管理描述符
	 */
	static anos_taskmd_t *fg_taskmd_ptr = ANOS_NULL;

	/**
	 * @brief 本主线程测试任务定时器
	 */
	static anos_twtim_t *fg_testTimer0_ptr = ANOS_NULL;

	static uint16_t fg_sn = 0;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr);
	static void _task_init(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);
	static void _task_deinit(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr);

	static void timer0_callback(void);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 混合接入收发器测试任务主函数
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前收发器服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 此函数当前仅作框架预留:
	 *       - 实际测试功能通过定时器回调函数实现
	 *       - 主要进行参数有效性验证和父服务类型验证(e_uSvcType_hatrx)
	 *       - 功能实现见timer0_callback()函数
	 */
	static void _task(anos_taskmd_t *f_thisTaskmd_ptr, void *f_usrPara_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		if (f_thisTaskmd_ptr == ANOS_NULL || thisSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] Invalid\n\r", __FILE__, __LINE__);
			return;
		}

		anos_err_t r = ANOS_EOK;
		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;

		fatherSvc_ptr = Ha_Trx_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hatrx)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		return;
	}

	/**
	 * @brief 判断测试任务是否需要运行
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_para_ptr 用户参数指针,指向当前收发器服务描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return anos_task_assert_t 任务断言状态:
	 *         - \b e_tAssert_run: 父服务有效时始终返回运行状态
	 *         - \b e_tAssert_wait: 父服务不存在或类型错误
	 *         - \b e_tAssert_err: 参数无效
	 * @note 简化版断言函数:
	 *       - 主要验证父服务是否存在且类型正确
	 *       - 实际任务调度由定时器驱动,此断言保持任务持续运行
	 */
	static anos_task_assert_t _task_ast(anos_taskmd_t *f_thisTaskmd_ptr, void *f_para_ptr)
	{
		anos_usvcd_t *thisSvc_ptr = (anos_usvcd_t *)f_para_ptr;
		if (thisSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _task_ast[%s:%d] Invalid\n\r", __FILE__, __LINE__);
			return e_tAssert_err;
		}

		// Usr Assert Logic

		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;

		fatherSvc_ptr = Ha_Trx_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return e_tAssert_wait;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hatrx)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return e_tAssert_wait;
		}

		return e_tAssert_run;

		// 不运行
		return e_tAssert_wait;
	}

	/**
	 * @brief 初始化测试任务的私有资源
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 初始化操作:
	 *       - 创建并配置定时器(fg_testTimer0_ptr)
	 *       - 定时参数: 100ms周期, 递减计数, 浮点计时
	 *       - 注册定时器回调函数(timer0_callback)
	 *       - 启动定时器并启用自动重载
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
		anos_taskd_t *tmpTaskd_ptr = f_thisTaskmd_ptr->m_taskd_ptr;

		/* Usr Init */

		fg_testTimer0_ptr = anos_twtim_alloc();
		anos_twtim_reg(fg_testTimer0_ptr,
					   anos_time_twtim_set_abs_ms(300),
					   e_twtimCountMode_down,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   timer0_callback,
					   ANOS_NULL);
		anos_twtim_add(fg_testTimer0_ptr);
		anos_twtim_it_enable(fg_testTimer0_ptr);
		anos_twtim_autoreload_enable(fg_testTimer0_ptr);
		anos_twtim_start(fg_testTimer0_ptr);
	}

	/**
	 * @brief 清理测试任务的私有资源
	 * @param f_thisTaskmd_ptr 当前任务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_taskmd_t 任务描述符.
	 * @param f_usrPara_ptr 用户参数指针,指向当前服务的描述符.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符.
	 * @return 无返回值.
	 * @note 资源回收操作:
	 *       - 停止并删除定时器(fg_testTimer0_ptr)
	 *       - 释放定时器资源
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

		anos_twtim_stop(fg_testTimer0_ptr);
		anos_twtim_del(fg_testTimer0_ptr);
	}

	/**
	 * @brief 测试任务定时器回调函数
	 * @return 无返回值
	 * @note 执行核心测试操作:
	 *       - 根据HA_TRX_TEST_MODE_SEL配置生成不同类型的测试包
	 *       - 模式1: 生成并发送信标帧(beacon)
	 *       - 模式2: 生成并发送数据帧(data frame)
	 *       - 其他模式: 交替生成信标帧和数据帧
	 *       - 设置包序列号 优先级等参数
	 *       - 将生成的包添加到发送等待处理队列
	 */
	static void timer0_callback()
	{

		anos_err_t r = ANOS_EOK;
		anos_usvcd_t *fatherSvc_ptr = ANOS_NULL;
		anos_pktd_t *temp_node;
		uint8_t dst_addr[PKT_MAC_ADDR_WIDTH_TEST] = ANOS_DEVICE_802_11_MAC_ADDR2;
		uint8_t bssid[PKT_MAC_ADDR_WIDTH_TEST] = PKT_BSSID_TEST;

		fatherSvc_ptr = Ha_Trx_Svc_Get_Usvcd();
		if (fatherSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: _task[%s:%d] fatherSvc Lost\n\r", __FILE__, __LINE__);
			return;
		}
		if (fatherSvc_ptr->m_uSvcType != e_uSvcType_hatrx)
		{
			LOCAL_PRINTF("ERR: _task[%s:%d] fatherSvc Type Error\n\r", __FILE__, __LINE__);
			return;
		}

		int i;

		for (i = 0; i < ONCE_TRANS_PKT_NUM; i++)
		{

#if (HA_TRX_TEST_MODE_SEL == 1)

			// if (anos_queue_get_remain(g_anosTxWaitTransQ_rat_ptr) < ONCE_TRANS_PKT_NUM + 1)
			// {
			// 	//				LOCAL_PRINTF("CWR: This callback rat not allocate pkt\n\r");
			// 	return;
			// }

			// temp_node = ANOS_Pktd_Alloc(e_pktd_alloc_80211mac, PKT_LEN_1 - PKTGEN_HY_PHY_CTRL_LEN - PKTGEN_MAC_80211_HDR_LEN);
			// if (temp_node == ANOS_NULL)
			// {
			// 	LOCAL_PRINTF("ERR: alloc rat pkt failed!\n\r");
			// 	return ANOS_ERROR;
			// }

			// //* use beacon
			// r = hybrid_access_bss_build_beacon(temp_node, bssid, 100, PKT_MCS_TEST, PKT_BEACON_LEVEL_TEST, ANOS_FALSE);
			// if (r != ANOS_EOK)
			// {
			// 	LOCAL_PRINTF("ERR: bulid beacon failed in ha_trx_test !");
			// 	ANOS_Pktd_Free(temp_node);
			// 	return;
			// }

			// //* 设置物理控制序号(兼容linux - 多此一举)
			// anos_set_rat_cfg_hdr_tx_sn(temp_node, fg_sn);

			// //* 设置MAC头序号
			// r = pktgen_mac_80211_set_seq_ctrl(temp_node, fg_sn);
			// if (r != ANOS_EOK)
			// {
			// 	LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
			// 	ANOS_Pktd_Free(temp_node);
			// 	return ANOS_ERROR;
			// }
			// //* 配置Beacon节点等级
			// ANOS_HA_Rx_Beacon_Cfg_Data(bssid, PKT_BEACON_LEVEL_TEST - 1);

			// //* use data
			// uint8_t dstAddr[6] = ANOS_LOW_MAC_ADDR2; // ANOS_DEVICE_ETH1_MAC_ADDR;// {0xaa, 0xaa, 0xaa, 0xbb, 0xbb, 0xbb};
			// r = hybrid_access_bss_build_data(temp_node, bssid, ANOS_80211G_64QAM23_MCS, dstAddr, ANOS_TRUE, 3);
			// if (r != ANOS_EOK)
			// {
			// 	LOCAL_PRINTF("ERR: bulid data failed in ha_trx_test !");
			// 	ANOS_Pktd_Free(temp_node);
			// 	return;
			// }
			// //* 设置物理控制序号(兼容linux - 多此一举)
			// anos_set_rat_cfg_hdr_tx_sn(temp_node, fg_sn);

			// r = pktgen_mac_80211_set_seq_ctrl(temp_node, fg_sn);
			// if (r != ANOS_EOK)
			// {
			// 	LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
			// 	ANOS_Pktd_Free(temp_node);
			// 	return ANOS_ERROR;
			// }

			// fg_sn++;

			// ANOS_Pktd_Tx_Wait_ProcL_Add(temp_node);
			// if (r != ANOS_EOK)
			// {
			// 	LOCAL_PRINTF("ERR: add pkt to tx wait process list failed in ha_trx_test !\n\r");
			// 	return ANOS_ERROR;
			// }

#elif (HA_TRX_TEST_MODE_SEL == 2)

		if (anos_queue_get_remain(g_anosTxWaitTransQ_ctrl0_ptr) < ONCE_TRANS_PKT_NUM + 1)
		{
			LOCAL_PRINTF("CWR: This callback cat not allocate pkt\n\r");
			return;
		}

		temp_node = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac, PKT_LEN_0 - PKTGEN_HY_PHY_CTRL_LEN - PKTGEN_MAC_80211_HDR_LEN);
		if (temp_node == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: alloc cat pkt failed!\n\r");
			return ANOS_ERROR;
		}

		r = pktgen_mac_80211_set_data_pkt_hdr(temp_node, PKT_TYPE_TEST, PKT_FLAG_TEST, ANOS_80211G_64QAM34_MCS, dst_addr, bssid);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: cat set test MAC hdr failed in ha_trx_test !\n\r");
			ANOS_Pktd_Free(temp_node);
			return;
		}

		r = pktgen_mac_80211_set_seq_ctrl(temp_node, fg_sn);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
			ANOS_Pktd_Free(temp_node);
			return ANOS_ERROR;
		}

		temp_node->m_retrans_ctr.m_sn = fg_sn;
		// temp_node->m_priority = (uint8_t)((anos_tx_queue_prority_t)(fg_sn % 8));
		fg_sn++;

		r = pktgen_phy_hdr_gen(temp_node, ANOS_80211G_64QAM34_MCS, 0, 0, 0, 0, 0, 0);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: cat config phy hdr failed in ha_trx_test !\n\r");
			return;
		}

		memset(temp_node->m_payload_start_ptr, 5, temp_node->m_payloadLen);
		ANOS_DCacheFlushRange((uint8_t *)temp_node->m_pbuf_start_ptr, 4096);

		if (anos_queue_get_remain(g_anosTxWaitTransQ_ctrl0_ptr) > ONCE_TRANS_PKT_NUM)
		{
			ANOS_Pktd_Tx_Wait_ProcL_Add(temp_node);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: add pkt to tx wait process list failed in ha_trx_test !\n\r");
				return ANOS_ERROR;
			}
		}
		else
		{
			ANOS_Pktd_Free_ItMask(temp_node);
			LOCAL_PRINTF("CWR: CAT Tx Test Q0 Almost Full\n\r");
			return ANOS_EOK;
		}
#else
		if ((fg_sn % 2) == 0)
		{
			// int capicity;
			// capicity = ANOS_CAT_Get_Tx_FIFO_Left();

			if (anos_queue_get_remain(g_anosTxWaitTransQ_rat_ptr) < ONCE_TRANS_PKT_NUM + 1) // RAT CAT 混合发送时,剩余容量可以考虑减半
			{
				// LOCAL_PRINTF("CWR: This callback rat not allocate pkt\n\r");
				return;
			}

			temp_node = ANOS_Pktd_Alloc(e_pktd_alloc_80211mac, PKT_LEN_0 - PKTGEN_HY_PHY_CTRL_LEN - PKTGEN_MAC_80211_HDR_LEN);
			if (temp_node == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: alloc cat pkt failed!\n\r");
				return ANOS_ERROR;
			}

			r = pktgen_mac_80211_set_data_pkt_hdr(temp_node, PKT_TYPE_TEST, PKT_FLAG_TEST, ANOS_80211G_64QAM34_MCS, dst_addr, bssid);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: cat set test MAC hdr failed in ha_trx_test !\n\r");
				ANOS_Pktd_Free(temp_node);
				return;
			}
			r = pktgen_mac_80211_set_seq_ctrl(temp_node, fg_sn);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
				ANOS_Pktd_Free(temp_node);
				return ANOS_ERROR;
			}

			temp_node->m_retrans_ctr.m_sn = fg_sn;
			temp_node->m_priority = (uint8_t)((anos_tx_queue_prority_t)(fg_sn % 8));
			fg_sn++;

			r = pktgen_phy_hdr_gen(temp_node, ANOS_80211G_64QAM34_MCS, 0);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: cat config phy hdr failed in ha_trx_test !\n\r");
				return;
			}

			memset(temp_node->m_payload_start_ptr, 5, temp_node->m_payloadLen);

			ANOS_DCacheFlushRange((uint8_t *)temp_node->m_pbuf_start_ptr, (uint32_t)(((uint8_t *)temp_node->m_payload_end_ptr) - temp_node->m_pbuf_start_ptr));

			ANOS_Pktd_Tx_Wait_ProcL_Add(temp_node);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: add pkt to tx wait process list failed in ha_trx_test !\n\r");
				return ANOS_ERROR;
			}
		}
		else
		{

			if (anos_queue_get_remain(g_anosTxWaitTransQ_rat_ptr) < ONCE_TRANS_PKT_NUM + 1) // RAT CAT 混合发送时,剩余容量可以考虑减半
			{
				// LOCAL_PRINTF("CWR: This callback rat not allocate pkt\n\r");
				return;
			}

			temp_node = ANOS_Pktd_Alloc(e_pktd_alloc_80211mac, PKT_LEN_1 - PKTGEN_HY_PHY_CTRL_LEN - PKTGEN_MAC_80211_HDR_LEN);
			if (temp_node == ANOS_NULL)
			{
				LOCAL_PRINTF("ERR: alloc rat pkt failed!\n\r");
				return ANOS_ERROR;
			}
			r = hybrid_access_bss_build_beacon(temp_node, bssid, 100, PKT_MCS_TEST, PKT_BEACON_LEVEL_TEST, ANOS_FALSE);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: bulid beacon failed in ha_trx_test !");
				ANOS_Pktd_Free(temp_node);
				return;
			}
			r = pktgen_mac_80211_set_seq_ctrl(temp_node, fg_sn);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: set mac frame header sequence control filed failed!\n\r");
				ANOS_Pktd_Free(temp_node);
				return ANOS_ERROR;
			}

			fg_sn++;

			ANOS_HA_Rx_Beacon_Cfg_Data(bssid, PKT_BEACON_LEVEL_TEST - 1);

			ANOS_Pktd_Tx_Wait_ProcL_Add(temp_node);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: add pkt to tx wait process list failed in ha_trx_test !\n\r");
				return ANOS_ERROR;
			}
		}
#endif
		}
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 获取测试任务的任务描述符
	 * @return anos_taskmd_t* 任务描述符指针:
	 *         - 成功: 有效的任务描述符指针
	 *         - 失败: ANOS_NULL
	 * @note 用于获取任务句柄,供任务管理函数使用
	 */
	anos_taskmd_t *Ha_TRX_Test_Task_Get_Taskmd(void)
	{
		return (fg_taskmd_ptr);
	}

	/**
	 * @brief 将测试任务注册并添加到指定服务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 任务注册并添加成功
	 *         - \b ANOS_ERROR: 注册或添加失败
	 * @note 任务初始化流程:
	 *       - 注册任务到微服务框架
	 *       - 将任务添加到微服务的任务队列
	 *       任务启动后会定时生成测试数据包
	 */
	anos_err_t Ha_TRX_Test_Task_Add_To(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		// 主线程任务
		fg_taskmd_ptr = ANOS_USvc_Task_Reg(thisSvc_ptr,
										   _TASK_NAME,
										   _TASK_TYPE,
										   _TASK_PRIORITY,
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
			LOCAL_PRINTF("ERR: Usvc Reg Task [%s] Error \n\r", _TASK_NAME);
			return ANOS_ERROR;
		}

		// 调用微服务版本任务添加
		r = ANOS_USvc_Task_Add(thisSvc_ptr, fg_taskmd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Usvc Add Task [%s] Error \n\r", _TASK_NAME);
			return ANOS_ERROR;
		}

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中删除测试任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 任务销毁流程:
	 *       - 从微服务任务队列删除任务
	 *       - 重置任务描述符指针
	 *       注意: 此操作会停止测试数据包生成
	 */
	anos_err_t Ha_TRX_Test_Task_Delete_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Del(thisSvc_ptr, fg_taskmd_ptr);
		fg_taskmd_ptr = ANOS_NULL;

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 在服务中挂起测试任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err_t 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 任务挂起操作:
	 *       - 暂停任务执行
	 *       - 定时器回调函数将不再生成新数据包
	 */
	anos_err_t Ha_TRX_Test_Task_Suspend_In(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Suspend(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

	/**
	 * @brief 从服务中恢复测试任务
	 * @param thisSvc_ptr 目标微服务描述符指针
	 *        有效参数:
	 *        - \b 非空指针,指向有效的 anos_usvcd_t 服务描述符
	 * @return anos_err极 操作状态:
	 *         - \b ANOS_EOK: 操作成功
	 * @note 任务恢复操作:
	 *       - 重新激活任务执行
	 *       - 定时器回调函数将恢复生成测试数据包
	 */
	anos_err_t Ha_TRX_Test_Task_Resum_From(anos_usvcd_t *thisSvc_ptr)
	{
		ANOS_USvc_Task_Resume(thisSvc_ptr, fg_taskmd_ptr);

		/* Other Usr Logic */

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
