//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-03 11:37:44
 * File Name: anossmm.c
 * Module Name: ANOS Safe Memory Manage
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-03
 * ------------------
 * Description:
 * 轻量化的 带有哨兵 校验 毒化的 ANOS安全内存分配库
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anossmm.h"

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

	//* 内存统计
	uint32_t fg_usrAllocSize;
	uint32_t fg_totalAllocSize;
	uint32_t fg_allocBlockNum;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void anos_smm_err_callback(void *f_ptr, anos_smm_err_t f_err, const char *f_msg);

#if ANOS_SMM_ENABLE_POISON
	static void anos_smm_poison(void *f_ptr, uint32_t f_size, uint8_t f_poisonVal);
	static anos_smm_err_t anos_smm_check_poison(void *f_ptr);
#endif

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	//=============================================================================

	/**
	 * @brief 默认错误函数
	 * @param f_ptr 发生内存错误的指针
	 * @param f_err 错误类型
	 * @param f_msg 错误信息
	 * @return None
	 * @note ANOS定义此函数,不建议用户修改
	 */
	static void anos_smm_err_callback(void *f_ptr, anos_smm_err_t f_err, const char *f_msg)
	{
		LOCAL_PRINTF("ERR: %s!\n\r", f_msg);
		switch (f_err)
		{
		case e_smm_null:
		{
			LOCAL_PRINTF("ERR: SMM NULL Pointer!\n\r");
			break;
		}
		case e_smm_sentHead:
		{
			LOCAL_PRINTF("ERR: SMM Head SENTINEL Error!\n\r");
			break;
		}
		case e_smm_sentTail:
		{
			LOCAL_PRINTF("ERR: SMM Tail SENTINEL Error!\n\r");
			break;
		}
		case e_smm_stateErr:
		{
			LOCAL_PRINTF("ERR: SMM Mem State Error!\n\r");
			break;
		}
		case e_smm_poisonErr:
		{
			LOCAL_PRINTF("ERR: SMM Poison Error!\n\r");
			break;
		}
		default:
		{
			LOCAL_PRINTF("ERR: SMM Unknow Error!\n\r");
			break;
		}
		}
	}

	//=============================================================================

#if ANOS_SMM_ENABLE_POISON
	/**
	 * @brief 内存毒化函数
	 * @param f_ptr 待毒化值内存指针
	 * @param f_size 待毒化值内存大小(Byte)
	 * @param f_poisonVal 待检测毒化值内存指针
	 * @return none
	 */
	static void anos_smm_poison(void *f_ptr, uint32_t f_size, uint8_t f_poisonVal)
	{
		memset(f_ptr, f_poisonVal, f_size);
	}

	//=============================================================================

	/**
	 * @brief 毒化值检测
	 * @param f_ptr 待检测毒化值内存指针
	 * @return anos_smm_err_t
	 */
	static anos_smm_err_t anos_smm_check_poison(void *f_ptr)
	{
		if (!f_ptr)
		{
			anos_smm_err_callback(f_ptr, e_smm_null, "Null Pointer In Poison Check");
			return e_smm_null;
		}

		anos_smm_hdr_t *hdr_ptr = (anos_smm_hdr_t *)((uint8_t *)f_ptr - sizeof(anos_smm_hdr_t));
		uint8_t expected_poison = (hdr_ptr->m_state == ANOS_SMM_MEM_STATE_FREED) ? ANOS_SMM_POISON_FREE : ANOS_SMM_POISON_ALLOC;

		uint8_t *data = (uint8_t *)f_ptr;
		for (uint32_t i = 0; i < hdr_ptr->m_size; i++)
		{
			if (data[i] != expected_poison)
			{
				anos_smm_err_callback(f_ptr, e_smm_poisonErr, "Poison Value Corrupted");
				return e_smm_poisonErr;
			}
		}
		return e_smm_ok;
	}

