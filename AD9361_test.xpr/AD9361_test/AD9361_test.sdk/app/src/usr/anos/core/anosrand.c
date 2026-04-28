//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-15 15:57:52
 * File Name: anosrand.c
 * Module Name: anos random
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-15
 * ------------------
 * Description:
 * 随机数相关
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anosrand.h"
#include "anostime.h"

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

	unsigned long _anos_rand_seed = 1;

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
	 * @brief 随机数发生器
	 */
	unsigned int anos_rand(void)
	{
		_anos_rand_seed = _anos_rand_seed * 1103515245 + 12345;
		return ((unsigned int)(_anos_rand_seed >> 16) & _ANOS_RAND_MAX);
	}

	/**
	 * @brief 根据 GTime us时间种子来生成 f_range 范围内的伪随机数
	 * @param f_range 随机数范围 < _ANOS_RAND_MAX (0x7fff)
	 * @return unsigned int
	 */
	unsigned int anos_rand_seed_gtime(unsigned int f_range)
	{
		anos_srand(anos_get_gtime_us());
		return (anos_rand() % f_range);
	}

	/**
	 * @brief 根据 mac 地址种子来生成 f_range 范围内的伪随机数
	 * @param f_range 随机数范围 < _ANOS_RAND_MAX (0x7fff)
	 * @return unsigned int
	 */
	unsigned int anos_rand_seed_macaddr(uint8_t f_macAddr[ANOS_HIGH_MAC_ADDR_MAXLEN], unsigned int f_range)
	{
		uint64_t seed = 1;
		uint8_t ix = 0;
		for (ix = 0; ix < ANOS_HIGH_MAC_ADDR_MAXLEN; ix++)
		{
			seed *= f_macAddr[ix];
		}
		anos_srand(seed);
		return (anos_rand() % f_range);
	}

	/**
	 * @brief 生成指定长度的随机字节序列
	 * @param fr_buf 指向存储随机字节的缓冲区指针,调用者需确保缓冲区已分配足够空间
	 * @param len 需要生成的随机字节数,单位为字节
	 * @return uint8_t * fr_buf
	 */
	void anos_rand_bytes(uint8_t *fr_buf, uint32_t f_len)
	{
		uint32_t i;
		for (i = 0; i < f_len; i++)
		{
			fr_buf[i] = (uint8_t)anos_rand_seed_gtime(256);
		}
	}

#ifdef __cplusplus
}
#endif // Compatible C++