//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-15 16:49:14
 * File Name: anos.c
 * Module Name: ANOS API
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-15
 * ------------------
 * Description:
 * 主要为 ANSO 系统设置与初始化
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anos.h"
#include "anosdef.h"
#include "xbsp_fclk.h"
#include "xbsp_aux.h"
#include "xbsp_scugic.h"
#include "xbsp_psuart.h"
#include "xbsp_sgdma.h"
#include "xbsp_scutimer.h"
#include "xbsp_mv88e1512.h"
#include "elshell.h"
#include "anossmm.h"
#include "anosmp.h"
#include "anostime.h"
#include "anostime_ex.h"
#include "anosrand.h"
#include "anoscore.h"
#include "anoslist.h"
#include "anoshash.h"
#include "anosqueue.h"
#include "anostask.h"
#include "anostw.h"
#include "anostwtim.h"
#include "anossta.h"
#include "anosnetdef.h"
#include "anosnet_transceiver.h"
#include "anosshell.h"
// #include "ad9361_cfg_init.h"
#include "hasch_usr.h"
#include "csma_lmac.h"

// Test
#include "anosmsg_test.h"
#include "el_test.h"
#include "anos_ibss_test.h"
#include "anos_haudp_test.h"

// Svc
#include "e0_trx_svc.h"
#include "e0_nic_svc.h"
#include "ha_trx_svc.h"
#include "ha_nic_svc.h"
#include "nstack_svc.h"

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

	anos_twtim_t *fg_anos_dbg_timer_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void anos_dbg_timer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	static void anos_dbg_timer_callback(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		LOCAL_PRINTF("DBG: ANOS Running[%d][T: %d ms]!\n\r",
					 anos_rand_seed_gtime(100),
					 (uint32_t)anos_get_gtime_ms());

		// uint8_t tmpDestAddr[] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
		// anos_pktd_t *tmpPktd0_ptr;
		// uint32_t ix = 0;
		// uint16_t type = ETHTYPE_IPV6;
		// anos_err_t r;

		// //* 发送ETH0测试包测试实时性
		// tmpPktd0_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, 80);
		// tmpPktd0_ptr->m_appload_start_ptr = tmpPktd0_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr + 1;
		// for (ix = 0; ix < 80; ix++)
		// {
		// 	*(tmpPktd0_ptr->m_appload_start_ptr + ix) = ix;
		// }
		// tmpPktd0_ptr->m_appload_end_ptr = tmpPktd0_ptr->m_payload_end_ptr;
		// r = XBSP_EMACPS_0_Send(tmpPktd0_ptr, tmpDestAddr, anos_htons(type));
		// if (r != ANOS_EOK)
		// {
		// 	ANOS_Pktd_Free_ItMask(tmpPktd0_ptr);
		// 	return;
		// }
		// tmpPktd0_ptr = ANOS_NULL;

		// //* 测试ETH0 网卡发包
		// tmpPktd0_ptr = ANOS_Pktd_Alloc_ItMask(e_pktd_alloc_8023mac, 123);
		// tmpPktd0_ptr->m_appload_start_ptr = tmpPktd0_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr + 1;
		// for (ix = 0; ix < 123; ix++)
		// {
		// 	*(tmpPktd0_ptr->m_appload_start_ptr + ix) = ~ix;
		// }
		// tmpPktd0_ptr->m_appload_end_ptr = tmpPktd0_ptr->m_payload_end_ptr;
		// anos_usvcd_t *e0NicSvc_ptr = E0_NIC_Svc_Get_Usvcd();
		// if (e0NicSvc_ptr == ANOS_NULL || ANOS_USvc_Is_Svc_Active(ANOS_USVC_E0_NIC_ID) == ANOS_FALSE)
		// {
		// 	// 服务还没起来就不要发
		// 	ANOS_Pktd_Free_ItMask(tmpPktd0_ptr);
		// 	return;
		// }
		// e0NicSvc_ptr->mu_uSvcPrv.m_nic.m_doTx(tmpPktd0_ptr, tmpDestAddr, anos_htons(type));

		return;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ANOS_System_Init
	 * @return anos_err_t
	 * @note ANOS系统初始化 大致分为PS和PL两部分,本函数
	 * 		中//!初始化顺序相当重要,调整顺序前务必三思
	 */
	anos_err_t ANOS_System_Init(void)
	{
		anos_err_t r = 0;

		if (__XCC_SUPPORT_OFFSETOF == 0)
		{
			LOCAL_PRINTF("CWR: Your Complimer Not Support offsetof(), Watch Out Your Structs!\n\r");
		}

		LOCAL_PRINTF("***************************************\n\r");
		LOCAL_PRINTF("AdHoc - Network Operation System Start!\n\r");
		LOCAL_PRINTF("***************************************\n\r");

		//* Plantform -It & Mem Init
		Xil_ExceptionInit();

		LOCAL_PRINTF("=======================================\n\r");
		LOCAL_PRINTF("            ANOS Step0 Init            \n\r");
		LOCAL_PRINTF(".                                     .\n\r");

		r = XBSP_SCUGIC_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Scugic Init Err!\n\r");
			return (ANOS_ERROR);
		}

		r = ANOS_Memory_Pool_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS Memory Pool Init Err!\n\r");
			return (ANOS_ERROR);
		}

		r = ANOS_Pktd_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS Netpktd Init Err!,error code  = %d\n\r", r);
			return (ANOS_ERROR);
		}

		//* Usr XBSP -PL Init

		LOCAL_PRINTF("=======================================\n\r");
		LOCAL_PRINTF("            ANOS Step1 Init            \n\r");
		LOCAL_PRINTF(".                                     .\n\r");

		// PL全局复位
		// XBSP_FCLKx_Reset(XBSP_FCLKALL_RST_MASK, 3000); // PL相关系统复位(包含9361PL部分)

		//! AD9361(With CLK) Init
		//! [在初始化PL前首先初始化AAIO(FCLK0时钟域), 其次要为整个PL基带提供处理时钟,因此第一步要初始化AD9361]
		//		spi_init(XPAR_PS7_SPI_0_DEVICE_ID, 1, 0);
		// 该函数中9361软复位有问题,少调用一次,需要初始化两次
		//		AD9361_Init_CFG();
		//		r = XBSP_Aux_Set_AD9361_Cfg_Done(ANOS_TRUE); // 拉起9361配置完成管脚(此函数无用因为PL并未断言此信号)
		//		anos_time_cpu_wait((anos_tick_t)100000000);	 // 等待PL其他模块上电稳定
		//		while (XBSP_Aux_Get_PL_Reset_Good() != ANOS_TRUE)
		//		{
		//			// 一般来说9361初始化函数执行完后的等待时间完全够锁相环好锁定,因此此函数大概率不被执行
		//			LOCAL_PRINTF("CWR: Wait PL PLL Locked!\n\r");
		//		}

		r = XBSP_SGDMA_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: SGDMA Init Err!\n\r");
			return (ANOS_ERROR);
		}

		r = XBSP_Creg_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: CREG Init Err!\n\r");
			return (ANOS_ERROR);
		}

		r = HASCH_Init(ANOS_DEVICE_ID);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: HASCH Init Err!\n\r");
			return (ANOS_ERROR);
		}

		//* Usr XBSP -PS Init
		LOCAL_PRINTF("_______________________________________\n\r");
		LOCAL_PRINTF("            ANOS Step2 Init            \n\r");
		LOCAL_PRINTF(".                                     .\n\r");

		r = XBSP_ScuTimer_Init(ANOS_KTIM_LOAD_VAL_DEFAULT,
							   ANOS_KTIM_LOAD_UNIT_DEFAULT);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ScuTimer Init Err!\n\r");
			return (ANOS_ERROR);
		}

		r = ANOS_Task_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Task Init Err!\n\r");
			return (ANOS_ERROR);
		}

		r = ANOS_Tw_Task_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Tw Task Init Err!\n\r");
			return (ANOS_ERROR);
		}

		// 软件计时器初始化
		r = ANOS_Twtim_Init(ANOS_TWTIM_DRIVER_PERIOD_DEFAULT);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS Twtim Init Err!\n\r");
			return (ANOS_ERROR);
		}

		// * ANOS SVC Core Init

		// ANOS Task Info池子初始化
		r = ANOS_Tminfo_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Tminfo Init Init Err!\n\r");
			return (ANOS_ERROR);
		}

		r = ANOS_USvc_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: USvc Init Err!\n\r");
			return (ANOS_ERROR);
		}

		// * PS MAC & PHY Init

		r = XBSP_EMACPS_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: EMACPS Init Err!\n\r");
			return (ANOS_ERROR);
		}

		// 站点信息初始化
		r = ANOS_STAD_Init();
		if (r != ANOS_EOK)
		{
			LOG_PRINTF("ANOS STAD Init failed\n");
			return;
		}

		// 网络设备初始化
		r = ANOS_Netdev_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS Netdev Init Err!\n\r");
			return (ANOS_ERROR);
		}
