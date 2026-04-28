//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-23 10:48:37
 * File Name: anosdef.h
 * Module Name: anosdef
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-23
 * ------------------
 * Description:
 * ad-hoc network operating system defination
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSDEF_H_PROTECT
#define __ANOSDEF_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "stdint.h"
#include "xpseudo_asm_gcc.h"
#include "anos_usrcfg.h"
// User Logger .h include
#include "xil_printf.h"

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
						  ANOS Define
	\*-------------------------------------------------------*/

#define ANOS_INLINE static inline

//*--- ANOS ASSERT
#define ANOS_ASSERT_STATIC(x)                \
	do                                       \
	{                                        \
		enum                                 \
		{                                    \
			__anos_assert_static = (1 / (x)) \
		};                                   \
	} while (0)
/**
 * @brief ANOS_ASSERT
 * @note 静态断言
 * 一旦出错请检查所有 ANOS_ASSERT() 断言,建议使用配制好
 * 的 VSCode 编码,可以在编辑器自动显示失败断言
 */
#define ANOS_ASSERT(x) ANOS_ASSERT_STATIC(!(!(x)))

/**
 * @brief ANOS_DASSERT
 * @param x 断言内容
 * @param errMsg 断言失败信息
 * @param errReturn 断言失败返回值
 * @note 动态断言(如果断言失败会直接返回 ANOS_EASSERT)
 * eg:
 * ANOS_DASSERT(a < b, "ERR: Error !\n\r");
 */
#define ANOS_DASSERT(x, errMsg, errReturn) \
	do                                     \
	{                                      \
		if ((!(!(x))) == 0)                \
		{                                  \
			LOCAL_PRINTF(errMsg);          \
			return (errReturn);            \
		}                                  \
	} while (0)

	/**
	 * @brief anos_err_t
	 * @param Val
	 *        有效参数:
	 *        - \b ANOS_EOK
	 *        - \b ANOS_ERROR
	 *        - \b ANOS_ETIMEOUT
	 *        - \b ANOS_EFULL
	 *        - \b ANOS_EEMPTY
	 *        - \b ANOS_ENOMEM
	 *        - \b ANOS_EBUSY
	 *        - \b ANOS_EIO
	 *        - \b ANOS_EINTR
	 *        - \b ANOS_EINVAL
	 *        - \b ANOS_ECONFIG
	 *        - \b ANOS_EEXIST
	 *        - \b ANOS_OTHER
	 * @note anos error code
	 */
	typedef int16_t anos_err_t;

#define ANOS_EOK (0)
#define ANOS_ERROR (-1)
#define ANOS_ETIMEOUT (-2)
#define ANOS_EFULL (-3)
#define ANOS_EEMPTY (-4)
#define ANOS_ENOMEM (-5)
#define ANOS_EBUSY (-6)
#define ANOS_EIO (-7)
#define ANOS_EINTR (-8)
#define ANOS_EINVAL (-9)
#define ANOS_ECONFIG (-10)
#define ANOS_EEXIST (-11)
#define ANOS_EASSERT (-12)
#define ANOS_OTHER (-13)

#define ANOS_TRUE (1)
#define ANOS_FALSE (0)
#define ANOS_NULL ((void *)0)

	/**
	 * @brief anos_bool_t
	 * @param Val
	 *        有效参数:
	 *        - \b ANOS_TRUE
	 *        - \b ANOS_FALSE
	 * @note anos true and false
	 */
	typedef uint8_t anos_bool_t;

	typedef volatile uint32_t anos_xreg32_t;

#define __anos_packed __attribute__((__packed__))
#define __anos_likely(x) __builtin_expect(!(!(x)), 1)
#define __anos_unlikely(x) __builtin_expect(!(!(x)), 0)
#define __anos_align(bytes) __attribute__((aligned(bytes)))
#define __anos_section(x) __attribute__((section(x)))
#define __anos_used __attribute__((used))
#define __anos_weak __attribute__((weak))
#define __anos_bitwise __attribute__((bitwise))
#define __anos_pure __attribute__((pure))
#define __anos_force __attribute__((force))
#define __anos_mpsec(name) __attribute__((__section__(name)))

#define __anos_dmb() dmb()
#define __anos_isb() isb()
#define __anos_dsb() dsb()

/**
 * @brief anos_get_container 获取容器
 * @param mb_ptr 指向容器内成员(mb)类型的指针
 * @param c_type 该容器类型
 * @param mb 该容器 c_type 中的参考成员(mb)
 * @return (c_type *) 该容器指针
 * @note 给出该容器内某个成员(mb)的指针(mb_ptr)以及该容
 * 		器的类型(c_type)和容器内该成员名(mb),返回该容器
 * 		的指针(注意该容器需要被事先初始化)
 * 		-//!如果编译器不支持 offsetof ,那么在链表中只要
 * 		-//!保证节点位于结构体首位则可将 offsetof(c_type, mb)
 * 		-//!替换为 0,这类似于继承这一操作,但是要慎用!!!
 */
#if (__XCC_SUPPORT_OFFSETOF == 1)
#define anos_get_container(mb_ptr, c_type, mb) \
	((c_type *)((char *)mb_ptr - offsetof(c_type, mb)))
