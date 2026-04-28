//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-11 10:50:33
 * File Name: anoshash_ex.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-11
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
#include "anoshash_ex.h"
#include "anos_hmacdef.h"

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
					Hash function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 直接求模 哈希方法
	 * @param f_key_ptr 键指针 (直接取 uint32_t 值)
	 * @param f_hashTableCap 哈希表桶数//!(必须为2的次幂)
	 * @return (uint32_t) 桶索引
	 * @note f_hashTableCap 哈希表桶数//!(必须为2的次幂)
	 */
	uint32_t anos_hash_ex_modular_u32(const void *f_key_ptr, uint32_t f_hashTableCap)
	{
		uint32_t r_bucketIx;
		r_bucketIx = (*((uint32_t *)f_key_ptr)) & (f_hashTableCap - 1); // 等价于 hash % modulus
		return (r_bucketIx);
	}

	/**
	 * @brief 直接求模 哈希方法
	 * @param f_key_ptr 键指针 (直接取 uint16_t 值)
	 * @param f_hashTableCap 哈希表桶数//!(必须为2的次幂)
	 * @return (uint32_t) 桶索引
	 * @note f_hashTableCap 哈希表桶数//!(必须为2的次幂)
	 */
	uint32_t anos_hash_ex_modular_u16(const void *f_key_ptr, uint32_t f_hashTableCap)
	{
		uint32_t r_bucketIx;
		r_bucketIx = (*((uint16_t *)f_key_ptr)) & (f_hashTableCap - 1); // 等价于 hash % modulus
		return (r_bucketIx);
	}

	/**
	 * @brief MAC地址相乘求模 哈希方法
	 * @param f_key_ptr 键指针 (直接取 uint32_t 值)
	 * @param f_hashTableCap 哈希表桶数//!(必须为2的次幂)
	 * @return (uint32_t) 桶索引
	 * @note f_hashTableCap 哈希表桶数//!(必须为2的次幂)
	 */
	uint32_t anos_hash_ex_mac_addr(const void *f_key_ptr, uint32_t f_hashTableCap)
	{
		uint64_t r_bucketIx = 1;
		uint8_t ix = 0;
		uint8_t *macAddr_ptr = (uint8_t *)f_key_ptr;

		for (ix = 0; ix < ANOS_HIGH_MAC_ADDR_MAXLEN; ix++)
		{
			r_bucketIx *= (uint64_t)macAddr_ptr[ix];
		}
		r_bucketIx = r_bucketIx & (f_hashTableCap - 1);

		return (r_bucketIx);
	}

	/*-------------------------------------------------------*\
					Cmp function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 比较两个 MAC 地址键是否相等,用于哈希表键比较
	 * @param f_key1_ptr 指向第一个 MAC 地址的指针,类型为 void*,需转换为 uint8_t* 使用
	 * @param f_key2_ptr 指向第二个 MAC 地址的指针,类型为 void*,需转换为 uint8_t* 使用
	 *        有效参数:
	 *        - \b f_key1_ptr 和 f_key2_ptr 必须指向长度为 ANOS_HIGH_MAC_ADDR_MAXLEN 的有效 MAC 地址缓冲区
	 * @return anos_bool_t 返回比较结果:
	 *         - ANOS_TRUE:两个 MAC 地址完全相等
	 *         - ANOS_FALSE:两个 MAC 地址不相等
	 * @note 函数假设输入的 MAC 地址长度固定为 ANOS_HIGH_MAC_ADDR_MAXLEN(如 6 字节).
	 *       用于哈希表(如 anos_hash_table_t)中比较键值.
	 */
	anos_bool_t anos_hash_ex_mac_addr_cmp(const void *f_key1_ptr, const void *f_key2_ptr)
	{
		uint8_t ix = 0;
		uint8_t *macAddr1_ptr = (uint8_t *)f_key1_ptr;
		uint8_t *macAddr2_ptr = (uint8_t *)f_key2_ptr;

		for (ix = 0; ix < ANOS_HIGH_MAC_ADDR_MAXLEN; ix++)
		{
			if (macAddr1_ptr[ix] != macAddr2_ptr[ix])
			{
				return ANOS_FALSE;
			}
		}
		return ANOS_TRUE;
	}

	/**
	 * @brief "数值比较" 键比较方法 (直接比较 uint16_t 值)
	 * @param f_key1_ptr 键1指针
	 * @param f_key2_ptr 键2指针
	 * @return (anos_bool_t) ANOS_TRUE 匹配, ANOS_FALSE 不匹配
	 */
	anos_bool_t anos_hash_ex_keycmp_u16(const void *f_key1_ptr, const void *f_key2_ptr)
	{
		return ((*((uint16_t *)f_key1_ptr)) == (*((uint16_t *)f_key2_ptr)) ? ANOS_TRUE : ANOS_FALSE);
	}

#ifdef __cplusplus
}
#endif // Compatible C++