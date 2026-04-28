//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-13 18:53:03
 * File Name: anosfhub.h
 * Module Name: ANOS Frame HUB
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-13
 * ------------------
 * Description:
 * ANOS 包集线器 API
 * @note 该头文件定义了帧集线器相关的枚举 结构体和函数原型,用于 ANOS 系统中数据包的收集和转发:
 *       - 适用于网卡服务(e_uSvcType_nic) 包传输服务(e_uSvcType_ethtrx)等场景.
 *       - 与帧过滤器逻辑互为逆操作,集线器从源服务收集数据包并转发到目标服务.
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSFHUB_H_PROTECT
#define __ANOSFHUB_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anospktd.h"
#include "anoslist.h"
#include "anosqueue.h"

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
	 * @brief 遍历所有 fhub Entry
	 * @return 返回 fhub 指针 (anos_fhub_entry_t*)
	 */
#define anos_fhub_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_fhub_entry_t, m_fhubNode, (c_iterator_ptr), (tmpC_ptr))

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 帧集线器条目节点状态
	 * @param e_fhubEntryNode_err 节点错误(如未初始化或链表指针无效)
	 * @param e_fhubEntryNode_reged 节点已注册(已加入目标服务的集线器链表)
	 * @param e_fhubEntryNode_unreged 节点未注册(浮动节点,未加入任何链表)
	 * @note 用于表示帧集线器条目节点的状态,便于检查是否可以注册或注销.
	 */
	typedef enum
	{
		e_fhubEntryNode_err = 0,
		e_fhubEntryNode_reged,
		e_fhubEntryNode_unreged
	} anos_fhub_entry_node_status_t;

	/**
	 * @brief 帧集线统计信息
	 * @param m_txNum 已传输的帧数量
	 * @param m_ErrNum 错误帧数量(如格式错误或发送失败)
	 * @note 用于记录帧集线操作的统计数据,便于调试和性能分析.
	 */
	typedef struct
	{
		uint64_t m_txNum;
		uint64_t m_ErrNum;
	} anos_fhub_info_t;

	/**
	 * @brief 帧集线器条目结构
	 * @param m_fhubNode 集线条目链表节点,用于加入目标服务的集线器链表
	 * @param m_fhubInfo 集线统计信息,记录传输和错误统计
	 * @param m_srcSvcId 源服务 ID,通常为生成待发送数据包的服务
	 * @param m_dstSvcId 目标服务 ID,通常为执行数据包发送的服务(如网卡服务)
	 * @note 该结构定义了一个完整的帧集线条目,通常嵌入在源服务的私有数据中:
	 *       - 静态分配,生命周期与服务一致.
	 *       - 支持动态注册到目标服务(如网卡或包传输服务).
	 */
	typedef struct
	{
		anos_list_t m_fhubNode;
		anos_fhub_info_t m_fhubInfo;
		uint16_t m_srcSvcId; // 包源 服务ID,此服务一般是 生成待发送包 服务(服务自身)
		uint16_t m_dstSvcId; // 包库 服务ID,此服务一般是 执行发送包 服务(网卡发送服务)
	} anos_fhub_entry_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_fhub_entry_node_status_t anos_fhub_get_entry_node_status(anos_fhub_entry_t *f_fhubEntry_ptr);
	extern anos_err_t anos_fhub_init(anos_fhub_entry_t *f_fhubEntry_ptr);
	extern anos_err_t anos_fhub_set(anos_fhub_entry_t *f_fhubEntry_ptr,
									uint16_t f_srcSvcId,
									uint16_t f_dstSvcId);
	extern anos_err_t anos_fhub_clear(anos_fhub_entry_t *f_fhubEntry_ptr);
	extern anos_err_t anos_fhub_reg_to(anos_fhub_entry_t *f_fhubEntry_ptr);
	extern anos_err_t anos_fhub_unreg_from(anos_fhub_entry_t *f_fhubEntry_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSFHUB_H_PROTECT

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