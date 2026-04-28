//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-12 21:49:30
 * File Name: xbsp_fclk.c
 * Module Name: xbsp_fclk.c
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-12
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
#include "xbsp_fclk.h"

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
				Related referential function body
	\*-------------------------------------------------------*/

	/**
	 * @brief XBSP_FCLKx_Reset Fabric Clk 复位(n复位)
	 * @param f_rst_num 复位FCLK选择
	 *        有效参数:
	 *        - \b FRST_NUM_0
	 *        - \b FRST_NUM_1
	 *        - \b FRST_NUM_2
	 *        - \b FRST_NUM_3
	 *        - \b Other (复位所有FCLK RST)
	 * @param f_rstUs 复位FCLK时间(us)
	 * @return None
	 * @note 注意复位时间不要u32越界
	 */
	void XBSP_FCLKx_Reset(uint8_t f_rst_num, uint32_t f_rstUs)
	{
		uint32_t fpga_rst_ctrl_tmp = 0;
		uint32_t rst_mask = 0;
		volatile uint32_t rstTime = 0;
		volatile uint32_t waitTime = 0;

		LOCAL_PRINTF("WAR: FCLK0_Reseting...\n\r");
		rstTime = FRST_TIME_US_UNIT * f_rstUs;
		waitTime = FRST_TIME_US_UNIT * f_rstUs;


		switch (f_rst_num)
		{
		case FRST_NUM_0:
			rst_mask = XBSP_FCLK0_RST_MASK;
			break;
		case FRST_NUM_1:
			rst_mask = XBSP_FCLK1_RST_MASK;
			break;
		case FRST_NUM_2:
			rst_mask = XBSP_FCLK2_RST_MASK;
			break;
		case FRST_NUM_3:
			rst_mask = XBSP_FCLK3_RST_MASK;
			break;

		default:
			rst_mask = XBSP_FCLKALL_RST_MASK;
			break;
		}

		Xil_Out32(XSLCR_UNLOCK_ADDR, XSLCR_UNLOCK_CODE);
		Xil_Out32(XSLCR_FPGA_RST_CTRL_ADDR, rst_mask);

		fpga_rst_ctrl_tmp = Xil_In32(XSLCR_FPGA_RST_CTRL_ADDR);
		while (rstTime > 0)
		{
			rstTime--;
		}
		Xil_Out32(XSLCR_FPGA_RST_CTRL_ADDR, (fpga_rst_ctrl_tmp & (~XBSP_FCLK0_RST_MASK)));
		Xil_Out32(XSLCR_LOCK_ADDR, XSLCR_LOCK_CODE);
		while (waitTime > 0)
		{
			waitTime--;
		}

		LOCAL_PRINTF("WAR: FCLK0_ResetOK !!!\n\r");
	}

#ifdef __cplusplus
}
#endif // Compatible C++
