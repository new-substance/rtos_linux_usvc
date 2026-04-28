/*---------------------------*\
			Include
\*---------------------------*/
#include "xbsp_creg.h"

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

#define XBSP_CREG_MEMTEST_VAL 0x12345678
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
	 * @brief XBSP_Creg_Init
	 * @param none
	 * @return anos_err_t
	 * @note 初始化AXI配置寄存器
	 */
	anos_err_t XBSP_Creg_Init(void)
	{
		uint16_t ix;
		uint32_t tmpRVal;

#if (ANOS_CREG_INIT_TEST_ENABLE == 1)
		//* SCIM_HA_SCH
		for (ix = 0; ix < XBSP_CREG_SCIM_HA_SCH_REG_MUXNUN; ix++)
		{
			Xil_Out32(((uint32_t *)(XBSP_CREG_SCIM_HA_SCH_BASEADDR + ix * 4)), (XBSP_CREG_MEMTEST_VAL + ix));
		}

		for (ix = 0; ix < XBSP_CREG_SCIM_HA_SCH_REG_MUXNUN; ix++)
		{
			tmpRVal = Xil_In32(((uint32_t *)(XBSP_CREG_SCIM_HA_SCH_BASEADDR + ix * 4)));
			if (tmpRVal != XBSP_CREG_MEMTEST_VAL + ix)
			{
				LOCAL_PRINTF("ERR: Error SCIM_HA_SCH Register , Offset = %08x, Val = %d\n\r", ix, tmpRVal);
				return ANOS_ERROR;
			}
		}
		//*SCIM_RAT_LMAC
		for (ix = 0; ix < XBSP_CREG_SCIM_RAT_LMAC_REG_MUXNUN; ix++)
		{
			Xil_Out32(((uint32_t *)(XBSP_CREG_SCIM_RAT_LMAC_BASEADDR + ix * 4)), (XBSP_CREG_MEMTEST_VAL + ix));
		}

		for (ix = 0; ix < XBSP_CREG_SCIM_RAT_LMAC_REG_MUXNUN; ix++)
		{
			tmpRVal = Xil_In32(((uint32_t *)(XBSP_CREG_SCIM_RAT_LMAC_BASEADDR + ix * 4)));
			if (tmpRVal != XBSP_CREG_MEMTEST_VAL + ix)
			{
				LOCAL_PRINTF("ERR: Error SCIM_RAT_LMAC Register , Offset = %08x, Val = %d\n\r", ix, tmpRVal);
				return ANOS_ERROR;
			}
		}
		//*SCIM_RAT_PHY
		for (ix = 0; ix < XBSP_CREG_SCIM_RAT_PHY_REG_MUXNUN; ix++)
		{
			Xil_Out32(((uint32_t *)(XBSP_CREG_SCIM_RAT_PHY_BASEADDR + ix * 4)), (XBSP_CREG_MEMTEST_VAL + ix));
		}

		for (ix = 0; ix < XBSP_CREG_SCIM_RAT_PHY_REG_MUXNUN; ix++)
		{
			tmpRVal = Xil_In32(((uint32_t *)(XBSP_CREG_SCIM_RAT_PHY_BASEADDR + ix * 4)));
			if (tmpRVal != XBSP_CREG_MEMTEST_VAL + ix)
			{
				LOCAL_PRINTF("ERR: Error SCIM_RAT_PHY Register , Offset = %08x, Val = %d\n\r", ix, tmpRVal);
				return ANOS_ERROR;
			}
		}
		//*SCIM_CAT_LMAC
		for (ix = 0; ix < XBSP_CREG_SCIM_CAT_LMAC_REG_MUXNUN; ix++)
		{
			Xil_Out32(((uint32_t *)(XBSP_CREG_SCIM_CAT_LMAC_BASEADDR + ix * 4)), (XBSP_CREG_MEMTEST_VAL + ix));
		}

		for (ix = 0; ix < XBSP_CREG_SCIM_CAT_LMAC_REG_MUXNUN; ix++)
		{
			tmpRVal = Xil_In32(((uint32_t *)(XBSP_CREG_SCIM_CAT_LMAC_BASEADDR + ix * 4)));
			if (tmpRVal != XBSP_CREG_MEMTEST_VAL + ix)
			{
				LOCAL_PRINTF("ERR: Error SCIM_CAT_LMAC Register , Offset = %08x, Val = %d\n\r", ix, tmpRVal);
				return ANOS_ERROR;
			}
		}
		//*SCIM_CAT_PHY
		for (ix = 0; ix < XBSP_CREG_SCIM_CAT_PHY_REG_MUXNUN; ix++)
		{
			Xil_Out32(((uint32_t *)(XBSP_CREG_SCIM_CAT_PHY_BASEADDR + ix * 4)), (XBSP_CREG_MEMTEST_VAL + ix));
		}

		for (ix = 0; ix < XBSP_CREG_SCIM_CAT_PHY_REG_MUXNUN; ix++)
		{
			tmpRVal = Xil_In32(((uint32_t *)(XBSP_CREG_SCIM_CAT_PHY_BASEADDR + ix * 4)));
			if (tmpRVal != XBSP_CREG_MEMTEST_VAL + ix)
			{
				LOCAL_PRINTF("ERR: Error SCIM_CAT_PHY Register , Offset = %08x, Val = %d\n\r", ix, tmpRVal);
				return ANOS_ERROR;
			}
		}
#else
	LOCAL_PRINTF("WAR: XBSP_Creg_Init : INIT TEST DISABLE!\n\r");
#endif
		return ANOS_EOK;
	}



#ifdef __cplusplus
}
#endif // Compatible C++
