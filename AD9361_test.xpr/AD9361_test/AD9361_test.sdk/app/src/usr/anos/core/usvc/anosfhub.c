//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-14 11:19:39
 * File Name: anosfhub.c
 * Module Name: ANOS Frame Hub
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-14
 * ------------------
 * Description:
 * ANOS 帧集线器相关 API 实现
 * 1. 服务初始化时必须初始化其集线器条目节点(如果存在)
 * 2. 服务逆初始化时必须清除其集线器条目节点(如果存在)
 * 3. 注册集线器条目前需完成配置(通过 anos_fhub_set)
 * 4. 使用流程:
 *    a. 声明帧集线器条目:anos_fhub_entry_t testEntry;
 *    b. 初始化条目:anos_fhub_init(&testEntry);
 *    c. 配置条目:anos_fhub_set(&testEntry, srcId, dstId);
 *    d. 注册条目:anos_fhub_reg_to(&testEntry);
 *    e. 注销条目:anos_fhub_unreg_from(&testEntry);
 *    f. 清除条目:anos_fhub_clear(&testEntry);
 *
 * @note 该文件实现了帧集线器的初始化 配置 注册 注销和清除功能:
 *       - 支持网卡服务(e_uSvcType_nic)和包传输服务(e_uSvcType_ethtrx).
 *       - 与帧过滤器逻辑互为逆操作,集线器从源服务收集数据包并转发到目标服务.
 *       - 使用临界区保护操作,确保线程安全.
 *       - 不建议在中断上下文调用,因日志输出可能不安全.
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anosfhub.h"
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
	 * @brief 获取帧集线器条目节点的状态
	 * @param f_fhubEntry_ptr 指向帧集线器条目的指针
	 * @return anos_fhub_entry_node_status_t 节点状态
	 *         - e_fhubEntryNode_err: 节点无效(如指针为空或链表指针错误)
	 *         - e_fhubEntryNode_reged: 节点已注册到目标服务
	 *         - e_fhubEntryNode_unreged: 节点未注册(浮动节点)
	 * @note 该函数检查集线器条目是否已加入目标服务的链表:
	 *       - 用于注册前验证条目状态,避免重复注册.
	 *       - 不建议在中断上下文调用,因日志输出可能不安全.
	 */
	anos_fhub_entry_node_status_t anos_fhub_get_entry_node_status(anos_fhub_entry_t *f_fhubEntry_ptr)
	{
		if (f_fhubEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_get_entry_node_status: Invalid\n\r");
			return e_fhubEntryNode_err;
		}

		if (f_fhubEntry_ptr->m_fhubNode.m_next_ptr == ANOS_NULL || f_fhubEntry_ptr->m_fhubNode.m_pre_ptr == ANOS_NULL)
		{
			return e_fhubEntryNode_err;
		}

		if (anos_list_is_float_node(&(f_fhubEntry_ptr->m_fhubNode)))
		{
			return e_fhubEntryNode_unreged;
		}

		return e_fhubEntryNode_reged;
	}

	/**
	 * @brief 初始化帧集线器条目
	 * @param f_fhubEntry_ptr 指向帧集线器条目的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 初始化成功
	 *         - ANOS_ERROR: 初始化失败(如指针为空)
	 * @note 该函数初始化集线器条目的统计信息 链表和服务 ID:
	 *       - 将统计计数清零,服务 ID 设置为无效值(0xffff).
	 *       - 初始化链表节点为浮动状态.
	 *       - 必须在配置和注册前调用.
	 */
	anos_err_t anos_fhub_init(anos_fhub_entry_t *f_fhubEntry_ptr)
	{
		if (f_fhubEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_init: Invalid Parameter\n\r");
			return ANOS_ERROR;
		}

		f_fhubEntry_ptr->m_fhubInfo.m_txNum = 0;
		f_fhubEntry_ptr->m_fhubInfo.m_ErrNum = 0;

		f_fhubEntry_ptr->m_srcSvcId = 0xffff;
		f_fhubEntry_ptr->m_dstSvcId = 0xffff;

		anos_list_init(&(f_fhubEntry_ptr->m_fhubNode));

		return ANOS_EOK;
	}

	/**
	 * @brief 配置帧集线器条目
	 * @param f_fhubEntry_ptr 指向帧集线器条目的指针
	 * @param f_srcSvcId 源服务 ID(如生成数据包的服务)
	 * @param f_dstSvcId 目标服务 ID(如执行发送的网卡服务)
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 配置成功
	 *         - ANOS_ERROR: 配置失败,可能原因包括:
	 *                       - f_fhubEntry_ptr 为空
	 *                       - 条目已注册(非浮动节点)
	 *                       - f_srcSvcId 或 f_dstSvcId 为广播 ID(0xffff)
	 * @note 该函数设置集线器条目的服务 ID:
	 *       - 仅对未注册的条目有效,需在 anos_fhub_init 后调用.
	 *       - 使用临界区保护,确保线程安全.
	 *       - 允许测试服务 ID(0),但会记录警告.
	 */
	anos_err_t anos_fhub_set(anos_fhub_entry_t *f_fhubEntry_ptr,
							 uint16_t f_srcSvcId,
							 uint16_t f_dstSvcId)
	{
		if (f_fhubEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_set: Invalid Parameter\n\r");
			return ANOS_ERROR;
		}

		if (anos_fhub_get_entry_node_status(f_fhubEntry_ptr) != e_fhubEntryNode_unreged)
		{
			LOCAL_PRINTF("ERR: fhub_set: Entry Already Registered\n\r");
			return ANOS_ERROR;
		}

		if (f_srcSvcId == 0xffff || f_dstSvcId == 0xffff)
		{
			LOCAL_PRINTF("ERR: fhub_set: Broadcast ID Not Permitted\n\r");
			return ANOS_ERROR;
		}

		if (f_srcSvcId == 0 || f_dstSvcId == 0)
		{
			LOCAL_PRINTF("CWR: fhub_set: Test Service ID Used\n\r");
		}

		_critical_sec_start();
		f_fhubEntry_ptr->m_srcSvcId = f_srcSvcId;
		f_fhubEntry_ptr->m_dstSvcId = f_dstSvcId;
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 清除帧集 line器条目
	 * @param f_fhubEntry_ptr 指向帧集线器条目的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 清除成功
	 *         - ANOS_ERROR: 清除失败,可能原因包括:
	 *                       - f_fhubEntry_ptr 为空
	 *                       - 条目已注册(需先注销)
	 * @note 该函数重置集线器条目到初始状态:
	 *       - 清零统计信息,重置服务 ID.
	 *       - 仅对未注册的条目有效,需在 anos_fhub_unreg_from 后调用.
	 *       - 使用临界区保护,确保线程安全.
	 */
	anos_err_t anos_fhub_clear(anos_fhub_entry_t *f_fhubEntry_ptr)
	{
		if (f_fhubEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_clear: Invalid Parameter\n\r");
			return ANOS_ERROR;
		}

		if (anos_fhub_get_entry_node_status(f_fhubEntry_ptr) != e_fhubEntryNode_unreged)
		{
			LOCAL_PRINTF("ERR: fhub_clear: Entry Busy\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		f_fhubEntry_ptr->m_fhubInfo.m_txNum = 0;
		f_fhubEntry_ptr->m_fhubInfo.m_ErrNum = 0;
		f_fhubEntry_ptr->m_srcSvcId = 0xffff;
		f_fhubEntry_ptr->m_dstSvcId = 0xffff;
		anos_list_init(&(f_fhubEntry_ptr->m_fhubNode));
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 向目标服务注册帧集线器条目
	 * @param f_fhubEntry_ptr 指向帧集线器条目的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 注册成功
	 *         - ANOS_ERROR: 注册失败,可能原因包括:
	 *                       - f_fhubEntry_ptr 为空或未初始化
	 *                       - m_srcSvcId 或 m_dstSvcId 无效(0xffff)
	 *                       - 条目已注册
	 *                       - 全局服务哈希表未初始化
	 *                       - 目标服务未找到或未处于 running/starting 状态
	 *                       - 集线条目已在目标服务的集线链表中
	 *                       - 服务类型不支持(非 e_uSvcType_nic 或 e_uSvcType_ethtrx)
	 * @note 该函数将集线器条目注册到目标服务(如网卡或包传输服务):
	 *       - 支持从源服务收集数据包并转发到目标服务.
	 *       - 仅对未注册的条目有效,且目标服务需处于 running 或 starting 状态.
	 *       - 使用临界区保护,确保线程安全.
	 *       - 不建议在中断上下文调用,因日志输出可能不安全.
	 */
	anos_err_t anos_fhub_reg_to(anos_fhub_entry_t *f_fhubEntry_ptr)
	{
		anos_usvcd_t *dstSvc_ptr;

		if (f_fhubEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_reg_to: Invalid Parameter\n\r");
			return ANOS_ERROR;
		}

		if (f_fhubEntry_ptr->m_srcSvcId == 0xffff || f_fhubEntry_ptr->m_dstSvcId == 0xffff)
		{
			LOCAL_PRINTF("ERR: fhub_reg_to: Entry Not Initialized\n\r");
			return ANOS_ERROR;
		}

		if (f_fhubEntry_ptr->m_srcSvcId == 0 || f_fhubEntry_ptr->m_dstSvcId == 0)
		{
			LOCAL_PRINTF("CWR: fhub_reg_to: Test Service ID Used\n\r");
		}

		if (anos_fhub_get_entry_node_status(f_fhubEntry_ptr) != e_fhubEntryNode_unreged)
		{
			LOCAL_PRINTF("ERR: fhub_reg_to: Entry Already Registered\n\r");
			return ANOS_ERROR;
		}

		if (g_anos_usvc_ht_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_reg_to: Global Service Hash Table Not Initialized\n\r");
			return ANOS_ERROR;
		}

		dstSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, f_fhubEntry_ptr->m_dstSvcId);
		if (dstSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_reg_to: Target Service Not Found\n\r");
			return ANOS_ERROR;
		}

		/* 根据目标服务类型添加集线器条目 */
		_critical_sec_start();
		if (dstSvc_ptr->m_uSvcInfo.m_uSvcStatus != e_uSvcStatus_running &&
			dstSvc_ptr->m_uSvcInfo.m_uSvcStatus != e_uSvcStatus_starting)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: fhub_reg_to: Target Service Not Available\n\r");
			return ANOS_ERROR;
		}

		switch (dstSvc_ptr->m_uSvcType)
		{
		case e_uSvcType_nic:
		{
			if (-1 != anos_list_find_node(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode)))
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: fhub_reg_to: nic: Entry Already Registered\n\r");
				return ANOS_ERROR;
			}
			anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode));
			break;
		}
		case e_uSvcType_ethtrx:
		{
			if (-1 != anos_list_find_node(&(dstSvc_ptr->mu_uSvcPrv.m_pkttrx.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode)))
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: fhub_reg_to: pkttrx: Entry Already Registered\n\r");
				return ANOS_ERROR;
			}
			anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_pkttrx.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode));
			break;
		}
		case e_uSvcType_hatrx:{
			if (-1 != anos_list_find_node(&(dstSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode)))
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: fhub_reg_to: ha_pkttrx: Entry Already Registered\n\r");
				return ANOS_ERROR;
			}
			anos_list_add_tail(&(dstSvc_ptr->mu_uSvcPrv.m_ha_pkttrx.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode));
			break;
		}

		default:
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: fhub_reg_to: Unsupported Service Type\n\r");
			return ANOS_ERROR;
		}
		}
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 从目标服务注销帧集线器条目
	 * @param f_fhubEntry_ptr 指向帧集线器条目的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 注销成功
	 *         - ANOS_ERROR: 注销失败,可能原因包括:
	 *                       - f_fhubEntry_ptr 为空
	 *                       - 条目未注册
	 *                       - 全局服务哈希表未初始化
	 *                       - 目标服务未找到
	 *                       - 集线条目不在目标服务的集线链表中
	 *                       - 服务类型不支持(非 e_uSvcType_nic 或 e_uSvcType_ethtrx)
	 * @note 该函数从目标服务移除集线器条目,停止数据包转发:
	 *       - 检查目标服务的集线链表,删除条目节点.
	 *       - 使用临界区保护,确保线程安全.
	 *       - 不建议在中断上下文调用,因日志输出可能不安全.
	 */
	anos_err_t anos_fhub_unreg_from(anos_fhub_entry_t *f_fhubEntry_ptr)
	{
		anos_usvcd_t *dstSvc_ptr;

		if (f_fhubEntry_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_unreg_from: Invalid Parameter\n\r");
			return ANOS_ERROR;
		}

		if (anos_fhub_get_entry_node_status(f_fhubEntry_ptr) != e_fhubEntryNode_reged)
		{
			LOCAL_PRINTF("ERR: fhub_unreg_from: Entry Not Registered\n\r");
			return ANOS_ERROR;
		}

		if (g_anos_usvc_ht_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_unreg_from: Global Service Hash Table Not Initialized\n\r");
			return ANOS_ERROR;
		}

		dstSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, f_fhubEntry_ptr->m_dstSvcId);
		if (dstSvc_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: fhub_unreg_from: Target Service Not Found\n\r");
			return ANOS_ERROR;
		}

		/* 从目标服务的集线器条目链表中删除 */
		_critical_sec_start();
		switch (dstSvc_ptr->m_uSvcType)
		{
		case e_uSvcType_nic:
		{
			if (-1 == anos_list_find_node(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode)))
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: fhub_unreg_from: nic: Entry Not Found\n\r");
				return ANOS_ERROR;
			}
			anos_list_del(&(dstSvc_ptr->mu_uSvcPrv.m_nic.m_fhEntryListFromUsr), &(f_fhubEntry_ptr->m_fhubNode));
			break;
		}
		case e_uSvcType_ethtrx:
		{
			_critical_sec_end();
			//* 此类型的服务直接接管队列,不需要注册集线器条目
			LOCAL_PRINTF("ERR: fhub_unreg_from: Unsupported Service Type [e_uSvcType_ethtrx]\n\r");
			return ANOS_ERROR;
		}
		default:
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: fhub_unreg_from: Unsupported Service Type\n\r");
			return ANOS_ERROR;
		}
		}
		_critical_sec_end();

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
