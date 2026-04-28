//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-10 10:58:35
 * File Name: anosffilter.h
 * Module Name: anos frame filter
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-10
 * ------------------
 * Description:
 * ANOS 帧过滤相关API
 * 1. 支持过滤函数与目标服务注册 (目标类型: Svc)
 * 2. 支持过滤函数与目队列注册 (目标类型: List)
 * 3. 支持包复制后传输(未来将会支持DMA-M2M模式)
 * 4. 支持单过滤器分包至多服务 和 多过滤器分包至单服务(需要实例化多个过滤器条目)
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSFFILTER_H_PROTECT
#define __ANOSFFILTER_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"
#include "anospktd.h"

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
	 * @brief 遍历所有 ffilter Entry
	 * @return 返回 ffilter 指针 (anos_ffilter_entry_t*)
	 */
#define anos_ffilter_list_foreach_entry_safe(f_l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((f_l_head_ptr), anos_ffilter_entry_t, m_ffNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_ffilter_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_ffilter_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 帧过滤器条目节点状态
	 * @param e_ffilterEntryNode_err 节点错误(如未初始化或链表指针无效)
	 * @param e_ffilterEntryNode_reged 节点已注册(已加入服务或队列的过滤器链表)
	 * @param e_ffilterEntryNode_unreged 节点未注册(浮动节点,未加入任何链表)
	 * @note 用于表示帧过滤器条目节点的状态,便于检查是否可以注册或注销.
	 */
	typedef enum
	{
		e_ffilterEntryNode_err = 0,
		e_ffilterEntryNode_reged,
		e_ffilterEntryNode_unreged
	} anos_ffilter_entry_node_status_t;

	/**
	 * @brief 帧过滤器返回结果
	 * @param e_ffilterReturn_err 过滤过程中发生错误(如数据包无效)
	 * @param e_ffilterReturn_true 帧匹配过滤条件
	 * @param e_ffilterReturn_fasle 帧不匹配过滤条件
	 * @note 用于表示帧过滤函数的执行结果,决定数据包的后续处理(如转发或丢弃).
	 */
	typedef enum
	{
		e_ffilterReturn_err = -1,
		e_ffilterReturn_fasle,
		e_ffilterReturn_true
	} anos_ffilter_return_t;

	/**
	 * @brief 帧过滤统计信息
	 * @param m_txNum 已传输的帧数量
	 * @param m_rxNum 已接收的帧数量
	 * @param m_ErrNum 错误帧数量(如格式错误或过滤失败)
	 * @param m_callbackNum 回调函数执行次数
	 * @note 用于记录帧过滤操作的统计数据,便于调试和性能分析.
	 */
	typedef struct
	{
		uint64_t m_txNum;
		uint64_t m_rxNum;
		uint64_t m_ErrNum;
		uint64_t m_callbackNum;
	} anos_ffilter_info_t;

	/**
	 * @brief 帧过滤函数指针类型
	 * @param f_pktd_ptr 指向数据包的指针(anos_pktd_t 结构)
	 * @return anos_ffilter_return_t 过滤结果 @anos_ffilter_return_t
	 * @note 该函数由用户实现,用于检查数据包是否符合过滤规则(如基于 MAC 地址 协议类型等).
	 */
	typedef anos_ffilter_return_t (*anos_ffilter_filter_fun_ptr)(anos_pktd_t *f_pktd_ptr);

	/**
	 * @brief 帧过滤器条目结构
	 * @param m_ffNode 过滤条目链表节点,用于加入服务或队列的过滤器链表
	 * @param m_ffInfo 过滤统计信息,记录传输 接收和错误统计
	 * @param m_filter_fun_ptr 过滤函数指针,指向用户定义的过滤逻辑
	 * @param m_srcSvcId 包源服务 ID,通常为过滤器服务或网卡服务
	 * @param m_dstSvcId 目标服务 ID,数据包过滤后转发到的服务
	 * @note 该结构定义了一个完整的帧过滤条目,通常嵌入在服务的私有数据中:
	 *       - 静态分配,生命周期与服务一致.
	 *       - 支持动态注册到包源服务(如网卡或包传输服务).
	 */
	typedef struct
	{
		anos_list_t m_ffNode;

		anos_ffilter_info_t m_ffInfo;
		anos_ffilter_filter_fun_ptr m_filter_fun_ptr; // 过滤函数
		uint16_t m_srcSvcId;						  // 包源 服务ID,此服务一般是过滤器服务
		uint16_t m_dstSvcId;						  // 包库 服务ID,此服务一般是过滤后的目的服务
	} anos_ffilter_entry_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_ffilter_entry_node_status_t anos_ffilter_get_entry_node_status(anos_ffilter_entry_t *f_ffilterEntry_ptr);
	extern anos_err_t anos_ffilter_init(anos_ffilter_entry_t *f_ffilterEntry_ptr);
	extern anos_err_t anos_ffilter_set(anos_ffilter_entry_t *f_ffilterEntry_ptr,
									   uint16_t f_srcSvcId,
									   uint16_t f_dstSvcId,
									   anos_ffilter_filter_fun_ptr f_ffilter_fun_ptr);
	extern anos_err_t anos_ffilter_clear(anos_ffilter_entry_t *f_ffilterEntry_ptr);
	extern anos_err_t anos_ffilter_reg_to(anos_ffilter_entry_t *f_ffilterEntry_ptr);
	extern anos_err_t anos_ffilter_unreg_from(anos_ffilter_entry_t *f_ffilterEntry_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSFFILTER_H_PROTECT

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
