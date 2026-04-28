//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-12 10:32:08
 * File Name: anosffilter.c
 * Module Name: ANOS Frame Filter
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-12
 * ------------------
 * Description:
 * 帧过滤器的注册等API实现
 * 1. 服务初始化时记得初始化自己的过滤器条目节点(如果有的话)
 * 2. 服务逆初始化时记得逆初始化自己的过滤器条目节点(如果有的话)
 * 3. 每次注册过滤器条目时需要先配置完成
 * 4. 使用流程:
 *    a. 声明帧过滤器条目:anos_ffilter_entry_t testEntry;
 *    b. 初始化条目:anos_ffilter_init(&testEntry);
 *    c. 配置条目:anos_ffilter_set(&testEntry, srcId, dstId, filter_fun);
 *    d. 注册条目:anos_ffilter_reg_to(&testEntry);
 *    e. 注销条目:anos_ffilter_unreg_from(&testEntry);
 *    f. 清除条目:anos_ffilter_clear(&testEntry);
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anosdef.h"
#include "anosffilter.h"
#include "anosusvc.h"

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
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 获取帧过滤器条目节点的状态
	 * @param f_ffilterEntry_ptr 指向帧过滤器条目的指针
	 * @return anos_ffilter_entry_node_status_t 节点状态
	 *         - e_ffilterEntryNode_err: 节点无效(如指针为空或链表指针错误)
	 *         - e_ffilterEntryNode_reged: 节点已注册到服务或队列
	 *         - e_ffilterEntryNode_unreged: 节点未注册(浮动节点)
	 * @note 该函数检查过滤器条目是否已加入链表:
	 *       - 用于注册前验证条目状态,避免重复注册.
	 */
	anos_ffilter_entry_node_status_t anos_ffilter_get_entry_node_status(anos_ffilter_entry_t *f_ffilterEntry_ptr)
	{
		if (f_ffilterEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_get_entry_node_status Invalid\n\r");
			return e_ffilterEntryNode_err;
		}

		if (f_ffilterEntry_ptr->m_ffNode.m_next_ptr == ANOS_NULL || f_ffilterEntry_ptr->m_ffNode.m_pre_ptr == ANOS_NULL)
		{
			return e_ffilterEntryNode_err;
		}

		if (anos_list_is_float_node(&(f_ffilterEntry_ptr->m_ffNode)))
		{
			return e_ffilterEntryNode_unreged;
		}

		return e_ffilterEntryNode_reged;
	}

	/**
	 * @brief 初始化帧过滤器条目
	 * @param f_ffilterEntry_ptr 指向帧过滤器条目的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 初始化成功
	 *         - ANOS_ERROR: 初始化失败(如指针为空)
	 * @note 该函数初始化过滤器条目的统计信息 链表和服务 ID:
	 *       - 将统计计数清零,服务 ID 设置为无效值(0xffff).
	 *       - 初始化链表节点为浮动状态.
	 *       - 必须在配置和注册前调用.
	 */
	anos_err_t anos_ffilter_init(anos_ffilter_entry_t *f_ffilterEntry_ptr)
	{
		if (f_ffilterEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_init Invalid\n\r");
			return ANOS_ERROR;
		}
		f_ffilterEntry_ptr->m_ffInfo.m_txNum = 0;
		f_ffilterEntry_ptr->m_ffInfo.m_rxNum = 0;
		f_ffilterEntry_ptr->m_ffInfo.m_ErrNum = 0;
		f_ffilterEntry_ptr->m_ffInfo.m_callbackNum = 0;

		f_ffilterEntry_ptr->m_srcSvcId = 0xffff;
		f_ffilterEntry_ptr->m_dstSvcId = 0xffff;

		anos_list_init(&(f_ffilterEntry_ptr->m_ffNode));

		f_ffilterEntry_ptr->m_filter_fun_ptr = ANOS_NULL;

		return ANOS_EOK;
	}

	/**
	 * @brief 配置帧过滤器条目
	 * @param f_ffilterEntry_ptr 指向帧过滤器条目的指针
	 * @param f_srcSvcId 包源服务 ID(如网卡服务或包传输服务)
	 * @param f_dstSvcId 目标服务 ID(数据包过滤后转发到的服务)
	 * @param f_ffilter_fun_ptr 过滤函数指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 配置成功
	 *         - ANOS_ERROR: 配置失败,可能原因包括:
	 *                       - f_ffilterEntry_ptr 或 f_ffilter_fun_ptr 为空
	 *                       - 条目已注册(非浮动节点)
	 *                       - f_srcSvcId 或 f_dstSvcId 为广播 ID(0xffff)
	 * @note 该函数设置过滤器条目的服务 ID 和过滤函数:
	 *       - 仅对未注册的条目有效,需在 anos_ffilter_init 后调用.
	 *       - 使用临界区保护,确保线程安全.
	 *       - 允许测试服务 ID(0),但会记录警告.
	 */
	anos_err_t anos_ffilter_set(anos_ffilter_entry_t *f_ffilterEntry_ptr,
								uint16_t f_srcSvcId,
								uint16_t f_dstSvcId,
								anos_ffilter_filter_fun_ptr f_ffilter_fun_ptr)
	{
		if (f_ffilterEntry_ptr == ANOS_NULL || f_ffilter_fun_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_set Invalid\n\r");
			return ANOS_ERROR;
		}

		if (anos_ffilter_get_entry_node_status(f_ffilterEntry_ptr) != e_ffilterEntryNode_unreged)
		{
			// 只可以设置未注册节点
			LOCAL_PRINTF("ERR: ffilter_set Entry Invalid\n\r");
			return ANOS_ERROR;
		}

		if (f_srcSvcId == 0xffff || f_dstSvcId == 0xffff)
		{
			LOCAL_PRINTF("ERR: ffilter_set Broadcast ID Not Permit\n\r");
			return ANOS_ERROR;
		}

		if (f_srcSvcId == 0 || f_dstSvcId == 0)
		{
			LOCAL_PRINTF("CWR: ffilter_set Test Svc Used\n\r");
		}

		_critical_sec_start();
		f_ffilterEntry_ptr->m_srcSvcId = f_srcSvcId;
		f_ffilterEntry_ptr->m_dstSvcId = f_dstSvcId;
		f_ffilterEntry_ptr->m_filter_fun_ptr = f_ffilter_fun_ptr;
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 清除帧过滤器条目
	 * @param f_ffilterEntry_ptr 指向帧过滤器条目的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 清除成功
	 *         - ANOS_ERROR: 清除失败,可能原因包括:
	 *                       - f_ffilterEntry_ptr 为空
	 *                       - 条目已注册(需先注销)
	 * @note 该函数重置过滤器条目到初始状态:
	 *       - 清零统计信息,重置服务 ID 和过滤函数.
	 *       - 仅对未注册的条目有效,需在 anos_ffilter_unreg_from 后调用.
	 *       - 使用临界区保护,确保线程安全.
	 */
	anos_err_t anos_ffilter_clear(anos_ffilter_entry_t *f_ffilterEntry_ptr)
	{
		if (f_ffilterEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_clear Invalid\n\r");
			return ANOS_ERROR;
		}

		if (anos_ffilter_get_entry_node_status(f_ffilterEntry_ptr) != e_ffilterEntryNode_unreged)
		{
			// 如果是已经注册过的条目必须先取消注册再删除
			LOCAL_PRINTF("ERR: ffilter_clear Entry Busy Error\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		f_ffilterEntry_ptr->m_ffInfo.m_txNum = 0;
		f_ffilterEntry_ptr->m_ffInfo.m_rxNum = 0;
		f_ffilterEntry_ptr->m_ffInfo.m_ErrNum = 0;
		f_ffilterEntry_ptr->m_ffInfo.m_callbackNum = 0;
		f_ffilterEntry_ptr->m_srcSvcId = 0xffff;
		f_ffilterEntry_ptr->m_dstSvcId = 0xffff;
		anos_list_init(&(f_ffilterEntry_ptr->m_ffNode));
		f_ffilterEntry_ptr->m_filter_fun_ptr = ANOS_NULL;
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 向包源服务注册帧过滤器条目
	 * @param f_ffilterEntry_ptr 指向帧过滤器条目的指针,包含过滤规则和回调函数
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 注册成功
	 *         - ANOS_ERROR: 注册失败,可能原因包括:
	 *                       - f_ffilterEntry_ptr 为空或未初始化
	 *                       - m_srcSvcId 或 m_dstSvcId 无效(0xffff)
	 *                       - 条目已注册或过滤函数为空
	 *                       - 包源服务未找到或未处于 running/starting 状态
	 *                       - 过滤条目已在待匹配或已匹配链表中
	 *                       - 服务类型不支持
	 * @note 该函数将过滤器条目注册到包源服务(如网卡或包传输服务):
	 *       - 支持动态添加过滤规则,用于数据包的匹配和分发.
	 *       - 仅对未注册的条目有效,且包源服务需处于 running 或 starting 状态.
	 *       - 使用临界区保护,确保线程安全.
	 */
	anos_err_t anos_ffilter_reg_to(anos_ffilter_entry_t *f_ffilterEntry_ptr)
	{

		anos_usvcd_t *srcSvc_ptr;

		if (f_ffilterEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_reg_to Invalid\n\r");
			return ANOS_ERROR;
		}

		if (f_ffilterEntry_ptr->m_srcSvcId == 0xffff || f_ffilterEntry_ptr->m_dstSvcId == 0xffff)
		{
			LOCAL_PRINTF("ERR: ffilter_reg_to Entry No Init\n\r");
			return ANOS_ERROR;
		}

		if (f_ffilterEntry_ptr->m_srcSvcId == 0 || f_ffilterEntry_ptr->m_dstSvcId == 0)
		{
			LOCAL_PRINTF("CWR: ffilter_reg_to Test Svc Used\n\r");
		}

		if (anos_ffilter_get_entry_node_status(f_ffilterEntry_ptr) != e_ffilterEntryNode_unreged ||
			f_ffilterEntry_ptr->m_filter_fun_ptr == ANOS_NULL)
		{
			// 仅有未注册条目才可注册,大概率是过滤条目未初始化
			LOCAL_PRINTF("ERR: ffilter_reg_to : Entry Invalid\n\r");
			return ANOS_ERROR;
		}

		if (g_anos_usvc_ht_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_reg_to g_anos_usvc_ht_ptr Invalid\n\r");
			return ANOS_ERROR;
		}

		srcSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, f_ffilterEntry_ptr->m_srcSvcId);
		if (srcSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_reg_to : Src Svc Not Found Invalid\n\r");
			return ANOS_ERROR;
		}

		//* 根据包库服务类型向包源服务添加过滤器条目
		_critical_sec_start();
		// 要求包源服务已经running/staring才可以注册
		if (srcSvc_ptr->m_uSvcInfo.m_uSvcStatus != e_uSvcStatus_running &&
			srcSvc_ptr->m_uSvcInfo.m_uSvcStatus != e_uSvcStatus_starting)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: ffilter_reg_to : Tar Svc Not Avaiable\n\r");
			return ANOS_ERROR;
		}

		switch (srcSvc_ptr->m_uSvcType)
		{
		case e_uSvcType_nic:
		{
			if ((-1 != anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryWaitMatchListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))) ||
				(-1 != anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryMatchedListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))))
			{
				_critical_sec_end();
				LOCAL_PRINTF("CWR: ffilter_reg_to : nic: Readd FFilter Entry\n\r");
				return ANOS_ERROR;
			}
			anos_list_add_tail(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryWaitMatchListFromUsr),
							   &(f_ffilterEntry_ptr->m_ffNode));
			break;
		}
		case e_uSvcType_ethtrx:
		{
			if ((-1 != anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryWaitMatchListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))) ||
				(-1 != anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryMatchedListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))))
			{
				_critical_sec_end();
				LOCAL_PRINTF("CWR: ffilter_reg_to : pkttrx: Readd FFilter Entry\n\r");
				return ANOS_ERROR;
			}
			anos_list_add_tail(&(srcSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryWaitMatchListFromUsr),
							   &(f_ffilterEntry_ptr->m_ffNode));
			break;
		}
		case e_uSvcType_hatrx:
		{
			if ((-1 != anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_ffEntryWaitMatchListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))) ||
				(-1 != anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_ffEntryMatchedListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))))
			{
				_critical_sec_end();
				LOCAL_PRINTF("CWR: ffilter_reg_to : ha_pkttrx: Readd FFilter Entry\n\r");
				return ANOS_ERROR;
			}
			anos_list_add_tail(&(srcSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_ffEntryWaitMatchListFromUsr),
							   &(f_ffilterEntry_ptr->m_ffNode));
			break;
		}

		// case other:{break;}
		default:
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: ffilter_reg_to : Unsupported Svc Type\n\r");
			return ANOS_ERROR;
			break;
		}
		}
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 从包源服务注销帧过滤器条目
	 * @param f_ffilterEntry_ptr 指向帧过滤器条目的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 注销成功
	 *         - ANOS_ERROR: 注销失败,可能原因包括:
	 *                       - f_ffilterEntry_ptr 为空
	 *                       - 条目未注册
	 *                       - 包源服务未找到
	 *                       - 过滤条目不在待匹配或已匹配链表中
	 *                       - 服务类型不支持
	 * @note 该函数从包源服务移除过滤器条目,停止数据包过滤:
	 *       - 检查待匹配和已匹配链表,删除条目节点.
	 *       - 使用临界区保护,确保线程安全.
	 */
	extern anos_err_t anos_ffilter_unreg_from(anos_ffilter_entry_t *f_ffilterEntry_ptr)
	{
		anos_usvcd_t *srcSvc_ptr;

		if (f_ffilterEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_unreg_from Invalid\n\r");
			return ANOS_ERROR;
		}

		if (anos_ffilter_get_entry_node_status(f_ffilterEntry_ptr) != e_ffilterEntryNode_reged)
		{
			LOCAL_PRINTF("ERR: ffilter_unreg_from Entry Unreged\n\r");
			return ANOS_ERROR;
		}

		if (g_anos_usvc_ht_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_unreg_from g_anos_usvc_ht_ptr Invalid\n\r");
			return ANOS_ERROR;
		}

		srcSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, f_ffilterEntry_ptr->m_srcSvcId);
		if (srcSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ffilter_unreg_from Src Svc Not Found Invalid\n\r");
			return ANOS_ERROR;
		}

		//* 在包源服务过滤器条目内查找并删除之(注意要查找两个链表)
		_critical_sec_start();
		switch (srcSvc_ptr->m_uSvcType)
		{
		case e_uSvcType_nic:
		{
			if ((-1 == anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryWaitMatchListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))) &&
				(-1 == anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryMatchedListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))))
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: ffilter_unreg_from : nic: FFilter Entry Not Found\n\r");
				return ANOS_ERROR;
			}
			anos_list_del(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryWaitMatchListFromUsr),
						  &(f_ffilterEntry_ptr->m_ffNode));
			anos_list_del(&(srcSvc_ptr->mu_uSvcPrv.m_nic.m_ffEntryMatchedListFromUsr),
						  &(f_ffilterEntry_ptr->m_ffNode));
			break;
		}
		case e_uSvcType_ethtrx:
		{
			if ((-1 == anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryWaitMatchListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))) &&
				(-1 == anos_list_find_node(&(srcSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryMatchedListFromUsr), &(f_ffilterEntry_ptr->m_ffNode))))
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: ffilter_unreg_from : pkttrx: FFilter Entry Not Found\n\r");
				return ANOS_ERROR;
			}
			anos_list_del(&(srcSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryWaitMatchListFromUsr),
						  &(f_ffilterEntry_ptr->m_ffNode));
			anos_list_del(&(srcSvc_ptr->mu_uSvcPrv.m_pkttrx.m_ffEntryMatchedListFromUsr),
						  &(f_ffilterEntry_ptr->m_ffNode));
			break;
		}
		// case other:{break;}
		default:
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: ffilter_unreg_from : Unsupported Svc Type\n\r");
			return ANOS_ERROR;
			break;
		}
		}
		_critical_sec_end();

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