#elif (__XCC_SUPPORT_OFFSETOF == 0)
#define anos_get_container(mb_ptr, c_type, mb) \
	((c_type *)((char *)mb_ptr - 0))
#endif

	//*--- ANOS 寄存器相关操作宏定义

#define ANOS_BIT_NULL 0x00000000
#define ANOS_BIT0 0x00000001
#define ANOS_BIT1 0x00000002
#define ANOS_BIT2 0x00000004
#define ANOS_BIT3 0x00000008
#define ANOS_BIT4 0x00000010
#define ANOS_BIT5 0x00000020
#define ANOS_BIT6 0x00000040
#define ANOS_BIT7 0x00000080
#define ANOS_BIT8 0x00000100
#define ANOS_BIT9 0x00000200
#define ANOS_BIT10 0x00000400
#define ANOS_BIT11 0x00000800
#define ANOS_BIT12 0x00001000
#define ANOS_BIT13 0x00002000
#define ANOS_BIT14 0x00004000
#define ANOS_BIT15 0x00008000
#define ANOS_BIT16 0x00010000
#define ANOS_BIT17 0x00020000
#define ANOS_BIT18 0x00040000
#define ANOS_BIT19 0x00080000
#define ANOS_BIT20 0x00100000
#define ANOS_BIT21 0x00200000
#define ANOS_BIT22 0x00400000
#define ANOS_BIT23 0x00800000
#define ANOS_BIT24 0x01000000
#define ANOS_BIT25 0x02000000
#define ANOS_BIT26 0x04000000
#define ANOS_BIT27 0x08000000
#define ANOS_BIT28 0x10000000
#define ANOS_BIT29 0x20000000
#define ANOS_BIT30 0x40000000
#define ANOS_BIT31 0x80000000

	/**
	 * @brief 计算内存对齐后大小
	 * @param f_size 未对齐的原始大小
	 * @param f_align_unit 对齐单位 //!! 必须是2的次幂!
	 * @return uint32_t 对齐后的内存大小
	 */
	ANOS_INLINE uint32_t anos_get_aligned_size(uint32_t f_size, uint32_t f_align_unit)
	{
		return (f_size + f_align_unit - 1) & (~(f_align_unit - 1));
	}

	/**
	 * @brief ANOS_SetBit32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return None
	 * @note 置位32位寄存器中的某一位
	 */
	ANOS_INLINE void ANOS_SetBit32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		*f_regAddr |= f_bit;
	}

	/**
	 * @brief ANOS_ClearBit32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return None
	 * @note 清除32位寄存器中的某一位
	 */
	ANOS_INLINE void ANOS_ClearBit32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		*f_regAddr &= ~f_bit;
	}

	/**
	 * @brief ANOS_ReadBit32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return anos_xreg32_t
	 * @note 读取32位寄存器中的某一比特,返回掩码值,全0或f_bit位为1
	 */
	ANOS_INLINE anos_xreg32_t ANOS_ReadBit32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		return ((anos_xreg32_t)((*f_regAddr) & (f_bit)));
	}

	/**
	 * @brief ANOS_ReadBit32_Bool
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @param f_bit anos_xreg32_t
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return anos_bool_t
	 * @note 读取32位寄存器中的某一比特,返回bool值
	 */
	ANOS_INLINE anos_bool_t ANOS_ReadBit32_Bool(anos_xreg32_t *f_regAddr, anos_xreg32_t f_bit)
	{
		return (!(!((*f_regAddr) & (f_bit))));
	}

	/**
	 * @brief ANOS_WriteReg32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @param f_val anos_xreg32_t
	 * @return None
	 * @note 直接写入32位寄存器
	 */
	ANOS_INLINE void ANOS_WriteReg32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_val)
	{
		*f_regAddr = f_val;
	}

	/**
	 * @brief ANOS_XrBit_bool32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @param f_val anos_xreg32_t
	 * @return anos_xreg32_t
	 * @note 直接读取32位寄存器
	 */
	ANOS_INLINE anos_xreg32_t ANOS_ReadReg32(anos_xreg32_t *f_regAddr)
	{
		return ((anos_xreg32_t)(*f_regAddr));
	}

	/**
	 * @brief ANOS_ClearReg32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @return None
	 * @note 直接清零32位寄存器
	 */
	ANOS_INLINE void ANOS_ClearReg32(anos_xreg32_t *f_regAddr)
	{
		(*f_regAddr) = (0x00000000);
	}

	/**
	 * @brief ANOS_ModifyReg32
	 * @param f_regAddr anos_xreg32_t *
	 *        有效参数:
	 *        - \b 32位寄存器指针
	 * @param f_clearMask anos_xreg32_t 清零掩码
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @param f_setMask anos_xreg32_t 置位掩码
	 *        有效参数:
	 *        - \b ANOS_BITx (x = 0-31)
	 * @return None
	 * @note 自由配置32位寄存器
	 */
	ANOS_INLINE void ANOS_ModifyReg32(anos_xreg32_t *f_regAddr, anos_xreg32_t f_clearMask, anos_xreg32_t f_setMask)
	{
		ANOS_WriteReg32((f_regAddr), (((ANOS_ReadReg32(f_regAddr)) & (~(f_clearMask))) | (f_setMask)));
	}

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSDEF_H_PROTECT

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
