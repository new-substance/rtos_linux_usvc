//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-07 12:23:38
 * File Name: anos_hmacdef.h
 * Module Name: anos high mac defination
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-07
 * ------------------
 * Description:
 * ANOS High MAC 定义
 * 包含 IEEE802.11 和 IEEE802.3
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOS_HMACDEF_H_PROTECT
#define __ANOS_HMACDEF_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anos_ha_lmacdef.h"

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
							Define
	\*-------------------------------------------------------*/

/**
 * @brief MAC地址长度
 */
#define ANOS_HIGH_MAC_ADDR_MAXLEN (ANOS_LOW_MAC_ADDR_MAXLEN)

/**
 * @brief 设置广播MAC地址
 */
#define anos_mac_set_broadcast_addr(f_addr_ptr) (memset((f_addr_ptr), 0xff, ANOS_HIGH_MAC_ADDR_MAXLEN))

/**
 * @brief 设置全0地址
 */
#define anos_mac_set_zero_addr(f_addr_ptr) (memset((f_addr_ptr), 0x00, ANOS_HIGH_MAC_ADDR_MAXLEN))

#define ANOS_HIGH_MAC_80211_MAC_HDR_LEN (ANOS_80211_MAC_HDR_LEN)
#define ANOS_HIGH_MAC_80211_MAC_MANAGE_HDR_LEN (ANOS_80211_MAC_MANAGE_HDR_LEN)
#define ANOS_HIGH_MAC_8023_MAC_HDR_LEN (24U)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	/**
	 * @brief 比较两个 MAC 地址是否相等.
	 * @param addr1_ptr 指向第一个 MAC 地址的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向 6 字节的 MAC 地址数组.
	 * @param addr2_ptr 指向第二个 MAC 地址的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向 6 字节的 MAC 地址数组.
	 * @return anos_bool_t 比较结果:
	 *         - \b ANOS_TRUE:两个 MAC 地址相等.
	 *         - \b ANOS_FALSE:MAC 地址不相等或输入参数无效.
	 * @note - 为确保速度不增加断言
	 *       - 使用前需确保输入地址有效(6 字节长度).
	 */
	ANOS_INLINE anos_bool_t anos_mac_addr_is_equal(const uint8_t *addr1_ptr, const uint8_t *addr2_ptr)
	{
		const uint16_t *a = (const uint16_t *)addr1_ptr;
		const uint16_t *b = (const uint16_t *)addr2_ptr;

		return ((((a[0] ^ b[0]) | (a[1] ^ b[1]) | (a[2] ^ b[2])) == 0) ? ANOS_TRUE
																	   : ANOS_FALSE);
	}

	/**
	 * @brief 检查 MAC 地址是否全为零.
	 * @param f_addr_ptr 指向 MAC 地址的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向 6 字节的 MAC 地址数组.
	 * @return anos_bool_t 检查结果:
	 *         - \b ANOS_TRUE:MAC 地址全为零(00:00:00:00:00:00).
	 *         - \b ANOS_FALSE:MAC 地址非全零或输入参数无效.
	 * @note - 为确保速度不增加断言
	 *       - 使用前需确保输入地址有效(6 字节长度).
	 */
	ANOS_INLINE anos_bool_t anos_mac_addr_is_zero(const uint8_t *f_addr_ptr)
	{
		return (((*(const uint16_t *)(f_addr_ptr + 0) |
				  *(const uint16_t *)(f_addr_ptr + 2) |
				  *(const uint16_t *)(f_addr_ptr + 4)) == 0)
					? ANOS_TRUE
					: ANOS_FALSE);
	}

	/**
	 * @brief 检查 MAC 地址是否为广播地址.
	 * @param f_addr_ptr 指向 MAC 地址的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向 6 字节的 MAC 地址数组.
	 * @return anos_bool_t 检查结果:
	 *         - \b ANOS_TRUE:MAC 地址为广播地址(ff:ff:ff:ff:ff:ff).
	 *         - \b ANOS_FALSE:MAC 地址非广播地址或输入参数无效.
	 * @note - 为确保速度不增加断言
	 *       - 使用前需确保输入地址有效(6 字节长度).
	 */
	ANOS_INLINE anos_bool_t anos_mac_addr_is_broadcast(const uint8_t *f_addr_ptr)
	{
		return (((*(const uint16_t *)(f_addr_ptr + 0) == 0xffff) &&
				 (*(const uint16_t *)(f_addr_ptr + 2) == 0xffff) &&
				 (*(const uint16_t *)(f_addr_ptr + 4) == 0xffff))
					? ANOS_TRUE
					: ANOS_FALSE);
	}

	/**
	 * @brief 检查 MAC 地址是否为组播地址.
	 * @param f_addr_ptr 指向 MAC 地址的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向 6 字节的 MAC 地址数组.
	 * @return anos_bool_t 检查结果:
	 *         - \b ANOS_TRUE:MAC 地址为组播地址(最低有效位为 1).
	 *         - \b ANOS_FALSE:MAC 地址非组播地址或输入参数无效.
	 * @note - 函数检查 MAC 地址第一个字节的最低有效位(addr_ptr[0] & 0x01):
	 * 		 - 为确保速度不增加断言
	 *       - 使用前需确保输入地址有效(6 字节长度)
	 */
	ANOS_INLINE anos_bool_t anos_mac_addr_is_multicast(const uint8_t *f_addr_ptr)
	{
		return (((f_addr_ptr[0] & 0x01) == 1) ? ANOS_TRUE : ANOS_FALSE);
	}

	/**
	 * @brief 检查 MAC 地址是否为单播地址(非组播 非全零 非广播).
	 * @param f_addr_ptr 指向 MAC 地址的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向 6 字节的 MAC 地址数组.
	 * @return anos_bool_t 检查结果:
	 *         - \b ANOS_TRUE:MAC 地址为单播地址(非组播 非全零 非广播).
	 *         - \b ANOS_FALSE:MAC 地址为组播 全零 广播或输入参数无效.
	 * @note
	 *       - 单播地址要求第一个字节最低有效位为 0(非组播),且地址非全零(00:00:00:00:00:00),非广播(ff:ff:ff:ff:ff:ff).
	 * 		 - 为确保速度不增加断言
	 *       - 使用前需确保输入地址有效(6 字节长度)
	 */
	ANOS_INLINE anos_bool_t anos_mac_addr_is_unicast(const uint8_t *f_addr_ptr)
	{
		return (!anos_mac_addr_is_multicast(f_addr_ptr) &&
				!anos_mac_addr_is_zero(f_addr_ptr) &&
				!anos_mac_addr_is_broadcast(f_addr_ptr));
	}

	ANOS_INLINE anos_bool_t anos_mac_addr_is_olsr(const uint8_t *f_addr_ptr)
	{
		// return (((*(const uint16_t *)(f_addr_ptr + 0) == 0x3333) &&
		// 		 (*(const uint16_t *)(f_addr_ptr + 2) == 0x0000) &&
		// 		 (*(const uint16_t *)(f_addr_ptr + 4) == 0x006d))
		// 			? ANOS_TRUE
		// 			: ANOS_FALSE);
		return (((*(const uint16_t *)(f_addr_ptr + 0) == 0x3333))
					? ANOS_TRUE
					: ANOS_FALSE);
	}

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_HMACDEF_H_PROTECT

/*-------------------------------------------------------*\
					Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/