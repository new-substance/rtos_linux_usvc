//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-06 19:48:34
 * File Name: pot_dump.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-06
 * ------------------
 * Description:
 * 上电测试多次运行Dump时间轮任务
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "pot_dump.h"
#include "pot_svc.h"
#include "anostime_ex.h"
#include "xbsp_emacps.h"
#include "xbsp_mv88e1512.h"
#include "aes_test.h"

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

	/**
	 * @brief 调试信息输出任务(定时任务)
	 */
	static anos_tw_taskmd_t *fg_potDumpTwTaskmd_ptr = ANOS_NULL;

	/**
	 * @brief pot_dump运行计数
	 */
	static uint32_t fg_potDumpRunTimes = 0;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void pot_dump(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);
	static void _pot_dump_init(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);
	static void _pot_dump_deinit(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 循环测试任务输出
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 常用的周期测试函数在这个里面运行
	 */
	static void pot_dump(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{

		if (f_thisTwTaskmd_ptr == ANOS_NULL ||
			f_thisTwTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: pot_dump Invalid Error!\n\r");
		}
		anos_usvcd_t *thisPotSvc_ptr = (anos_usvcd_t *)f_usrPara_ptr;
		anos_tw_taskd_t *tmpTwTaskd_ptr = f_thisTwTaskmd_ptr->m_twTaskd_ptr;

		anos_err_t r;
		fg_potDumpRunTimes++;
		LOCAL_PRINTF("DBG: ANOS Running...!\n\r");
		LOCAL_PRINTF("DBG: Pot Dump run times = %d!\n\r", fg_potDumpRunTimes);
		LOCAL_PRINTF("DBG: Cur GTime = %d [s]!\n\r", (uint32_t)anos_get_gtime_s());
		LOCAL_PRINTF("DBG: This TwTask Name : %s!\n\r", tmpTwTaskd_ptr->m_tName);

		// l0: 系统监视器
		// r = System_Monitor_Dump();
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: System_Monitor_Dump in main Error!\n\r");
		// }

		// l0: 定时任务调度

		// l0: 其他周期测试

		//* 上电初始化 PKTD 包申请释放测试
		// ANOS_Pkt_Process_Test();

		//* 中断后 上电初始化测试函数 (弃用)
		// r = XBSP_SGDMA_Init_Test(XBSP_SGDMA_INIT_TEST_TX_ALLOC_MEM);
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: SGDMA PWRTest Error!\n\r");
		// }

		//* CAT Test
		// anos_pktd_t * tmpPkt_ptr = ANOS_NULL;
		// tmpPkt_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_80211mac,1024);
		// r = ANOS_Pktd_Tx_Wait_ProcL_Add(tmpPkt_ptr);
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: ANOS_Pktd_Tx_Wait_ProcL_Add failed!\n\r");
		// 	return ANOS_ERROR;
		// }
		// ANOS_CAT_LMAC_Trans();

		// r = ANOS_MAC_Test();
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: ANOS_MAC_Test failed!\n\r");
		// 	return ANOS_ERROR;
		// }

		//* HASH表内存申请测试
		// anos_hash_table_t *testHashTable_ptr;
		// testHashTable_ptr = anos_hash_table_create(1024, ANOS_NULL, ANOS_NULL, ANOS_NULL, ANOS_NULL);
		// anos_hash_table_destroy(testHashTable_ptr);

		//* 安全内存测试
		// r = ANOS_SMM_Test(); //! 报错Err是正常现象
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: ANOS_SMM_Test Error!\n\r");
		// }
		// ANOS_SMM_Info();

		//* 互斥锁测试
		// ANOS_Mutex_Test(); //! 报错Err是正常现象

		//* ETH 接收包数
		LOCAL_PRINTF("ETH0: Rx It Times = %d\n\r", (uint32_t)g_eth0_emac_devd.m_emacpsRxCallbackNum);
		LOCAL_PRINTF("ETH0: Tx It Times = %d\n\r", (uint32_t)g_eth0_emac_devd.m_emacpsTxCallbackNum);
		LOCAL_PRINTF("ETH1: Rx It Times = %d\n\r", (uint32_t)g_eth1_emac_devd.m_emacpsRxCallbackNum);
		LOCAL_PRINTF("ETH1: Tx It Times = %d\n\r", (uint32_t)g_eth1_emac_devd.m_emacpsTxCallbackNum);

		// #if (ANOS_DEVICE_ETH0_ENABLE)
		// 		xbsp_mv88e1512_wait_real_link_up(g_eth0_emac_devd.m_phyCtrld_ptr, 200);
		// #endif
		// #if (ANOS_DEVICE_ETH1_ENABLE)
		// 		xbsp_mv88e1512_wait_real_link_up(g_eth1_emac_devd.m_phyCtrld_ptr, 200);
		// #endif

		//* 服务内开关其他服务测试
		// if (g_svc_msgTest0_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
		// {
		// 	if (MSG_TEST_0_Svc_Usr_Deinit() != ANOS_EOK)
		// 	{
		// 		LOCAL_PRINTF("ERR: %s Switch OFF Error\n\r", g_svc_msgTest0_ptr->m_uSvcName);
		// 	}
		// }

		// if (g_svc_msgTest0_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_stopped)
		// {
		// 	if (MSG_TEST_0_Svc_Usr_Init() != ANOS_EOK)
		// 	{
		// 		LOCAL_PRINTF("ERR: %s Switch ON Error\n\r", g_svc_msgTest0_ptr->m_uSvcName);
		// 	}
		// }

		//* 查看MSG缓冲区剩余
		anos_msg_stats_dump();

		//* ETH0 发包测试
		uint8_t tmpDestAddr[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

#if (ANOS_DEVICE_ETH0_ENABLE)
		anos_pktd_t *tmpPktd0_ptr;
		uint32_t ix = 0;
		uint16_t type = ETHTYPE_IPV6;
		tmpPktd0_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, 100);
		tmpPktd0_ptr->m_appload_start_ptr = tmpPktd0_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr + 1;
		*(tmpPktd0_ptr->m_appload_start_ptr) = 0x66;
		for (ix = 0; ix < 100; ix++)
		{
			*(tmpPktd0_ptr->m_appload_start_ptr + ix) = ix;
		}
		tmpPktd0_ptr->m_appload_end_ptr = tmpPktd0_ptr->m_payload_end_ptr;
		*(tmpPktd0_ptr->m_appload_end_ptr - 5) = 0x55;
		*(tmpPktd0_ptr->m_appload_end_ptr - 4) = 0x55;
		*(tmpPktd0_ptr->m_appload_end_ptr - 3) = 0x55;
		*(tmpPktd0_ptr->m_appload_end_ptr - 80) = 0x55;
		XBSP_EMACPS_0_Send(tmpPktd0_ptr, tmpDestAddr, anos_htons(type));
#endif

#if (ANOS_DEVICE_ETH1_ENABLE)
		anos_pktd_t *tmpPktd1_ptr;
		tmpPktd1_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, 100);
		tmpPktd1_ptr->m_appload_end_ptr = tmpPktd1_ptr->m_payload_end_ptr;
		XBSP_EMACPS_1_Send(tmpPktd1_ptr, tmpDestAddr, anos_htons(type));
#endif

		//* 测试AES加密
		aes_test_encrypted();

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
	static void _pot_dump_init(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTwTaskmd_ptr == ANOS_NULL ||
			f_thisTwTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _pot_dump_init Invalid Error!\n\r");
		}
		anos_tw_taskd_t *tmpTwTaskd_ptr = f_thisTwTaskmd_ptr->m_twTaskd_ptr;
		anos_usvcd_t *thisSvc_ptr = f_usrPara_ptr;

		_critical_sec_start();
		LOCAL_PRINTF("DBG: _pot_dump_init!\n\r");
		LOCAL_PRINTF("DBG: taskname: %s!\n\r", tmpTwTaskd_ptr->m_tName);
		LOCAL_PRINTF("DBG: svcname: %s!\n\r", thisSvc_ptr->m_uSvcName);
		_critical_sec_end();
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static void _pot_dump_deinit(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		if (f_thisTwTaskmd_ptr == ANOS_NULL ||
			f_thisTwTaskmd_ptr->m_twTaskd_ptr == ANOS_NULL ||
			f_usrPara_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: _pot_dump_deinit Invalid Error!\n\r");
		}
		anos_tw_taskd_t *tmpTwTaskd_ptr = f_thisTwTaskmd_ptr->m_twTaskd_ptr;
		anos_usvcd_t *thisSvc_ptr = f_usrPara_ptr;

		_critical_sec_start();
		LOCAL_PRINTF("DBG: _pot_dump_init!\n\r");
		LOCAL_PRINTF("DBG: taskname: %s!\n\r", tmpTwTaskd_ptr->m_tName);
		LOCAL_PRINTF("DBG: svcname: %s!\n\r", thisSvc_ptr->m_uSvcName);
		_critical_sec_end();
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	anos_err_t Pot_Dump_Init(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		fg_potDumpTwTaskmd_ptr = ANOS_USvc_Tw_Task_Reg(thisSvc_ptr,
													   "svcTwTask-pot_dump",
													   pot_dump,
													   thisSvc_ptr,
													   10,
													   anos_time_tw_set_abs_ms(3000),
													   _pot_dump_init,
													   thisSvc_ptr,
													   _pot_dump_deinit,
													   thisSvc_ptr);
		if (fg_potDumpTwTaskmd_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		// 调用微服务版本时间轮任务添加
		r = ANOS_USvc_Tw_Task_Add(thisSvc_ptr, fg_potDumpTwTaskmd_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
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
	anos_err_t Pot_Dump_Deinit(anos_usvcd_t *thisSvc_ptr)
	{
		anos_err_t r = ANOS_EOK;
		r = ANOS_USvc_Tw_Task_Del(thisSvc_ptr, fg_potDumpTwTaskmd_ptr);
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++