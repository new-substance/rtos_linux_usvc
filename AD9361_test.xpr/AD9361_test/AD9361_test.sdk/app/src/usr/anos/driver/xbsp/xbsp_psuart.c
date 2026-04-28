//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-28 21:13:42
 * File Name: xbsp_psuart.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-28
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
#include "xbsp_psuart.h"
#include "xbsp_scugic.h"
#include "xuartps.h"
#include "xparameters.h"

#include "elshell.h"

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

	XUartPs g_uart1;

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	volatile uint32_t fg_psuart_totalTxCnt = 0;
	volatile uint32_t fg_psuart_totalErrorTimes = 0;
	volatile uint32_t fg_psuart_totalRxCnt = 0;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void xbsp_pausrt_1_callback(void *CallBackRef, u32 f_itEvent, u32 f_eventDataCnt);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief ps Uart 1 中断回调
	 * @param CallBackRef 包含驱动程序的回调引用,在本例中是 XUartPs 驱动程序的实例指针.
	 * @param f_itEvent 表示发生的具体事件类型.
	 * @param f_eventDataCnt 表示发送或接收事件的已发送或接收的字节数
	 * @return None
	 * @note 此函数是处理设备数据事件的中断处理程序.由于在中断上下文中调用,处理量应尽量减少.
	 *
	 */
	static void xbsp_pausrt_1_callback(void *CallBackRef, u32 f_itEvent, u32 f_eventDataCnt)
	{
		el_err_t r = e_el_eok;
		char rxChar = 0;
		XUartPs *thisUartInst_ptr = (XUartPs *)CallBackRef;

		//* 所有数据已发送
		if (f_itEvent == XUARTPS_EVENT_SENT_DATA)
		{
			fg_psuart_totalTxCnt = f_eventDataCnt;
		}

		//* 所有数据已接收
		if (f_itEvent == XUARTPS_EVENT_RECV_DATA)
		{
			fg_psuart_totalRxCnt = f_eventDataCnt;

			// EL Shell 接收
			while (XUartPs_IsReceiveData(thisUartInst_ptr->Config.BaseAddress))
			{
				rxChar = XUartPs_ReadReg(thisUartInst_ptr->Config.BaseAddress,
										 XUARTPS_FIFO_OFFSET);
				r = ELShell_Recv_Enq(rxChar);
			}
		}

		//* 数据已接收,但未达到预期字节数(超时)
		if (f_itEvent == XUARTPS_EVENT_RECV_TOUT)
		{
			fg_psuart_totalRxCnt = f_eventDataCnt;
		}

		//* 数据接收时发生错误,保留数据但需确定发生了何种错误
		if (f_itEvent == XUARTPS_EVENT_RECV_ERROR)
		{
			fg_psuart_totalRxCnt = f_eventDataCnt;
			fg_psuart_totalErrorTimes++;
		}

		/*
		 * 数据接收时发生奇偶校验 帧错误或中断错误,保留数据但需确定发生了何种错误.
		 * 特定于 Zynq Ultrascale+ MP.
		 */
		if (f_itEvent == XUARTPS_EVENT_PARE_FRAME_BRKE)
		{
			fg_psuart_totalRxCnt = f_eventDataCnt;
			fg_psuart_totalErrorTimes++;
		}

		/*
		 * 数据接收时发生溢出错误,保留数据但需确定发生了何种错误.
		 * 特定于 Zynq Ultrascale+ MP.
		 */
		if (f_itEvent == XUARTPS_EVENT_RECV_ORERR)
		{
			fg_psuart_totalRxCnt = f_eventDataCnt;
			fg_psuart_totalErrorTimes++;
		}
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化 PS UART1 硬件并配置中断和操作模式
	 * @param f_uartMode 串口操作模式
	 *        有效参数:
	 *        - \b XUARTPS_OPER_MODE_NORMAL: 正常模式(常用)
	 *        - \b XUARTPS_OPER_MODE_AUTO_ECHO: 自动回显模式
	 *        - \b XUARTPS_OPER_MODE_LOCAL_LOOP: 本地回环模式(测试用)
	 *        - \b XUARTPS_OPER_MODE_REMOTE_LOOP: 远程回环模式
	 * @return anos_err_t 初始化结果
	 *         - \b ANOS_OK: 初始化成功
	 *         - \b ANOS_ERROR: 初始化失败(配置查找失败 硬件初始化失败 自检失败或中断设置失败)
	 * @note
	 *       - 依赖 Xilinx UART PS 驱动(XUartPs)和 SCU GIC 驱动(XScuGic)
	 *       - 适用于 Zynq 或 Zynq Ultrascale+ MP 平台
	 *       - 调用前需确保 g_scugic 已初始化
	 *       - 中断回调函数 xbsp_pausrt_1_callback 需正确实现
	 *       - 接收超时设置为 32 个字符时间(8 × 4),可根据应用调整
	 *       - 回环模式仅用于测试,生产环境中建议使用正常模式
	 * 		 - 在 Xilinx 平台, 此函数常常包含"等待之前串口数据发送完毕"部分,防止前级初始化输出被截断
	 */
	anos_err_t XBSP_PSUart_Init(uint32_t f_uartMode)
	{

		int Status;
		uint32_t psuart1_it_mask = 0;
		XUartPs_Config *Config;

		//* 等待之前串口数据发送完毕
		// 由于是重新初始化串口因此要保证之前数据发送完毕
		u32 ChanStatRegister = 0;
		u32 ChanTmpSRegister = 0;
		u32 ActiveResult = 0;
		u32 EmptyResult = 0;
		ChanTmpSRegister = ANOS_TRUE;
		while (ChanTmpSRegister == ANOS_TRUE)
		{
			ChanStatRegister = XUartPs_ReadReg(XPAR_PS7_UART_1_BASEADDR, XUARTPS_SR_OFFSET);
			ActiveResult = ChanStatRegister & ((u32)XUARTPS_SR_TACTIVE);
			EmptyResult = ChanStatRegister & ((u32)XUARTPS_SR_TXEMPTY);
			ChanTmpSRegister = (((u32)XUARTPS_SR_TACTIVE) == ActiveResult) ||
							   (((u32)XUARTPS_SR_TXEMPTY) != EmptyResult);
		}

		//* 配置
		Config = XUartPs_LookupConfig(XBSP_PSUART1_DEV_ID);
		if (NULL == Config)
		{
			return ANOS_ERROR;
		}

		Status = XUartPs_CfgInitialize(&g_uart1, Config, Config->BaseAddress);
		if (Status != XST_SUCCESS)
		{
			return ANOS_ERROR;
		}

		//* 自检
		Status = XUartPs_SelfTest(&g_uart1);
		if (Status != XST_SUCCESS)
		{
			return ANOS_ERROR;
		}

		//* 设置中断(SCUGIC)
		Status = XBSP_SCUGIC_Connect_Route_SPI(&g_scugic,
											   XBSP_PSUART1_INTR_ID,
											   (Xil_ExceptionHandler)XUartPs_InterruptHandler,
											   (void *)&g_uart1);
		if (Status != XST_SUCCESS)
		{
			return ANOS_ERROR;
		}

		//* 设置中断类型和回调
		XUartPs_SetHandler(&g_uart1, (XUartPs_Handler)xbsp_pausrt_1_callback, &g_uart1);
		psuart1_it_mask = XUARTPS_IXR_TOUT | XUARTPS_IXR_PARITY | XUARTPS_IXR_FRAMING |
						  XUARTPS_IXR_OVER | XUARTPS_IXR_TXEMPTY | XUARTPS_IXR_RXFULL |
						  XUARTPS_IXR_RXOVR;
		// 适配ZU系列
		if (g_uart1.Platform == XPLAT_ZYNQ_ULTRA_MP)
		{
			psuart1_it_mask |= XUARTPS_IXR_RBRK;
		}

		XUartPs_SetInterruptMask(&g_uart1, psuart1_it_mask);

		//* 设置模式(回环模式仅供测试)
		XUartPs_SetOperMode(&g_uart1, f_uartMode);

		//* 设置合适超时时间防止缓冲区滞留或错误触发
		// 设置 8,意味着超时时间 = 8 × 4 = 32 个字符时间(character times)
		XUartPs_SetRecvTimeout(&g_uart1, 8);

		//* 开启中断
		XScuGic_Enable(&g_scugic, XBSP_PSUART1_INTR_ID);

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