#if 0
		//* Uart(reinit) & Shell
		r = XBSP_PSUart_Init(XUARTPS_OPER_MODE_NORMAL);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: XBSP PSUart Init Error!\n\r");
			return (ANOS_ERROR);
		}

		EL_Run_All_Test(); //! 此测试报错ERR是正常现象,只要全部测试PASS即可
		r = ELShell_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ELShell Init Error!\n\r");
			return (ANOS_ERROR);
		}

		//* ANOS Shell 命令初始化
		r = ANOS_Shell_CMD_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS Shell CMD Init Error!\n\r");
			return (ANOS_ERROR);
		}
#endif
		//* CAT & RAT 硬件初始化

		r = anos_ha_lmac_hw_init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: anos ha lmac hw init failed!\n\r");
			return ANOS_ERROR;
		}
		ANOS_HA_Ps_Is_Not_Ready();

		//* CAT Low MAC 软件初始化
		r = ANOS_CAT_LMAC_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Low MAC Init Error!\n\r");
			return (ANOS_ERROR);
		}

		// * NET & TRANS Init

		// * BP Init

		//* ---------------------- Sys Svc Init ----------------------

		LOCAL_PRINTF("_______________________________________\n\r");
		LOCAL_PRINTF("            ANOS Step3 Init            \n\r");
		LOCAL_PRINTF(".                                     .\n\r");

		// HASCH_Init_Test(); //! 测试时如果想要 HASCH 能够允许发送 则要调用此函数

		r = ANOS_IBSS_Test();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_IBSS_Test failed!\n\r");
			return ANOS_ERROR;
		}

		// 上电测试服务初始化
		// r = Pot_Svc_Init();
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: Pot Svc Init Err!\n\r");
		// 	return (ANOS_ERROR);
		// }

		// // 消息测试服务初始化
		// r = ANOS_Msg_Test_Init(); // 初始化消息测试服务,顺便测试服务内启动服务
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: Msg Test Init Error\n\r");
		// 	return ANOS_ERROR;
		// }

		// r = Test_Svc_Init();
		// if (r != ANOS_EOK)
		// {
		// 	LOCAL_PRINTF("ERR: Test Svc Init Error\n\r");
		// 	return ANOS_ERROR;
		// }

		// l1 以太网0 收发器服务初始化
		r = E0_TRX_Svc_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: E0_TRX_Svc_Init Error\n\r");
			return ANOS_ERROR;
		}
		ANOS_USvc_Task_Dispatch_Till_Running(E0_TRX_Svc_Get_Usvcd());

		// l1 混合接入 收发器服务初始化
		r = Ha_Trx_Svc_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Ha_Trx_Svc_Init failed!\n\r");
			return ANOS_ERROR;
		}
		ANOS_USvc_Task_Dispatch_Till_Running(Ha_Trx_Svc_Get_Usvcd());

		// l1 以太网0 网卡服务初始化
		r = E0_NIC_Svc_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: E0_NIC_Svc_Init Error\n\r");
			return ANOS_ERROR;
		}
		ANOS_USvc_Task_Dispatch_Till_Running(E0_NIC_Svc_Get_Usvcd());

		// l1 混合接入 网卡服务初始化
		r = Ha_NIC_Svc_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: Ha_NIC_Svc_Init failed!\n\r");
			return ANOS_ERROR;
		}
		ANOS_USvc_Task_Dispatch_Till_Running(Ha_NIC_Svc_Get_Usvcd());

		r = HA_Mac_Svc_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: HA_Mac_Svc_Init failed!\n\r");
			return ANOS_ERROR;
		}
		ANOS_USvc_Task_Dispatch_Till_Running(HA_Mac_Svc_Get_Usvcd());

		// l1 网络协议栈 服务初始化
		r = NStack_Svc_Init();
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: NStack_Svc_Init Error\n\r");
			return ANOS_ERROR;
		}
		ANOS_USvc_Task_Dispatch_Till_Running(NStack_Svc_Get_Usvcd());

		//* Usr Svc Init
		Slot_Scheduler_Init();
		// HA_UDP_Timer_Init();
		// ANOS_UDP_v6_BINDED_TEST();
		ANOS_HA_Ps_Is_Ready();

		//* CPU 异常使能(带中断嵌套)
		Xil_ExceptionEnable();

		LOCAL_PRINTF(".                                     .\n\r");
		LOCAL_PRINTF("           ANOS_System_Init OK!        \n\r");
		LOCAL_PRINTF("=======================================\n\r");

		return (ANOS_EOK);
	}

	/**
	 * @brief 创建并初始化调试定时器
	 * @param 无 无输入参数
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 定时器创建和初始化成功
	 *         - ANOS_ERROR: 定时器创建或初始化失败(由底层 anos_twtim_alloc 或其他函数返回)
	 * @note 该函数用于创建并配置一个调试用途的定时器:
	 *       - 分配定时器资源并设置为 1000ms 周期的递增计数模式
	 *       - 配置为浮动类型,启用自动重载并绑定回调函数 anos_dbg_timer_callback
	 *       - 调用前需确保定时器资源可用且回调函数已定义
	 */
	anos_err_t ANOS_DBG_Timer_Creat(void)
	{
		fg_anos_dbg_timer_ptr = anos_twtim_alloc();
		anos_twtim_reg(fg_anos_dbg_timer_ptr,
					   anos_time_twtim_set_abs_ms(5000),
					   e_twtimCountMode_up,
					   e_twtim_ctype_float,
					   ANOS_NULL,
					   anos_dbg_timer_callback,
					   ANOS_NULL);
		anos_twtim_add(fg_anos_dbg_timer_ptr);
		anos_twtim_it_enable(fg_anos_dbg_timer_ptr);
		anos_twtim_autoreload_enable(fg_anos_dbg_timer_ptr);
		anos_twtim_start(fg_anos_dbg_timer_ptr);
	}

	/**
	 * @brief 销毁调试定时器
	 * @param 无 无输入参数
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 定时器成功销毁
	 *         - ANOS_ERROR: 定时器销毁失败(由底层 anos_twtim_stop 或 anos_twtim_del 返回)
	 * @note 该函数用于停止并释放调试定时器的资源:
	 *       - 停止定时器运行并从系统中移除
	 *       - 调用前需确保 fg_anos_dbg_timer_ptr 已正确初始化
	 */
	anos_err_t ANOS_DBG_Timer_Destroy(void)
	{
		anos_twtim_stop(fg_anos_dbg_timer_ptr);
		anos_twtim_del(fg_anos_dbg_timer_ptr);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
