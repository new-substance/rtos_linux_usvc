//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-03 10:37:57
 * File Name: anoscore.h
 * Module Name: ANOS Core
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-03
 * ------------------
 * Description:
 * 内核控制相关代码,包括完全屏蔽中断等
 * 中断屏蔽代码应用示例:
 *		 eg:
 *		  1._creat_irqstatus(SecName)
 *			2._save_irqstatus(SecName)
 *			3.Usr Logic ...
 *			4._restore_irqstatus(SecName)
 * 临界区代码应用示例:(现阶段临界区与中断屏蔽完全相同)
 *		 eg:
 *		  1._critical_sec_start(SecName)
 *			2.Usr Logic ...
 *			3._critical_sec_end(SecName)
 *
 * t_alert:除非你知道自己在干什么,否则不要嵌套使用中断屏蔽 恢复函数
 * t_alert:也不要将相关函数随意应用在 ItMask 的函数外
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSCORE_H_PROTECT
#define __ANOSCORE_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"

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

	/**
	 * @brief _anos_core_intr_save
	 * @param none
	 * @return uint32_t
	 * @note 屏蔽中断(开启 CPU IRQ类型中断屏蔽)并保存cpsr寄存器
	 * 除非你知道自己在干什么,否则不要嵌套使用中断屏蔽 恢复函数
	 * 也不要将此函数随意应用在 ItMask 的函数外
	 */
	ANOS_INLINE uint32_t _anos_core_intr_save(void)
	{
		uint32_t irqStatus;

		__asm__ volatile("mrs %0, cpsr      \n\t"
						 "cpsid  i"
						 : "=r"(irqStatus)::"memory", "cc");
		return irqStatus;
	}

	/**
	 * @brief _anos_core_intr_restore
	 * @param none
	 * @return uint32_t
	 * @note 恢复cpsr寄存器
	 * 除非你知道自己在干什么,否则不要嵌套使用中断屏蔽 恢复函数
	 * 也不要将此函数随意应用在 ItMask 的函数外
	 */
	ANOS_INLINE void _anos_core_intr_restore(uint32_t irqStatus)
	{
		__asm__ volatile("msr cpsr_c, %0"
						 :
						 : "r"(irqStatus)
						 : "memory", "cc");
		return;
	}

	/**
	 * @brief 找到一个不小于输入 f_val 的最小的2的幂次方数
	 * @note f_val = 0 时返回1
	 */
	ANOS_INLINE uint32_t _anos_next_pow2(uint32_t f_val)
	{
		if (f_val == 0)
		{
			return 1; // 特殊情况处理
		}
		f_val--;			 // 关键步骤:减1
		f_val |= f_val >> 1; // 填充高位1的右侧所有位
		f_val |= f_val >> 2;
		f_val |= f_val >> 4;
		f_val |= f_val >> 8;
		f_val |= f_val >> 16;
		return f_val + 1; // 进位得到2的幂
	}

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

/**
 * @brief CPU 中断状态保存 屏蔽和恢复
 * @note 用来实现单核单线程的基本互斥操作
 */
#define _anoscore_creat_irqstatus(sec_name) uint32_t volatile __irqStatus_##sec_name = 0
#define _anoscore_save_irqstatus(sec_name)               \
	do                                                   \
	{                                                    \
		__irqStatus_##sec_name = _anos_core_intr_save(); \
	} while (0)

#define _anoscore_restore_irqstatus(sec_name)            \
	do                                                   \
	{                                                    \
		_anos_core_intr_restore(__irqStatus_##sec_name); \
	} while (0)

/**
 * @brief _creat_irqstatus 创建cpu中断状态寄存器暂存变量
 */
#define _creat_irqstatus(sec_name) _anoscore_creat_irqstatus(sec_name)
/**
 * @brief _save_irqstatus 保存cpu中断状态寄存器值
 * @note 除非你知道自己在干什么,否则不要嵌套使用中断屏蔽 恢复函数
 * 也不要将此函数随意应用在 ItMask 的函数外
 */
#define _save_irqstatus(sec_name) _anoscore_save_irqstatus(sec_name)
/**
 * @brief _restore_irqstatus 恢复cpu中断状态寄存器并取消中断屏蔽
 * @note 除非你知道自己在干什么,否则不要嵌套使用中断屏蔽 恢复函数
 * 也不要将此函数随意应用在 ItMask 的函数外
 */
#define _restore_irqstatus(sec_name) _anoscore_restore_irqstatus(sec_name)

/**
 * @brief 开始临界区
 */
#define _critical_sec_start(sec_name) \
	_creat_irqstatus(sec_name);       \
	_anoscore_save_irqstatus(sec_name)
/**
 * @brief 结束临界区
 */
#define _critical_sec_end(sec_name) _restore_irqstatus(sec_name)

/**
 * @brief 大小端处理
 */
#if ANOS_ARCH_BYTE_ORDER == ANOS_ARCH_BIG_ENDIAN
#define anos_htons(x) ((uint16_t)(x))
#define anos_ntohs(x) ((uint16_t)(x))
#define anos_htonl(x) ((uint32_t)(x))
#define anos_ntohl(x) ((uint32_t)(x))
#else
/* NOS_ARCH_BYTE_ORDER != ARCH_BIG_ENDIAN */
/**
 * @brief 将 16 位无符号整数从主机字节序转换为网络字节序(大端序)
 * @param x 要转换的 16 位无符号整数
 * @return uint16_t 转换后的网络字节序值
 * @note
 *       - 通过交换高低字节实现字节序转换
 *       - 适用于嵌入式环境,无需标准库
 *       - 常用于网络协议(如 TCP/IP)数据处理
 */
#define anos_htons(x) ((uint16_t)((((x) & (uint16_t)0x00ffU) << 8) | (((x) & (uint16_t)0xff00U) >> 8)))
/**
 * @brief 将 16 位无符号整数从网络字节序(大端序)转换为主机字节序
 * @param x 要转换的 16 位网络字节序值
 * @return uint16_t 转换后的主机字节序值
 * @note
 *       - 与 anos_htons 相同,因为大端序到主机字节序的转换是对称的
 *       - 适用于嵌入式环境,无需标准库
 *       - 常用于解析网络协议数据
 */
#define anos_ntohs(x) anos_htons(x)
/**
 * @brief 将 32 位无符号整数从主机字节序转换为网络字节序(大端序)
 * @param x 要转换的 32 位无符号整数
 * @return uint32_t 转换后的网络字节序值
 * @note
 *       - 通过重新排列四个字节实现字节序转换
 *       - 适用于嵌入式环境,无需标准库
 *       - 常用于网络协议(如 TCP/IP)数据处理
 */
#define anos_htonl(x) ((((x) & (uint32_t)0x000000ffUL) << 24) | \
					   (((x) & (uint32_t)0x0000ff00UL) << 8) |  \
					   (((x) & (uint32_t)0x00ff0000UL) >> 8) |  \
					   (((x) & (uint32_t)0xff000000UL) >> 24))
/**
 * @brief 将 32 位无符号整数从网络字节序(大端序)转换为主机字节序
 * @param x 要转换的 32 位网络字节序值
 * @return uint32_t 转换后的主机字节序值
 * @note
 *       - 与 anos_htonl 相同,因为大端序到主机字节序的转换是对称的
 *       - 适用于嵌入式环境,无需标准库
 *       - 常用于解析网络协议数据
 */
#define anos_ntohl(x) anos_htonl(x)
#endif

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern void ANOS_Core_Error_Trap(const char *f_msg);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSCORE_H_PROTECT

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