#endif

	//=============================================================================

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	//=============================================================================

	/**
	 * @brief 内存合法性校验函数
	 * @param f_ptr 待校验内存指针
	 * @return anos_smm_err_t
	 */
	anos_smm_err_t anos_smm_validate(void *f_ptr)
	{
		if (!f_ptr)
		{
			anos_smm_err_callback(f_ptr, e_smm_null, "Null Pointer In Validation");
			return e_smm_null;
		}

		anos_smm_hdr_t *hdr_ptr = (anos_smm_hdr_t *)((uint8_t *)f_ptr - sizeof(anos_smm_hdr_t));

		//* 检查状态
		// 初始化检测
		if (hdr_ptr->m_state != ANOS_SMM_MEM_STATE_INIT)
		{
			anos_smm_err_callback(f_ptr, e_smm_stateErr, "Free or Uninit Memory Use");
			return e_smm_stateErr;
		}

		//* 检查哨兵值
#if ANOS_SMM_ENABLE_SENTINEL
		// 检查头部哨兵值
		if ((hdr_ptr->m_headSent1 != ANOS_SMM_SENT_VALUE1) || (hdr_ptr->m_headSent2 != ANOS_SMM_SENT_VALUE2))
		{
			anos_smm_err_callback(f_ptr, e_smm_sentHead, "Head Sentinel Corrupted");
			return e_smm_sentHead;
		}

		// 检查尾部哨兵值
		anos_smm_ftr_t *footer_ptr = (anos_smm_ftr_t *)((uint8_t *)f_ptr + hdr_ptr->m_size);
		if ((footer_ptr->m_tailSent1 != ANOS_SMM_SENT_VALUE1) || (footer_ptr->m_tailSent2 != ANOS_SMM_SENT_VALUE2))
		{
			anos_smm_err_callback(f_ptr, e_smm_sentTail, "Tail Sentinel Corrupted");
			return e_smm_sentTail;
		}
#endif

		// 		//* 检查毒化值(不检测)
		// #if ANOS_SMM_ENABLE_POISON
		// 		anos_smm_err_t poison_err = anos_smm_check_poison(f_ptr);
		// 		if (poison_err != e_smm_ok)
		// 		{
		// 			return e_smm_poisonErr;
		// 		}
		// #endif

		return e_smm_ok; // 验证通过
	}

	//=============================================================================

	/**
	 * @brief 获取内存块大小
	 * @param f_ptr 要获取大小的内存块指针
	 * @return (uint32_t) 内存块大小
	 */
	uint32_t anos_smm_get_size(void *f_ptr)
	{
		if (!f_ptr)
		{
			return 0;
		}
		anos_smm_hdr_t *hdr_ptr = (anos_smm_hdr_t *)((uint8_t *)f_ptr - sizeof(anos_smm_hdr_t));
		return hdr_ptr->m_size;
	}

	//=============================================================================

	/**
	 * @brief ANOS malloc 分配内存
	 * @param f_size 内存大小 (<4G - 头和尾大小)
	 * @return (void *) 用户内存指针
	 * @note 申请内存->创建管理信息->毒化
	 * 		申请的内存被强制对齐到 ANOS_SMM_ALIGNMENT ,需要注意
	 */
	void *_anos_malloc(uint32_t f_size)
	{
		if (f_size == 0)
		{
			return ANOS_NULL;
		}

		// 计算总共需要的内存大小
		uint32_t hdr_size = sizeof(anos_smm_hdr_t);
		uint32_t footer_size = 0;
#if ANOS_SMM_ENABLE_SENTINEL
		footer_size = sizeof(anos_smm_ftr_t);
#endif
		uint32_t aligned_size = anos_get_aligned_size(f_size, ANOS_SMM_ALIGNMENT);
		uint32_t total_size = hdr_size + aligned_size + footer_size;

		fg_usrAllocSize += aligned_size;
		fg_totalAllocSize += total_size;
		fg_allocBlockNum++;

		// 分配内存
		void *raw_ptr = malloc(total_size);
		if (!raw_ptr)
		{
			anos_smm_err_callback(ANOS_NULL, e_smm_null, "Memory Allocation Failed, Mem May Runout!");
			return ANOS_NULL;
		}

		// 设置头部信息
		anos_smm_hdr_t *hdr_ptr = (anos_smm_hdr_t *)raw_ptr;
#if ANOS_SMM_ENABLE_SENTINEL
		hdr_ptr->m_headSent1 = ANOS_SMM_SENT_VALUE1;
		hdr_ptr->m_headSent2 = ANOS_SMM_SENT_VALUE2;
#endif
		hdr_ptr->m_size = aligned_size;
		hdr_ptr->m_state = ANOS_SMM_MEM_STATE_UNINIT;

		// 设置尾部信息
#if ANOS_SMM_ENABLE_SENTINEL
		anos_smm_ftr_t *footer_ptr = (anos_smm_ftr_t *)((uint8_t *)raw_ptr + hdr_size + aligned_size);
		footer_ptr->m_tailSent1 = ANOS_SMM_SENT_VALUE1;
		footer_ptr->m_tailSent2 = ANOS_SMM_SENT_VALUE2;
#endif

		// 毒化用户可用内存区域
#if ANOS_SMM_ENABLE_POISON
		void *user_ptr = (void *)((uint8_t *)raw_ptr + hdr_size);
		anos_smm_poison(user_ptr, aligned_size, ANOS_SMM_POISON_ALLOC);
#endif

		// 返回用户可用的内存指针
		return (void *)((uint8_t *)user_ptr);
	}

	//=============================================================================

	/**
	 * @brief ANOS free 释放
	 * @param f_ptr 指向待释放内存的指针
	 * @return None
	 * @note
	 */
	void _anos_free(void *f_ptr)
	{
		uint32_t hdr_size = sizeof(anos_smm_hdr_t);
		uint32_t footer_size = 0;
#if ANOS_SMM_ENABLE_SENTINEL
		footer_size = sizeof(anos_smm_ftr_t);
#endif

		if (!f_ptr)
		{
			return;
		}

		// 计算头部位置
		anos_smm_hdr_t *hdr_ptr = (anos_smm_hdr_t *)((uint8_t *)f_ptr - sizeof(anos_smm_hdr_t));

		// 计算全部实际内存大小
		uint32_t aligned_size = hdr_ptr->m_size;
		uint32_t total_size = hdr_size + aligned_size + footer_size;

		// 错误释放检测
		if ((hdr_ptr->m_state != ANOS_SMM_MEM_STATE_INIT) &&
			(hdr_ptr->m_state != ANOS_SMM_MEM_STATE_UNINIT))
		{
			anos_smm_err_callback(f_ptr, e_smm_stateErr, "Error Free Detected");
			return;
		}

		// 验证内存完整性
		anos_smm_err_t f_err = anos_smm_validate(f_ptr);
		if (f_err != e_smm_ok)
		{
			anos_smm_err_callback(f_ptr, f_err, "Memory Validation Failed Before Free");
			return;
		}

		// 设置内存状态为释放(无意义)
		hdr_ptr->m_state = ANOS_SMM_MEM_STATE_FREED;

		// 重新毒化内存
		anos_smm_poison(hdr_ptr, total_size, ANOS_SMM_POISON_FREE);

		// 释放整个内存块
		free(hdr_ptr);

		fg_usrAllocSize -= aligned_size;
		fg_totalAllocSize -= total_size;
		fg_allocBlockNum--;

		//!!使用完后强制将用户指针归NULL
	}

	//=============================================================================

	/**
	 * @brief 分配并清0内存
	 * @param f_size 内存大小
	 * @return (void *) 用户内存指针
	 * @note 自带初始化,建议使用
	 */
	void *_anos_calloc(uint32_t f_num, uint32_t f_size)
	{
		uint64_t totalSize = (uint64_t)f_num * f_size;

		if (totalSize > UINT32_MAX)
		{
			LOCAL_PRINTF("ERR: Calloc Memory Out of Range\n\r!");
			return ANOS_NULL;
		}

		uint8_t *tmp_ptr;
		tmp_ptr = anos_malloc((uint32_t)totalSize);

		// 计算头部位置
		anos_smm_hdr_t *hdr_ptr = (anos_smm_hdr_t *)((uint8_t *)tmp_ptr - sizeof(anos_smm_hdr_t));

		// 初始化
		memset(tmp_ptr, 0, (uint32_t)totalSize);
		hdr_ptr->m_state = ANOS_SMM_MEM_STATE_INIT;

		return (tmp_ptr);
	}

	//=============================================================================

	/**
	 * @brief 设置内存已初始化(配合 anos_malloc 使用)
	 * @param f_ptr 指向已经初始化内存的指针
	 * @return anos_err_t
	 * @note 仅在对内存操作速度要求较高或内存块较大时使用
	 */
	anos_err_t anos_smm_set_used(void *f_ptr)
	{
		// 计算头部位置
		anos_smm_hdr_t *hdr_ptr = (anos_smm_hdr_t *)((uint8_t *)f_ptr - sizeof(anos_smm_hdr_t));
		if (hdr_ptr->m_state != ANOS_SMM_MEM_STATE_UNINIT)
		{
			LOCAL_PRINTF("ERR: Init An Unsafe Mem!\n\r");
			return ANOS_ERROR;
		}
		hdr_ptr->m_state = ANOS_SMM_MEM_STATE_INIT;
		return ANOS_EOK;
	}

	//=============================================================================

	/**
	 * @brief 查看 ANOS 动态内存管理信息
	 * @return None
	 */
	void ANOS_SMM_Info(void)
	{
		LOCAL_PRINTF("INF: fg_usrAllocSize = %d\n\r", fg_usrAllocSize);
		LOCAL_PRINTF("INF: fg_totalAllocSize = %d\n\r", fg_totalAllocSize);
		LOCAL_PRINTF("INF: fg_allocBlockNum = %d\n\r", fg_allocBlockNum);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
