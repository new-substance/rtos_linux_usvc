//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-28 17:04:40
 * File Name: anossem.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-28
 * ------------------
 * Description:
 * //! 此信号量是为单核应用设计
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anossem.h"
#include "anoscore.h"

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
	 * @brief 初始化信号量
	 * @param f_sem_ptr 指向信号量结构体的指针
	 * @param f_initCnt 信号量的初始计数值(非负数)
	 * @return anos_sem_err_t ANOS_SEMEOK 表示成功,ANOS_SEMERROR 表示失败
	 */
	anos_sem_err_t anos_sem_init(anos_sem_t *f_sem_ptr, int32_t f_initCnt)
	{
		if (f_sem_ptr == ANOS_NULL || f_initCnt < 0)
		{
			LOCAL_PRINTF("ERR: sem_init Invalid\n\r");
			return ANOS_SEMERROR; // 参数无效
		}

		_critical_sec_start();			// 进入临界区
		f_sem_ptr->m_count = f_initCnt; // 设置初始计数值
		_critical_sec_end();			// 退出临界区

		return ANOS_SEMEOK;
	}

	/**
	 * @brief 获取信号量(P操作)
	 * @param f_sem_ptr 指向信号量结构体的指针
	 * @param f_timeout 等待超时时间,-1 表示无限等待
	 * @return anos_sem_err_t ANOS_SEMEOK 表示成功获取,ANOS_SEMERROR 表示失败,ANOS_SEMTOUT 表示超时
	 * @note //!本信号量API没有实现任务休眠,仅使用了临界区实现了单核互斥,因此get超时(f_timeout)应当直接为0
	 */
	anos_sem_err_t anos_sem_get(anos_sem_t *f_sem_ptr, int32_t f_timeout)
	{
		if (f_sem_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: sem_get Invalid\n\r");
			return ANOS_SEMERROR;
		}

		_critical_sec_start(); // 进入临界区

		// 如果信号量可用,立即获取并返回
		if (f_sem_ptr->m_count > 0)
		{
			f_sem_ptr->m_count--; // 计数减1
			_critical_sec_end();  // 退出临界区
			return ANOS_SEMEOK;
		}

		// 如果超时时间为0且信号量不可用,直接返回超时
		if (f_timeout == 0)
		{
			_critical_sec_end(); // 退出临界区
			return ANOS_SEMTOUT;
		}

		// 忙等待逻辑(由于仅使用临界区,无法实现真正的阻塞)
		uint32_t elapsed = 0;
		while (f_sem_ptr->m_count == 0)
		{
			_critical_sec_end(); // 暂时退出临界区

			// 休眠短暂时间,避免过度占用CPU
			elapsed += 1;

			// 检查是否超时
			if (f_timeout != -1 && elapsed >= (uint32_t)f_timeout)
			{
				return ANOS_SEMTOUT;
			}

			_critical_sec_start(); // 重新进入临界区
		}

		// 信号量可用,获取并减少计数
		f_sem_ptr->m_count--;
		_critical_sec_end(); // 退出临界区
		return ANOS_SEMEOK;
	}

	/**
	 * @brief 设置信号量(V操作)
	 * @param f_sem_ptr 指向信号量结构体的指针
	 * @return anos_sem_err_t ANOS_SEMEOK 表示成功,ANOS_SEMERROR 表示失败
	 */
	anos_sem_err_t anos_sem_set(anos_sem_t *f_sem_ptr)
	{
		if (f_sem_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: sem_set Invalid\n\r");
			return ANOS_SEMERROR; // 信号量指针无效
		}

		_critical_sec_start(); // 进入临界区
		f_sem_ptr->m_count++;  // 计数加1
		_critical_sec_end();   // 退出临界区

		return ANOS_SEMEOK;
	}

	/**
	 * @brief 清除信号量
	 * @param f_sem_ptr 指向信号量结构体的指针
	 * @return anos_sem_err_t ANOS_SEMEOK 表示成功,ANOS_SEMERROR 表示失败
	 */
	anos_sem_err_t anos_sem_clear(anos_sem_t *f_sem_ptr)
	{
		if (f_sem_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: sem_clear Invalid\n\r");
			return ANOS_SEMERROR; // 信号量指针无效
		}

		_critical_sec_start();	// 进入临界区
		f_sem_ptr->m_count = 0; // 清零计数(可选,根据需求)
		_critical_sec_end();	// 退出临界区

		return ANOS_SEMEOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
