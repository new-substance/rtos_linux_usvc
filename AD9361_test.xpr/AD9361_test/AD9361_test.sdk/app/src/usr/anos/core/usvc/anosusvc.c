//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-28 19:54:43
 * File Name: anosusvc.c
 * Module Name: anos u service
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-28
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
#include "anosusvc.h"
#include "anoshash_ex.h"
#include "anosmsg.h"
#include "anostask.h"
#include "anostw.h"
#include "anostminfo.h"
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/**
	 * @brief ANOS 内核微服务哈希表
	 * @note 键为微服务ID-值为微服务控制描述符指针
	 */
	anos_hash_table_t *g_anos_usvc_ht_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void _usvc_send_num_add(anos_usvcd_t *f_usvcd_ptr);
	static void _usvc_send_num_clear(anos_usvcd_t *f_usvcd_ptr);
	static void _usvc_recv_num_add(anos_usvcd_t *f_usvcd_ptr);
	static void _usvc_recv_num_clear(anos_usvcd_t *f_usvcd_ptr);
	static void _usvc_err_num_add(anos_usvcd_t *f_usvcd_ptr);
	static void _usvc_err_num_clear(anos_usvcd_t *f_usvcd_ptr);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 服务发送计数增加
	 */
	static void _usvc_send_num_add(anos_usvcd_t *f_usvcd_ptr)
	{
		_critical_sec_start();
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgSendNum++;
		_critical_sec_end();
	}
	/**
	 * @brief 服务发送计数清零
	 */
	static void _usvc_send_num_clear(anos_usvcd_t *f_usvcd_ptr)
	{
		_critical_sec_start();
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgSendNum = 0;
		_critical_sec_end();
	}

	/**
	 * @brief 服务接收计数增加
	 */
	static void _usvc_recv_num_add(anos_usvcd_t *f_usvcd_ptr)
	{
		_critical_sec_start();
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgRecvNum++;
		_critical_sec_end();
	}

	/**
	 * @brief 服务接收计数清零
	 */
	static void _usvc_recv_num_clear(anos_usvcd_t *f_usvcd_ptr)
	{
		_critical_sec_start();
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgRecvNum = 0;
		_critical_sec_end();
	}

	/**
	 * @brief 服错误计数增加
	 */
	static void _usvc_err_num_add(anos_usvcd_t *f_usvcd_ptr)
	{
		_critical_sec_start();
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgErrNum++;
		_critical_sec_end();
	}

	/**
	 * @brief 服错误计数清零
	 */
	static void _usvc_err_num_clear(anos_usvcd_t *f_usvcd_ptr)
	{
		_critical_sec_start();
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgErrNum = 0;
		_critical_sec_end();
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化 ANOS 微服务组件
	 * @return anos_err_t 返回初始化操作的结果:
	 *         - ANOS_EOK: 初始化成功
	 *         - ANOS_ERROR: 初始化失败
	 * @note 会创建 ANOS 内核微服务哈希表和用户微服务哈希表；
	 *       - //! 也会初始化微服务消息处理任务
	 * @details 本函数用于初始化 ANOS 微服务模块,具体包括:
	 *          - 创建内核微服务哈希表(g_anos_usvc_ht_ptr)容量为 128,使用模运算哈希函数；
	 *          - 初始化消息处理任务,用于支持微服务间的消息通信.
	 *          若任一初始化步骤失败,返回 ANOS_ERROR.
	 */
	anos_err_t ANOS_USvc_Init(void)
	{
		anos_err_t r;

		//* 创建内核服务哈希表
		g_anos_usvc_ht_ptr = anos_hash_table_create(128,
													anos_hash_ex_modular_u16,
													anos_hash_ex_keycmp_u16,
													ANOS_NULL,
													ANOS_NULL);
		if (g_anos_usvc_ht_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Init Hash Creat Error\n\r");
			return ANOS_ERROR;
		}

		//* 消息处理任务初始化
		r = _anos_msg_init();
		if (r != ANOS_EOK)
		{
			return ANOS_ERROR;
			LOCAL_PRINTF("ERR: USvc Msg Init Error\n\r");
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 在哈希表中查找微服务描述符
	 * @details 根据微服务描述符中的服务 ID(m_uSvcId)查找全局哈希表 g_anos_usvc_ht_ptr,
	 *          返回对应的微服务描述符指针.操作受临界区保护,确保线程安全.
	 *
	 * @param f_hashTable_ptr   哈希表指针,类型为 anos_hash_table_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的哈希表(如 g_anos_usvc_ht_ptr)
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_usvcd_ptr       微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 包含有效 m_uSvcId 的服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_usvcd_t*
	 *         - \b 非 NULL: 找到的微服务描述符指针
	 *         - \b ANOS_NULL: 未找到或参数无效
	 *
	 * @note - 带有临界区保护(_critical_sec_start/end),确保查找操作的线程安全.
	 *       - 未找到服务不视为错误,直接返回 ANOS_NULL,适用于查重场景(如 ANOS_USvc_Reg).
	 *       - 依赖 anos_hash_table_find 的正确性和键值类型(m_uSvcId 作为键).
	 *       - 调用者需确保 f_hashTable_ptr 和 f_usvcd_ptr 非空,以及 m_uSvcId 已赋值.
	 *
	 * @see anos_hash_table_find, ANOS_USvc_Reg, anos_usvcd_t
	 */
	anos_usvcd_t *ANOS_USvc_Hash_Find(anos_hash_table_t *f_hashTable_ptr, anos_usvcd_t *f_usvcd_ptr)
	{
		anos_usvcd_t *r_uSvc_ptr = ANOS_NULL;

		if (f_hashTable_ptr == ANOS_NULL || f_usvcd_ptr == ANOS_NULL)
		{
			// LOCAL_PRINTF("ERR: USvc_Hash_Find Invalid\n\r");
			return ANOS_NULL;
		}

		_critical_sec_start();
		r_uSvc_ptr = (anos_usvcd_t *)anos_hash_table_find(f_hashTable_ptr, &(f_usvcd_ptr->m_uSvcId));
		_critical_sec_end();

		if (r_uSvc_ptr == ANOS_NULL)
		{
			// 没找到则直接返回,不用报错
			// LOCAL_PRINTF("WAR: USvc_Hash_Find Error\n\r");
			return ANOS_NULL;
		}
		return r_uSvc_ptr;
	}

	/**
	 * @brief 在哈希表中通过服务ID查找微服务描述符
	 * @details 根据提供的服务ID (f_usvcID) 查找全局哈希表 g_anos_usvc_ht_ptr,
	 *          返回对应的微服务描述符指针.操作受临界区保护,确保线程安全.
	 *
	 * @param f_hashTable_ptr   哈希表指针,类型为 anos_hash_table_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的哈希表(如 g_anos_usvc_ht_ptr)
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_usvcID          微服务ID,类型为 uint16_t
	 *        有效参数:
	 *        - \b 任意有效的 uint16_t 值: 用于查找的服务ID
	 * @return anos_usvcd_t*
	 *         - \b 非 NULL: 找到的微服务描述符指针
	 *         - \b ANOS_NULL: 未找到或参数无效
	 *
	 * @note - 带有临界区保护 (_critical_sec_start/end),确保查找操作的线程安全.
	 *       - 未找到服务不视为错误,直接返回 ANOS_NULL,适用于查重或验证场景.
	 *       - 依赖 anos_hash_table_find 的正确性和键值类型 (f_usvcID 作为键).
	 *       - 调用者需确保 f_hashTable_ptr 非空.
	 *
	 * @see anos_hash_table_find, ANOS_USvc_Hash_Find, anos_usvcd_t
	 */
	anos_usvcd_t *ANOS_USvc_Hash_Find_ID(anos_hash_table_t *f_hashTable_ptr, uint16_t f_usvcID)
	{
		anos_usvcd_t *r_uSvc_ptr = ANOS_NULL;

		if (f_hashTable_ptr == ANOS_NULL)
		{
			// LOCAL_PRINTF("ERR: USvc_Hash_Find Invalid\n\r");
			return ANOS_NULL;
		}

		if (f_usvcID == 0xffff)
		{
			LOCAL_PRINTF("ERR: ANOS_USvc_Hash_Find_ID Invalid ID[0xffff].\n\r");
			return ANOS_NULL;
		}

		_critical_sec_start();
		r_uSvc_ptr = (anos_usvcd_t *)anos_hash_table_find(f_hashTable_ptr, &f_usvcID);
		_critical_sec_end();

		if (r_uSvc_ptr == ANOS_NULL)
		{
			// 没找到则直接返回,不用报错
			// LOCAL_PRINTF("WAR: USvc_Hash_Find Error\n\r");
			return ANOS_NULL;
		}
		return r_uSvc_ptr;
	}

	/**
	 * @brief 将微服务描述符添加到哈希表
	 * @details 使用微服务描述符中的服务 ID(m_uSvcId)作为键,将描述符添加到全局哈希表 g_anos_usvc_ht_ptr.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_hashTable_ptr   哈希表指针,类型为 anos_hash_table_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的哈希表(如 g_anos_usvc_ht_ptr)
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_usvcd_ptr       微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 包含有效 m_uSvcId 的服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 添加成功
	 *         - \b ANOS_ERROR: 参数无效或哈希表添加失败(如键冲突 内存不足)
	 *
	 * @note - 带有临界区保护(_critical_sec_start/end),确保添加操作的线程安全.
	 *       - 失败时打印错误信息,具体原因依赖 anos_hash_table_add 的实现.
	 *       - 依赖 anos_hash_table_add 的正确性和键值类型(m_uSvcId 作为键,f_usvcd_ptr 作为值).
	 *       - 调用者需确保 f_hashTable_ptr 和 f_usvcd_ptr 非空,以及 m_uSvcId 已赋值.
	 *       - 添加失败不清理 f_usvcd_ptr,调用者需负责处理(如在 ANOS_USvc_Reg 中).
	 *
	 * @see anos_hash_table_add, ANOS_USvc_Reg, anos_usvcd_t
	 */
	anos_err_t ANOS_USvc_Hash_Add(anos_hash_table_t *f_hashTable_ptr, anos_usvcd_t *f_usvcd_ptr)
	{
		anos_err_t r;

		if (f_hashTable_ptr == ANOS_NULL || f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Hash_Add Invalid\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = anos_hash_table_add(f_hashTable_ptr, &(f_usvcd_ptr->m_uSvcId), f_usvcd_ptr);
		_critical_sec_end();

		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: USvc_Hash_Add Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 注册微服务基本信息
	 * @details 初始化微服务描述符并将其添加到全局哈希表 g_anos_usvc_ht_ptr,用于服务管理和消息传递.
	 *          设置服务名称 ID 版本 类型 组 ID 初始化/逆初始化函数 消息处理函数等.
	 *          本函数仅完成基本注册,需后续调用特定服务类型注册函数(如 ANOS_USvc_NIC_Reg)以完成私有初始化.
	 *
	 * @param f_usvcd_ptr             微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效服务结构体
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_uSvcName             微服务名称,固定长度数组
	 *        有效参数:
	 *        - \b 非 NULL: 长度不超过 ANOS_USVC_NAME_MAXLEN(含结尾 \0)的字符串
	 * @param f_uSvcId               微服务唯一 ID,16 位无符号整数,用作哈希键
	 *        有效参数:
	 *        - \b 0x0000-0xFF00: 用户定义的唯一 ID
	 *        - \b 0xFFFF: 无效(保留)
	 *        - \b > 0xFF00: 不推荐(警告)
	 * @param f_uSvcVer              微服务版本号,16 位无符号整数
	 *        有效参数:
	 *        - \b 任意值: 用户定义
	 * @param f_uSvcType             微服务类型,决定操作和参数,类型为 anos_usvc_type_t
	 *        有效值:
	 *        - \b e_uSvcType_none 无类型,占位符
	 *        - \b e_uSvcType_nic 网卡类型,支持以太网和混合接入网卡设备
	 *        - \b e_uSvcType_ethtrx 包收发处理类型,接管混合接入或以太网的硬件发送和接收
	 *        - \b e_uSvcType_ipfwd IP转发类型,支持IP数据包转发功能
	 *        - \b e_uSvcType_hamac 混合接入MAC层处理类型,处理混合接入的MAC层功能
	 *        - ////\b e_uSvcType_transApp 传输层应用类型,支持传输层协议(如TCP/UDP)的应用
	 *        - ////\b e_uSvcType_netApp 网络层应用类型,支持网络层协议(如IP)的应用
	 *        - ////\b e_uSvcType_macApp MAC层应用类型,支持MAC层协议的应用程序
	 *        - ////\b e_uSvcType_phyApp PHY层应用类型,支持物理层协议的应用程序
	 *        - \b e_uSvcType_dbg 调试类型,用于调试和诊断功能
	 * @param f_uSvcGroup0           组播组 0 标识,4 位掩码,范围 0-14
	 *        有效参数:
	 *        - \b 0-14: 有效组 ID
	 *        - \b ANOS_MSG_GID0_MASK: 无效(广播保留)
	 * @param f_uSvcGroup1           组播组 1 标识,12 位掩码,范围 0-8190
	 *        有效参数:
	 *        - \b 0-8190: 有效组 ID
	 *        - \b ANOS_MSG_GID1_MASK: 无效(广播保留)
	 * @param f_uSvcGroup2           组播组 2 标识,16 位掩码,范围 0-65534
	 *        有效参数:
	 *        - \b 0-65534: 有效组 ID
	 *        - \b ANOS_MSG_GID2_MASK: 无效(广播保留)
	 * @param f_uSvcInit_fun_ptr     初始化函数指针,服务启动时调用
	 *        有效参数:
	 *        - \b 非 NULL: 有效函数指针
	 *        - \b NULL: 无初始化函数
	 * @param f_uSvcInitPara_ptr     初始化函数参数指针
	 *        有效参数:
	 *        - \b 任意: 用户定义,NULL 表示无参数
	 * @param f_uSvcDeinit_fun_ptr   逆初始化函数指针,服务关闭时调用
	 *        有效参数:
	 *        - \b 非 NULL: 有效函数指针
	 *        - \b NULL: 无逆初始化函数
	 * @param f_uSvcDeinitPara_ptr   逆初始化函数参数指针
	 *        有效参数:
	 *        - \b 任意: 用户定义,NULL 表示无参数
	 * @param f_uSvcMsgProc_fun_ptr  消息处理函数指针,类型为 anos_msg_proc_fun_ptr
	 *        有效参数:
	 *        - \b 非 NULL: 有效函数指针
	 *        - \b NULL: 无消息处理函数
	 * @param f_uSvcMsgProcPara_ptr  消息处理函数参数指针
	 *        有效参数:
	 *        - \b 任意: 用户定义,NULL 表示无参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 注册成功
	 *         - \b ANOS_ERROR: 参数无效 ID 重复 ID 或组 ID 非法 哈希表添加失败
	 *
	 * @note - 注册后需调用特定服务类型的注册函数(如 ANOS_USvc_NIC_Reg)以初始化私有字段(如 m_uSvcInfo 和 mu_uSvcPrv).
	 *       - 调用者需确保 f_uSvcName 非空且长度合法,f_uSvcId 唯一且在有效范围内.
	 *       - 守护任务(m_uSvcDaemon)由用户按需初始化,本函数仅置空 m_uSvcDaemonTaskmd_ptr 并初始化定时器列表.
	 *       - 依赖 anos_hash_table_find 和 anos_hash_table_add 的线程安全性和正确性.
	 *       - 建议验证 f_uSvcGroup0 <= 14, f_uSvcGroup1 <= 8190, f_uSvcGroup2 <= 65534.
	 *
	 * @see anos_usvcd_t, anos_hash_table_add, anos_hash_table_find, ANOS_USvc_NIC_Reg, ANOS_USvc_Dbg_Reg
	 */
	anos_err_t ANOS_USvc_Reg(anos_usvcd_t *f_usvcd_ptr,
							 uint8_t f_uSvcName[ANOS_USVC_NAME_MAXLEN],
							 uint16_t f_uSvcId,
							 uint16_t f_uSvcVer,
							 anos_usvc_type_t f_uSvcType,
							 uint16_t f_uSvcGroup0,
							 uint16_t f_uSvcGroup1,
							 uint16_t f_uSvcGroup2,
							 anos_err_t (*f_uSvcInit_fun_ptr)(void *),
							 void *f_uSvcInitPara_ptr,
							 anos_err_t (*f_uSvcDeinit_fun_ptr)(void *),
							 void *f_uSvcDeinitPara_ptr,
							 anos_msg_proc_fun_ptr f_uSvcMsgProc_fun_ptr,
							 void *f_uSvcMsgProcPara_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Reg Invalid\n\r");
			return ANOS_ERROR;
		}

		//* 禁止使用非法服务ID
		if (f_uSvcId == 0xffff)
		{
			LOCAL_PRINTF("ERR: USvc Reg Invalid ID[0xffff]\n\r");
			return ANOS_ERROR;
		}

		//* 警告不建议服务ID
		if (f_uSvcId > 0xff00)
		{
			LOCAL_PRINTF("CWR: USvc Reg ID[%04x] Not Recommended\n\r", f_uSvcId);
		}

		//* 提前赋值ID方便查重
		f_usvcd_ptr->m_uSvcId = f_uSvcId;

		//* 服务查重
		anos_usvcd_t *tmpUSvcd_ptr = ANOS_NULL;

		tmpUSvcd_ptr = ANOS_USvc_Hash_Find(g_anos_usvc_ht_ptr, f_usvcd_ptr);

		if (tmpUSvcd_ptr != ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Reg Mult Reg uSvc\n\r");
			return ANOS_ERROR;
		}

		//* 禁止使用非法服务组
		if (f_uSvcGroup0 == ANOS_MSG_GID0_MASK ||
			f_uSvcGroup1 == ANOS_MSG_GID1_MASK ||
			f_uSvcGroup2 == ANOS_MSG_GID2_MASK)
		{
			LOCAL_PRINTF("ERR: USvc Group Error, Broadcast Not allowed or Invalid Group!\n\r");
			return ANOS_ERROR;
		}

		uint32_t ix;

		for (ix = 0; ix < ANOS_USVC_NAME_MAXLEN; ix++)
		{
			if (ix == ANOS_USVC_NAME_MAXLEN - 1 || f_uSvcName[ix] == '\0')
			{
				f_usvcd_ptr->m_uSvcName[ix] = '\0';
			}
			else
			{
				f_usvcd_ptr->m_uSvcName[ix] = f_uSvcName[ix];
			}
		}

		// f_usvcd_ptr->m_uSvcId = f_uSvcId; // 在函数开始部分赋值,方便查重
		f_usvcd_ptr->m_uSvcVer = f_uSvcVer;
		f_usvcd_ptr->m_uSvcType = f_uSvcType;
		f_usvcd_ptr->ms_uSvcGroup.m_groupMask0_4b = f_uSvcGroup0;
		f_usvcd_ptr->ms_uSvcGroup.m_groupMask1_12b = f_uSvcGroup1;
		f_usvcd_ptr->ms_uSvcGroup.m_groupMask2_16b = f_uSvcGroup2;
		f_usvcd_ptr->m_uSvcInit_fun_ptr = f_uSvcInit_fun_ptr;
		f_usvcd_ptr->m_uSvcInitPara_ptr = f_uSvcInitPara_ptr;
		f_usvcd_ptr->m_uSvcDeinit_fun_ptr = f_uSvcDeinit_fun_ptr;
		f_usvcd_ptr->m_uSvcDeinitPara_ptr = f_uSvcDeinitPara_ptr;

		f_usvcd_ptr->m_uSvcMsgCtrld.m_localMsgList_ptr = &f_usvcd_ptr->m_uSvcMsgCtrld.m_localMsgList;
		anos_list_init(f_usvcd_ptr->m_uSvcMsgCtrld.m_localMsgList_ptr);
		// f_usvcd_ptr->m_uSvcMsgCtrld.m_remoteMsgList_ptr = fg_anos_uSvcMsgTaskRecvList_ptr;
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgErrNum = 0;
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgSendNum = 0;
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgCtrldInfo.m_msgRecvNum = 0;
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr = f_uSvcMsgProc_fun_ptr;
		f_usvcd_ptr->m_uSvcMsgCtrld.m_msgProcPara_ptr = f_uSvcMsgProcPara_ptr;

		f_usvcd_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr = ANOS_NULL; // l0 守护任务由用户实现初始化,在这里置空
		anos_list_init(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTminfoList));
		anos_list_init(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTwTminfoList));

		//* 添加微服务管理哈希表
		anos_err_t r;
		r = ANOS_USvc_Hash_Add(g_anos_usvc_ht_ptr, f_usvcd_ptr);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: USvc Reg Hash Table Add Error\n\r");
			return ANOS_ERROR;
		}

		//* 查看Hash表内是否已经插入成功 [DEBUG]
		// anos_usvcd_t *cur_usvcd_ptr = ANOS_NULL;
		// anos_hash_node_t *itHashNode_ptr = ANOS_NULL;
		// anos_hash_node_t *tmpHashNode_ptr = ANOS_NULL;
		// uint32_t svcCnt = 0;
		// cur_usvcd_ptr = ANOS_USvc_Hash_Find(g_anos_usvc_ht_ptr, f_usvcd_ptr);
		// LOCAL_PRINTF("DBG: USvc Reg Hash Table : Find: cur_usvcd Name = %s\n\r",
		// 			 cur_usvcd_ptr->m_uSvcName);
		// anos_hash_table_foreach_safe(g_anos_usvc_ht_ptr, itHashNode_ptr, tmpHashNode_ptr)
		// {
		// 	svcCnt++;
		// 	cur_usvcd_ptr = (anos_usvcd_t *)(itHashNode_ptr->m_val_ptr);
		// 	LOCAL_PRINTF("DBG: USvc[%d] Reg Hash Table : Foreach: cur_usvcd[%p] Name = %s\n\r",
		// 				 cur_usvcd_ptr->m_uSvcId,
		// 				 cur_usvcd_ptr,
		// 				 cur_usvcd_ptr->m_uSvcName);
		// 	cur_usvcd_ptr = ANOS_NULL;
		// }
		// LOCAL_PRINTF("DBG: USvc Reg Hash Table : svcCnt = %d\n\r", svcCnt);

		return ANOS_EOK;
	}

	/**
	 * @brief 注册网卡微服务,初始化私有数据结构 队列 过滤器 集线条目及回调函数.
	 * @param f_usvcd_ptr 指向网卡微服务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向类型为 e_uSvcType_nic 的 anos_usvcd_t 结构.
	 * @param f_ethdev_ptr 指向网卡设备描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向已初始化的 anos_netdevd_t 结构.
	 * @param f_doTx_ptr 发送函数指针,本质上是将待发送包填充网卡MAC信息并送入网卡服务发送缓冲区.
	 *        有效参数:
	 *        - \b 非空函数指针,指向将数据包加入发送队列的函数.
	 * @param f_doRx_ptr 接收函数指针,本质上是从网卡接收缓冲区读取包.
	 *        有效参数:
	 *        - \b 非空函数指针,指向从接收队列获取数据包的函数.
	 * @param f_get_status 获取设备状态的函数指针.
	 *        有效参数:
	 *        - \b 可为空,指向查询硬件状态的函数,若为空将打印警告.
	 * @param f_get_stats 获取统计信息的函数指针.
	 *        有效参数:
	 *        - \b 可为空,指向获取运行时统计数据的函数,若为空将打印警告.
	 * @param f_err_callback 错误回调函数指针.
	 *        有效参数:
	 *        - \b 可为空,指向处理硬件或操作错误的函数,若为空将打印警告.
	 * @return anos_err_t 操作结果:
	 *         - \b ANOS_EOK:注册成功,私有数据结构和队列已初始化.
	 *         - \b ANOS_ERROR:注册失败,可能原因包括:
	 *             - f_usvcd_ptr 为空或服务类型不是 e_uSvcType_nic.
	 *             - f_ethdev_ptr f_doTx_ptr 或 f_doRx_ptr 为空.
	 * @note - 函数在临界区内初始化私有数据结构以确保线程安全:
	 *       - 初始化网卡设备的发送/接收队列 过滤器和集线条目链表.
	 *       - 若回调函数(f_get_status f_get_stats f_err_callback)为空,将打印警告但继续注册.
	 *       - 使用前需确保 f_ethdev_ptr 已正确初始化.
	 *       - 建议验证回调函数的有效性以避免运行时错误.
	 */
	anos_err_t ANOS_USvc_NIC_Reg(anos_usvcd_t *f_usvcd_ptr,
								 anos_netdevd_t *f_ethdev_ptr,
								 anos_err_t (*f_doTx_ptr)(anos_pktd_t *f_pktd_ptr, uint8_t *f_dst_addr, uint16_t f_type),
								 anos_err_t (*f_doRx_ptr)(anos_pktd_t **f_pkt_pp),
								 void (*f_get_status)(void),
								 void (*f_get_stats)(void),
								 void (*f_err_callback)(void))
	{
		if (f_usvcd_ptr == ANOS_NULL ||
			(f_usvcd_ptr->m_uSvcType != e_uSvcType_nic) ||
			f_ethdev_ptr == ANOS_NULL ||
			f_doTx_ptr == ANOS_NULL ||
			f_doRx_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc NIC Reg Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_get_status == ANOS_NULL ||
			f_get_stats == ANOS_NULL ||
			f_err_callback == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: USvc NIC Reg Incomplete \n\r");
		}

		anos_usvc_prv_nic_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_nic);

		_critical_sec_start();
		prv_ptr->m_netdev_ptr = f_ethdev_ptr;
		prv_ptr->m_doTx = f_doTx_ptr;
		prv_ptr->m_doRx = f_doRx_ptr;

		// 初始化内部链表节点
		anos_list_init(&(prv_ptr->m_netdevTxList));
		anos_list_init(&(prv_ptr->m_netdevRxList));
		anos_list_init(&(prv_ptr->m_fhEntryToHubSvc.m_fhubNode));
		anos_list_init(&(prv_ptr->m_ffEntryToFilterSvc.m_ffNode));
		anos_list_init(&(prv_ptr->m_ffEntryWaitMatchListFromUsr));
		anos_list_init(&(prv_ptr->m_ffEntryMatchedListFromUsr));
		anos_list_init(&(prv_ptr->m_fhEntryListFromUsr));

		prv_ptr->m_get_status = f_get_status;
		prv_ptr->m_get_stats = f_get_stats;
		prv_ptr->m_err_callback = f_err_callback;
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 网卡微服务取消注册
	 * @param f_usvcd_ptr 指向微服务结构体的指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 取消注册成功
	 *         - ANOS_ERROR: 取消注册失败,可能原因包括:
	 *                       - f_usvcd_ptr 为空或服务类型不是 e_uSvcType_nic
	 * @note 该函数用于取消网卡微服务的注册:
	 *       - 清空私有数据结构中的指针(置为 NULL)
	 *       - 清空过滤和集线相关链表,节点自行删除
	 *       - 使用临界区保护以确保线程安全
	 */
	anos_err_t ANOS_USvc_NIC_Unreg(anos_usvcd_t *f_usvcd_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL || (f_usvcd_ptr->m_uSvcType != e_uSvcType_nic))
		{
			LOCAL_PRINTF("ERR: USvc NIC Unreg Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_err_t r = ANOS_EOK;

		anos_usvc_prv_nic_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_nic);

		_critical_sec_start();
		prv_ptr->m_netdev_ptr = ANOS_NULL;
		prv_ptr->m_doTx = ANOS_NULL;
		prv_ptr->m_doRx = ANOS_NULL;

		// 清除相关队列剩余包
		anos_pktd_t *pktd_it_ptr = ANOS_NULL;
		anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;
		anos_pkt_list_foreach_entry_safe(&(prv_ptr->m_netdevTxList), pktd_it_ptr, pktd_tmp_ptr)
		{
			r = ANOS_Pktd_Free_ItMask(pktd_it_ptr);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc NIC Unreg Tx Pkt Free Error\n\r");
				return ANOS_ERROR;
			}
			anos_pkt_list_del(&(prv_ptr->m_netdevTxList), pktd_it_ptr);
		}

		pktd_it_ptr = ANOS_NULL;
		pktd_tmp_ptr = ANOS_NULL;
		anos_pkt_list_foreach_entry_safe(&(prv_ptr->m_netdevRxList), pktd_it_ptr, pktd_tmp_ptr)
		{
			r = ANOS_Pktd_Free_ItMask(pktd_it_ptr);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc NIC Unreg Rx Pkt Free Error\n\r");
				return ANOS_ERROR;
			}
			anos_pkt_list_del(&(prv_ptr->m_netdevRxList), pktd_it_ptr);
		}

		// 初始化内部链表节点
		anos_list_del(ANOS_NULL, &(prv_ptr->m_fhEntryToHubSvc.m_fhubNode));	 // 双链表删除可以不指定头
		anos_list_del(ANOS_NULL, &(prv_ptr->m_ffEntryToFilterSvc.m_ffNode)); // 双链表删除可以不指定头
		anos_list_clear(&(prv_ptr->m_ffEntryWaitMatchListFromUsr));
		anos_list_clear(&(prv_ptr->m_ffEntryMatchedListFromUsr));
		anos_list_clear(&(prv_ptr->m_fhEntryListFromUsr));

		prv_ptr->m_get_status = ANOS_NULL;
		prv_ptr->m_get_stats = ANOS_NULL;
		prv_ptr->m_err_callback = ANOS_NULL;
		_critical_sec_end();
	}

	/**
	 * @brief 注册数据包发送/接收服务,指定相关列表和回调函数.
	 * @param f_usvcd_ptr 数据包发送/接收服务描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向类型为 e_uSvcType_ethtrx 的服务描述符.
	 * @param f_trxDev_ptr 待接管设备指针.
	 * @param f_txWaitTransList_ptr 待发送数据包列表的指针(也可以是队列但要进行强制类型转换).
	 * @param f_rxWaitProcList_ptr 待处理接收数据包列表的指针(也可以是队列但要进行强制类型转换).
	 * @param f_get_status 获取服务状态的回调函数.
	 * @param f_get_stats 获取服务统计信息的回调函数.
	 * @param f_err_callback 处理错误的回调函数.
	 * @return anos_err_t
	 *         - \b ANOS_EOK 表示注册成功.
	 *         - \b ANOS_ERROR 表示服务描述符无效或类型错误.
	 * @note 如果任一回调函数为空,将记录警告.
	 */
	anos_err_t ANOS_USvc_EthTrx_Reg(anos_usvcd_t *f_usvcd_ptr,
									void *f_trxDev_ptr,
									anos_list_t *f_txWaitTransList_ptr,
									anos_list_t *f_rxWaitProcList_ptr,
									void (*f_get_status)(void),
									void (*f_get_stats)(void),
									void (*f_err_callback)(void))
	{
		if (f_usvcd_ptr == ANOS_NULL || (f_usvcd_ptr->m_uSvcType != e_uSvcType_ethtrx))
		{
			LOCAL_PRINTF("ERR: USvc Pkttrx Reg Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_get_status == ANOS_NULL ||
			f_get_stats == ANOS_NULL ||
			f_err_callback == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: USvc Pkttrx Reg Incomplete \n\r");
		}
		if (f_txWaitTransList_ptr == ANOS_NULL || f_rxWaitProcList_ptr == ANOS_NULL)
		{
			// 如果被接管队列一直不存在那么可能是没有先初始化EMACPS
			// (除非你动了初始化顺序否则一般不会碰到此问题)
			LOCAL_PRINTF("ERR: USvc Pkttrx Reg The Takeover List Must Exist\n\r");
			return ANOS_ERROR;
		}

		anos_usvc_prv_ethtrx_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_pkttrx);

		_critical_sec_start();

		prv_ptr->m_trxDev_ptr = f_trxDev_ptr;
		prv_ptr->m_txWaitTransList_ptr = f_txWaitTransList_ptr;
		prv_ptr->m_rxWaitProcList_ptr = f_rxWaitProcList_ptr;
		anos_list_init(&(prv_ptr->m_ffEntryWaitMatchListFromUsr));
		anos_list_init(&(prv_ptr->m_ffEntryMatchedListFromUsr));
		anos_list_init(&(prv_ptr->m_fhEntryListFromUsr));
		prv_ptr->m_get_status = f_get_status;
		prv_ptr->m_get_stats = f_get_stats;
		prv_ptr->m_err_callback = f_err_callback;

		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 注销数据包发送/接收服务,清除关联的过滤器链表 集线条目和回调函数.
	 * @param f_usvcd_ptr 数据包发送/接收服务的描述符指针.
	 *        有效参数:
	 *        - \b 非空指针,指向类型为 e_uSvcType_ethtrx 的服务描述符.
	 * @return anos_err_t
	 *         - \b ANOS_EOK:注销成功,相关资源已清理.
	 *         - \b ANOS_ERROR:服务描述符为空或类型不匹配.
	 * @note 操作在临界区内执行以确保线程安全.
	 * 		注意:此函数不会清理被接管的发送和接收队列(m_txWaitTransList_ptr 和 m_rxWaitProcList_ptr)
	 * 		调用者需自行管理队列中的数据包.
	 */
	anos_err_t ANOS_USvc_EthTrx_Unreg(anos_usvcd_t *f_usvcd_ptr /*, ...*/)
	{
		if (f_usvcd_ptr == ANOS_NULL || (f_usvcd_ptr->m_uSvcType != e_uSvcType_ethtrx))
		{
			LOCAL_PRINTF("ERR: USvc Pkttrx Unreg Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_usvc_prv_ethtrx_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_pkttrx);

		_critical_sec_start();

		prv_ptr->m_trxDev_ptr = ANOS_NULL;
		prv_ptr->m_txWaitTransList_ptr = ANOS_NULL;
		prv_ptr->m_rxWaitProcList_ptr = ANOS_NULL;
		anos_list_clear(&(prv_ptr->m_ffEntryWaitMatchListFromUsr));
		anos_list_clear(&(prv_ptr->m_ffEntryMatchedListFromUsr));
		anos_list_clear(&(prv_ptr->m_fhEntryListFromUsr));
		prv_ptr->m_get_status = ANOS_NULL;
		prv_ptr->m_get_stats = ANOS_NULL;
		prv_ptr->m_err_callback = ANOS_NULL;

		_critical_sec_end();
	}

	/**
	 * @brief 注册混合接入数据包发送/接收服务,指定相关列表和回调函数.
	 * @param f_trxDev_ptr 待接管设备指针.
	 * @param f_txWaitTransList_ptr 待发送数据包列表的指针(也可以是队列但要进行强制类型转换).
	 * @param f_rxWaitProcList_ptr 待处理接收数据包列表的指针(也可以是队列但要进行强制类型转换).
	 * @param f_cat_dma_devd_ptr 混合接入 CAT 部分 DMA 设备描述符.
	 * @param f_cat_wait_trans_queue_0_ptr 混合接入 CAT 等待传输队列 0 优先级为 CTRL 0.
	 * @param f_cat_wait_trans_queue_1_ptr 混合接入 CAT 等待传输队列 1 优先级为 CTRL 1.
	 * @param f_cat_wait_trans_queue_2_ptr 混合接入 CAT 等待传输队列 2 优先级为 CTRL 2.
	 * @param f_cat_wait_trans_queue_3_ptr 混合接入 CAT 等待传输队列 3 优先级为 CTRL 3.
	 * @param f_cat_wait_trans_queue_4_ptr 混合接入 CAT 等待传输队列 4 优先级为 DATA 0.
	 * @param f_cat_wait_trans_queue_5_ptr 混合接入 CAT 等待传输队列 5 优先级为 DATA 1.
	 * @param f_cat_wait_trans_queue_6_ptr 混合接入 CAT 等待传输队列 6 优先级为 DATA 2.
	 * @param f_cat_wait_trans_queue_7_ptr 混合接入 CAT 等待传输队列 7 优先级为 DATA 3.
	 * @param f_cat_wait_trans_queue_0_ptr 混合接入 CAT 等待传输队列 0 优先级为 CTRL 0.
	 * @param f_rat_dma_devd_ptr 混合接入 RAT 部分 DMA 设备描述符.
	 * @param f_rat_wait_trans_queue_ptr 混合接入 RAT 等待传输队列.
	 * @param f_get_status 获取服务状态的回调函数.
	 * @param f_get_stats 获取服务统计信息的回调函数.
	 * @param f_err_callback 处理错误的回调函数.
	 * @return anos_err_t
	 *         - \b ANOS_EOK 表示注册成功.
	 *         - \b ANOS_ERROR 表示服务描述符无效或类型错误.
	 * @note 如果任一回调函数为空,将记录警告.
	 */
	anos_err_t ANOS_USvc_HaTrx_Reg(anos_usvcd_t *f_usvcd_ptr,
								   //    void *f_trxDev_ptr,
								   anos_list_t *f_txWaitTransList_ptr,
								   anos_list_t *f_rxWaitProcList_ptr,
								   xbsp_sgdma_devd_t *f_cat_dma_devd_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_0_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_1_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_2_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_3_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_4_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_5_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_6_ptr,
								   anos_queue_cat_transq_t *f_cat_wait_trans_queue_7_ptr,
								   xbsp_sgdma_devd_t *f_rat_dma_devd_ptr,
								   anos_queue_rat_transq_t *f_rat_wait_trans_queue_ptr,
								   void (*f_get_status)(void),
								   void (*f_get_stats)(void),
								   void (*f_err_callback)(void))
	{
		if (f_usvcd_ptr == ANOS_NULL || (f_usvcd_ptr->m_uSvcType != e_uSvcType_hatrx))
		{
			LOCAL_PRINTF("ERR: USvc Hapkttrx Reg Invalid!\n\r");
			return ANOS_ERROR;
		}
		if (f_get_status == ANOS_NULL ||
			f_get_stats == ANOS_NULL ||
			f_err_callback == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: USvc Pkttrx Reg Incomplete! \n\r");
		}

		// 如果被接管队列一直不存在那么可能是没有先初始化EMACPS
		// (除非你动了初始化顺序否则一般不会碰到此问题)
		if (f_txWaitTransList_ptr == ANOS_NULL || f_rxWaitProcList_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Pkttrx Reg The Takeover List Must Exist!\n\r");
			return ANOS_ERROR;
		}
		if (f_cat_wait_trans_queue_0_ptr == ANOS_NULL ||
			f_cat_wait_trans_queue_1_ptr == ANOS_NULL ||
			f_cat_wait_trans_queue_2_ptr == ANOS_NULL ||
			f_cat_wait_trans_queue_3_ptr == ANOS_NULL ||
			f_cat_wait_trans_queue_4_ptr == ANOS_NULL ||
			f_cat_wait_trans_queue_5_ptr == ANOS_NULL ||
			f_cat_wait_trans_queue_6_ptr == ANOS_NULL ||
			f_cat_wait_trans_queue_7_ptr == ANOS_NULL ||
			f_rat_wait_trans_queue_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Pkttrx cat and rat wait trans queue Must Exist!\n\r");
			return ANOS_ERROR;
		}
		if (f_cat_dma_devd_ptr == ANOS_NULL || f_rat_dma_devd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Pkttrx cat and rat dma device Must Exist!\n\r");
			return ANOS_ERROR;
		}

		anos_usvc_prv_hatrx_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_pkttrx);

		_critical_sec_start();

		// prv_ptr->m_trxDev_ptr = f_trxDev_ptr;

		prv_ptr->m_txWaitTransList_ptr = f_txWaitTransList_ptr;
		prv_ptr->m_rxWaitProcList_ptr = f_rxWaitProcList_ptr;
		prv_ptr->m_rat_sgdma_devd_ptr = f_rat_dma_devd_ptr;
		prv_ptr->m_cat_sgdma_devd_ptr = f_cat_dma_devd_ptr;
		prv_ptr->m_queue_rat_trans_ptr = f_rat_wait_trans_queue_ptr;
		prv_ptr->m_queue_cat_trans_ptr[0] = f_cat_wait_trans_queue_0_ptr;
		prv_ptr->m_queue_cat_trans_ptr[1] = f_cat_wait_trans_queue_1_ptr;
		prv_ptr->m_queue_cat_trans_ptr[2] = f_cat_wait_trans_queue_2_ptr;
		prv_ptr->m_queue_cat_trans_ptr[3] = f_cat_wait_trans_queue_3_ptr;
		prv_ptr->m_queue_cat_trans_ptr[4] = f_cat_wait_trans_queue_4_ptr;
		prv_ptr->m_queue_cat_trans_ptr[5] = f_cat_wait_trans_queue_5_ptr;
		prv_ptr->m_queue_cat_trans_ptr[6] = f_cat_wait_trans_queue_6_ptr;
		prv_ptr->m_queue_cat_trans_ptr[7] = f_cat_wait_trans_queue_7_ptr;

		anos_list_init(&(prv_ptr->m_ffEntryWaitMatchListFromUsr));
		anos_list_init(&(prv_ptr->m_ffEntryMatchedListFromUsr));
		anos_list_init(&(prv_ptr->m_fhEntryListFromUsr));
		prv_ptr->m_get_status = f_get_status;
		prv_ptr->m_get_stats = f_get_stats;
		prv_ptr->m_err_callback = f_err_callback;

		_critical_sec_end();

		return ANOS_EOK;
	}
	/**
	 * @brief 混合接入注销数据包发送/接收服务,清除关联的过滤器链表 集线条目和回调函数.
	 * @param f_usvcd_ptr 数据包发送/接收服务的描述符指针.
	 *        有效参数:
	 *        - \b 非空指针,指向类型为 e_uSvcType_ethtrx 的服务描述符.
	 * @return anos_err_t
	 *         - \b ANOS_EOK:注销成功,相关资源已清理.
	 *         - \b ANOS_ERROR:服务描述符为空或类型不匹配.
	 * @note 操作在临界区内执行以确保线程安全.
	 * 		注意:此函数不会清理被接管的发送和接收队列(m_txWaitTransList_ptr 和 m_rxWaitProcList_ptr)
	 * 		调用者需自行管理队列中的数据包.
	 */
	anos_err_t ANOS_USvc_HaTrx_Unreg(anos_usvcd_t *f_usvcd_ptr /*, ...*/)
	{
		if (f_usvcd_ptr == ANOS_NULL || (f_usvcd_ptr->m_uSvcType != e_uSvcType_hatrx))
		{
			LOCAL_PRINTF("ERR: USvc Pkttrx Unreg Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_usvc_prv_hatrx_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_pkttrx);

		_critical_sec_start();

		// prv_ptr->m_trxDev_ptr = ANOS_NULL;

		prv_ptr->m_txWaitTransList_ptr = ANOS_NULL;
		prv_ptr->m_rxWaitProcList_ptr = ANOS_NULL;

		prv_ptr->m_txWaitTransList_ptr = ANOS_NULL;
		prv_ptr->m_rxWaitProcList_ptr = ANOS_NULL;
		prv_ptr->m_rat_sgdma_devd_ptr = ANOS_NULL;
		prv_ptr->m_cat_sgdma_devd_ptr = ANOS_NULL;
		prv_ptr->m_queue_rat_trans_ptr = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[0] = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[1] = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[2] = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[3] = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[4] = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[5] = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[6] = ANOS_NULL;
		prv_ptr->m_queue_cat_trans_ptr[7] = ANOS_NULL;

		anos_list_clear(&(prv_ptr->m_ffEntryWaitMatchListFromUsr));
		anos_list_clear(&(prv_ptr->m_ffEntryMatchedListFromUsr));
		anos_list_clear(&(prv_ptr->m_fhEntryListFromUsr));
		prv_ptr->m_get_status = ANOS_NULL;
		prv_ptr->m_get_stats = ANOS_NULL;
		prv_ptr->m_err_callback = ANOS_NULL;

		_critical_sec_end();
	}

	/**
	 * @brief 注册混合接入数据包发送/接收服务,指定相关列表和回调函数
	 * @param f_usvcd_ptr 数据包发送/接收服务的描述符指针
	 * @param f_doTx_ptr m_hamacTxList 入队
	 * @param f_doRx_ptr m_hamacRxList 出队
	 * @param f_get_status 状态获取
	 * @param f_get_stats
	 * @param f_err_callback
	 * @return anos_err_t
	 *         - \b ANOS_EOK 表示注册成功.
	 *         - \b ANOS_ERROR 表示服务描述符无效或类型错误.
	 * @note 未测试
	 */
	anos_err_t ANOS_USvc_HAmac_Reg(anos_usvcd_t *f_usvcd_ptr,
								   anos_err_t (*f_doTx_ptr)(anos_pktd_t *f_pktd_ptr, uint8_t *f_dst_addr, uint16_t f_type),
								   anos_err_t (*f_doRx_ptr)(anos_pktd_t **f_pkt_pp),
								   void (*f_get_status)(void),
								   void (*f_get_stats)(void),
								   void (*f_err_callback)(void))
	{
		if (f_usvcd_ptr == ANOS_NULL ||
			(f_usvcd_ptr->m_uSvcType != e_uSvcType_hamac) ||
			f_doTx_ptr == ANOS_NULL ||
			f_doRx_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc HAmac Reg Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_get_status == ANOS_NULL ||
			f_get_stats == ANOS_NULL ||
			f_err_callback == ANOS_NULL)
		{
			LOCAL_PRINTF("CWR: USvc HAmac Reg Incomplete \n\r");
		}

		anos_usvc_prv_hamac_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_hamac);

		_critical_sec_start();
		prv_ptr->m_doTx = f_doTx_ptr;
		prv_ptr->m_doRx = f_doRx_ptr;

		// 初始化内部链表节点
		anos_list_init(&(prv_ptr->m_hamacTxList));
		anos_list_init(&(prv_ptr->m_hamacRxList));
		anos_list_init(&(prv_ptr->m_fhEntryToHubSvc.m_fhubNode));
		anos_list_init(&(prv_ptr->m_ffEntryToFilterSvc.m_ffNode));

		prv_ptr->m_get_status = f_get_status;
		prv_ptr->m_get_stats = f_get_stats;
		prv_ptr->m_err_callback = f_err_callback;
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 混合接入注销数据包发送/接收服务,清除关联的过滤器链表 集线条目和回调函数
	 * @param f_usvcd_ptr 数据包发送/接收服务的描述符指针
	 * @param f_doTx_ptr m_hamacTxList 入队
	 * @param f_doRx_ptr m_hamacRxList 出队
	 * @param f_get_status 状态获取
	 * @param f_get_stats
	 * @param f_err_callback
	 * @return anos_err_t
	 *          - \b ANOS_EOK 表示注册成功.
	 *          - \b ANOS_ERROR 表示服务描述符无效或类型错误.
	 * @note 未测试
	 */
	anos_err_t ANOS_USvc_HAmac_Unreg(anos_usvcd_t *f_usvcd_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL || (f_usvcd_ptr->m_uSvcType != e_uSvcType_hamac))
		{
			LOCAL_PRINTF("ERR: USvc_HAmac_Unreg Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_err_t r = ANOS_EOK;

		anos_usvc_prv_hamac_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_hamac);

		_critical_sec_start();
		prv_ptr->m_doTx = ANOS_NULL;
		prv_ptr->m_doRx = ANOS_NULL;

		// 清除相关队列剩余包
		anos_pktd_t *pktd_it_ptr = ANOS_NULL;
		anos_pktd_t *pktd_tmp_ptr = ANOS_NULL;
		anos_pkt_list_foreach_entry_safe(&(prv_ptr->m_hamacTxList), pktd_it_ptr, pktd_tmp_ptr)
		{
			r = ANOS_Pktd_Free_ItMask(pktd_it_ptr);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc HAmac_Unreg Tx Pkt Free Error\n\r");
				return ANOS_ERROR;
			}
			anos_pkt_list_del(&(prv_ptr->m_hamacTxList), pktd_it_ptr);
		}

		pktd_it_ptr = ANOS_NULL;
		pktd_tmp_ptr = ANOS_NULL;
		anos_pkt_list_foreach_entry_safe(&(prv_ptr->m_hamacRxList), pktd_it_ptr, pktd_tmp_ptr)
		{
			r = ANOS_Pktd_Free_ItMask(pktd_it_ptr);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc HAmac_Unreg Rx Pkt Free Error\n\r");
				return ANOS_ERROR;
			}
			anos_pkt_list_del(&(prv_ptr->m_hamacRxList), pktd_it_ptr);
		}

		// 初始化内部链表节点
		anos_list_del(ANOS_NULL, &(prv_ptr->m_fhEntryToHubSvc.m_fhubNode));	 // 双链表删除可以不指定头
		anos_list_del(ANOS_NULL, &(prv_ptr->m_ffEntryToFilterSvc.m_ffNode)); // 双链表删除可以不指定头

		prv_ptr->m_get_status = ANOS_NULL;
		prv_ptr->m_get_stats = ANOS_NULL;
		prv_ptr->m_err_callback = ANOS_NULL;
		_critical_sec_end();
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ANOS_USvc_NStack_Reg(anos_usvcd_t *f_usvcd_ptr /*, ...*/)
	{
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	anos_err_t ANOS_USvc_NStack_Unreg(anos_usvcd_t *f_usvcd_ptr)
	{
	}

	/**
	 * @brief Dbg微服务注册
	 * @param f_usvcd_ptr 微服务结构指针
	 */
	anos_err_t ANOS_USvc_Dbg_Reg(anos_usvcd_t *f_usvcd_ptr,
								 void (*f_get_status)(void),
								 void (*f_get_stats)(void),
								 void (*f_err_callback)(void))
	{

		if ((f_usvcd_ptr == ANOS_NULL) || (f_usvcd_ptr->m_uSvcType != e_uSvcType_dbg))
		{
			LOCAL_PRINTF("ERR: USvc Dbg Reg Invalid\n\r");
			return ANOS_ERROR;
		}

		//* 不对 f_get_status f_get_stats f_err_callback 三个函数断言

		anos_usvc_prv_dbg_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_debug);

		prv_ptr->m_get_status = f_get_status;
		prv_ptr->m_get_stats = f_get_stats;
		prv_ptr->m_err_callback = f_err_callback;
		return ANOS_EOK;
	}

	/**
	 * @brief Dbg微服务取消注册
	 * @param f_usvcd_ptr 微服务结构指针
	 */
	anos_err_t ANOS_USvc_Dbg_Unreg(anos_usvcd_t *f_usvcd_ptr)
	{
		if ((f_usvcd_ptr == ANOS_NULL) || (f_usvcd_ptr->m_uSvcType != e_uSvcType_dbg))
		{
			LOCAL_PRINTF("ERR: USvc Dbg Reg Invalid\n\r");
			return ANOS_ERROR;
		}

		//* 不对 f_get_status f_get_stats f_err_callback 三个函数断言

		anos_usvc_prv_dbg_t *prv_ptr = &(f_usvcd_ptr->mu_uSvcPrv.m_debug);

		prv_ptr->m_get_status = ANOS_NULL;
		prv_ptr->m_get_stats = ANOS_NULL;
		prv_ptr->m_err_callback = ANOS_NULL;
	}

	/**
	 * @brief 微服务创建
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针
	 * @return anos_err_t
	 * @note 此函数改变了服务运行状态为 starting 用于通知
	 * 		守护任务进行服务创建,并且运行 init 函数初始化
	 * 		相关任务,注意此函数带有临界区保护
	 */
	anos_err_t ANOS_USvc_Creat(anos_usvcd_t *f_usvcd_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Creat Invalid\n\r");
			return ANOS_ERROR;
		}

		if (f_usvcd_ptr->m_uSvcInfo.m_uSvcStatus != e_uSvcStatus_stopped)
		{
			LOCAL_PRINTF("ERR: USvc Creat uSvc Status Error [%d]\n\r",
						 f_usvcd_ptr->m_uSvcInfo.m_uSvcStatus);
			return ANOS_ERROR;
		}

		_critical_sec_start();
		f_usvcd_ptr->m_uSvcInfo.m_uSvcStatus = e_uSvcStatus_starting; // 设定任务状态
		f_usvcd_ptr->m_uSvcInit_fun_ptr(f_usvcd_ptr->m_uSvcInitPara_ptr);
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 微服务销毁
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针
	 * @return anos_err_t
	 * @note 此函数改变了服务运行状态为 shutting_down 用于通知
	 * 		守护任务进行服务销毁并且运行 deinit 函数逆初始化
	 * 		相关任务,注意此函数带有临界区保护
	 */
	anos_err_t ANOS_USvc_Destroy(anos_usvcd_t *f_usvcd_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc Destroy Invalid\n\r");
			return ANOS_ERROR;
		}

		if (f_usvcd_ptr->m_uSvcInfo.m_uSvcStatus != e_uSvcStatus_running)
		{
			LOCAL_PRINTF("ERR: USvc Destroy uSvc Status Error [%d]\n\r",
						 f_usvcd_ptr->m_uSvcInfo.m_uSvcStatus);
			return ANOS_ERROR;
		}

		_critical_sec_start();
		f_usvcd_ptr->m_uSvcInfo.m_uSvcStatus = e_uSvcStatus_shutting_down; // 设定任务状态
		anos_usvc_del_all_task(f_usvcd_ptr);							   // 关闭服务相关任务
		f_usvcd_ptr->m_uSvcDeinit_fun_ptr(f_usvcd_ptr->m_uSvcDeinitPara_ptr);
		_critical_sec_end();

		return ANOS_EOK;
	}

	/*-------------------------------------------------------*\
						//* uSVC MSG API
	\*-------------------------------------------------------*/

	/**
	 * @brief 清除用户服务控制结构中的消息列表
	 * @param f_usvcd_ptr 用户服务控制结构指针
	 *        有效参数:
	 *        - \b 非空指针: 指向有效的 anos_usvcd_t 结构体
	 *        - \b ANOS_NULL: 空指针,将导致函数返回错误
	 * @return anos_err_t 操作结果状态:
	 *         - \b ANOS_EOK: 清除成功
	 *         - \b ANOS_ERROR: 输入参数无效或清除失败
	 * @note 该函数清空指定服务的本地消息列表,使用 anos_msg_list_del() 执行清除操作；
	 *       在临界区内删除并释放每个消息节点,确保线程安全；
	 *       若输入指针无效或释放失败,返回 ANOS_ERROR.
	 */
	anos_err_t anos_usvc_clear_msg_list(anos_usvcd_t *f_usvcd_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: usvc_clear_msg_list Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_err_t r;
		anos_msg_frame_t *it_ptr;
		anos_msg_frame_t *tmp_ptr;

		// 清空并释放本服务本地消息链表
		anos_msg_list_foreach_entry_safe(f_usvcd_ptr->m_uSvcMsgCtrld.m_localMsgList_ptr, it_ptr, tmp_ptr)
		{
			_critical_sec_start();
			anos_msg_list_del(f_usvcd_ptr->m_uSvcMsgCtrld.m_localMsgList_ptr, &(it_ptr->m_msgFrameNode));
			_critical_sec_end();

			r = anos_msg_free(it_ptr);
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: usvc_clear_msg_list Error\n\r");
				return ANOS_ERROR;
			}
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 从服务消息队列中接收消息
	 * @param f_usvcd_ptr 服务描述符指针,指向目标服务的结构体,用于访问消息控制信息
	 *        有效参数:
	 *        - \b 非空指针: 必须指向有效的 anos_usvcd_t 结构体
	 * @return anos_msg_frame_t* 返回接收到的消息帧指针,若失败则返回 ANOS_NULL
	 * @note 函数在临界区操作消息队列,确保线程安全；接收消息后会更新消息计数
	 */
	anos_msg_frame_t *ANOS_USvc_Recv_Msg(anos_usvcd_t *f_usvcd_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Recv_Msg Invalid\n\r");
			return ANOS_NULL;
		}

		anos_list_t *tmpNode_ptr;
		anos_msg_frame_t *r_frame_ptr;

		if (!anos_usvc_is_msg_received(f_usvcd_ptr))
		{
			LOCAL_PRINTF("ERR: USvc_Recv_Msg No Msg Error\n\r");
			return ANOS_NULL;
		}

		_critical_sec_start();
		tmpNode_ptr = anos_list_pop_head(f_usvcd_ptr->m_uSvcMsgCtrld.m_localMsgList_ptr);
		_critical_sec_end();

		if (tmpNode_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Recv_Msg pop_head Error\n\r");
			return ANOS_NULL;
		}
		r_frame_ptr = anos_msg_list_entry(tmpNode_ptr);
		_usvc_recv_num_add(f_usvcd_ptr);
		return r_frame_ptr;
	}

	/**
	 * @brief 创建微服务消息帧
	 * @details 为指定微服务分配一个新的消息帧,使用 anos_msg_alloc() 从消息池获取.
	 *
	 * @param f_usvcd_ptr   微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效服务结构体
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_msg_frame_t*
	 *         - \b 非 NULL: 成功分配的消息帧指针
	 *         - \b ANOS_NULL: 分配失败或参数无效
	 *
	 * @note - 依赖 anos_msg_alloc() 的线程安全性和消息池状态.
	 *       - 当前未初始化消息帧字段(如 m_srcId),建议根据服务信息补充.
	 *       - 失败时通过 LOCAL_PRINTF 输出错误信息.
	 *
	 * @see anos_msg_alloc, anos_usvcd_t, anos_msg_frame_t
	 */
	anos_msg_frame_t *ANOS_USvc_Alloc_Msg(anos_usvcd_t *f_usvcd_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Creat_Msg Invalid\n\r");
			return ANOS_NULL;
		}
		anos_msg_frame_t *r_frame_ptr;
		r_frame_ptr = anos_msg_alloc();
		if (r_frame_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Creat_Msg Alloc Error\n\r");
			return ANOS_NULL;
		}
		return r_frame_ptr;
	}

	/**
	 * @brief 销毁微服务消息帧
	 * @details 释放指定微服务的消息帧,使用 anos_msg_free() 归还至消息池.
	 * @param f_msg_ptr     消息帧指针,类型为 anos_msg_frame_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效消息帧
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 成功销毁消息帧
	 *         - \b ANOS_ERROR: 参数无效
	 *
	 * @note - 依赖 anos_msg_free() 的线程安全性和消息池管理.
	 *       - 当前未验证消息帧是否属于指定服务,建议添加归属检查.
	 *       - 失败时通过 LOCAL_PRINTF 输出错误信息.
	 *
	 * @see anos_msg_free, anos_msg_frame_t
	 */
	anos_err_t ANOS_USvc_Free_Msg(anos_msg_frame_t *f_msg_ptr)
	{
		if (f_msg_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Destroy_Msg Invalid\n\r");
			return ANOS_ERROR;
		}

		anos_msg_free(f_msg_ptr);
		return ANOS_EOK;
	}

	/**
	 * @brief 设置并发送微服务单播消息
	 * @details 为指定微服务设置单播消息帧的字段(目标 ID 源服务组 ID 源 ID 数据等),
	 *          并通过任务队列发送.消息组 ID 默认使用源服务的组 ID.
	 *
	 * @param f_srcSvcd_ptr   源微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效服务结构体
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_msg_ptr       消息帧指针,类型为 anos_msg_frame_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效消息帧,且状态为 e_msgStatus_using
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_destId        目标服务 ID,16 位无符号整数
	 *        有效参数:
	 *        - \b 非 ANOS_MSG_MULTICAST_SVCID: 有效的单播服务 ID
	 *        - \b ANOS_MSG_MULTICAST_SVCID: 无效(多播 ID)
	 * @param f_msgLen        消息数据长度,16 位无符号整数
	 *        有效参数:
	 *        - \b <= ANOS_MSG_MAXLEN: 有效长度
	 *        - \b > ANOS_MSG_MAXLEN: 无效长度
	 * @param f_msgData_ptr   消息数据指针,指向待发送的数据
	 *        有效参数:
	 *        - \b 非 NULL: 有效数据缓冲区
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 消息设置并发送成功
	 *         - \b ANOS_ERROR: 参数无效 长度超限 设置失败或发送失败
	 *
	 * @note - 单播消息使用源服务的组 ID(ms_uSvcGroup),忽略消息帧自身的组 ID 设置.
	 *       - 依赖 anos_msg_set 和 anos_msg_send_to_task 的线程安全性和正确性.
	 *       - //! 发送失败时,消息帧不会自动释放,需调用者管理.
	 *       - 若消息长度为 0,行为由 anos_msg_set 定义(需确认是否支持).
	 * 		 - 仅有存在服务间消息处理任务的服务才允许发送消息
	 *
	 * @see anos_msg_set, anos_msg_send_to_task, anos_usvcd_t, anos_msg_frame_t
	 */
	anos_err_t ANOS_USvc_Send_Msg(anos_usvcd_t *f_srcSvcd_ptr,
								  anos_msg_frame_t *f_msg_ptr,
								  uint16_t f_destId,
								  uint16_t f_msgLen,
								  uint8_t *f_msgData_ptr)
	{
		if (f_srcSvcd_ptr == ANOS_NULL ||
			f_msg_ptr == ANOS_NULL ||
			f_msgData_ptr == ANOS_NULL)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Msg Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_msgLen > ANOS_MSG_MAXLEN)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Msg Len Error\n\r");
			return ANOS_ERROR;
		}
		if (f_destId == ANOS_MSG_MULTICAST_SVCID)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Msg Svc ID Error\n\r");
			return ANOS_ERROR;
		}
		if (f_srcSvcd_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr == ANOS_NULL)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Msg Src Svc Msg Proc Invalid Error\n\r");
			return ANOS_ERROR;
		}

		anos_err_t r;
		r = anos_msg_set(f_msg_ptr,
						 f_destId,
						 f_srcSvcd_ptr->ms_uSvcGroup.m_groupMask0_4b,
						 f_srcSvcd_ptr->ms_uSvcGroup.m_groupMask1_12b,
						 f_srcSvcd_ptr->ms_uSvcGroup.m_groupMask2_16b,
						 f_srcSvcd_ptr->m_uSvcId,
						 f_msgLen,
						 f_msgData_ptr);
		if (r != ANOS_EOK)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Msg Set Error\n\r");
			return ANOS_ERROR;
		}

		r = anos_msg_send_to_task(f_msg_ptr);
		if (r != ANOS_EOK)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Msg Send Error\n\r");
			return ANOS_ERROR;
		}

		_usvc_send_num_add(f_srcSvcd_ptr);
		return ANOS_EOK;
	}

	/**
	 * @brief 设置并发送微服务组播消息
	 * @details 为指定微服务设置组播消息帧,指定目标组 ID(f_gid0, f_gid1, f_gid2) 消息数据和长度,
	 *          并通过任务队列发送.目标服务 ID 固定为 ANOS_MSG_MULTICAST_SVCID.
	 *
	 * @param f_srcSvcd_ptr   源微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效服务结构体
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_msg_ptr       消息帧指针,类型为 anos_msg_frame_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效消息帧,且状态为 e_msgStatus_using
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_gid0          组 ID 第 0 级,4 位组掩码,32 位无符号整数
	 *        有效参数:
	 *        - \b <= ANOS_MSG_GID0_MASK: 有效组 ID
	 * @param f_gid1          组 ID 第 1 级,12 位组掩码,32 位无符号整数
	 *        有效参数:
	 *        - \b <= ANOS_MSG_GID1_MASK: 有效组 ID
	 * @param f_gid2          组 ID 第 2 级,16 位组掩码,32 位无符号整数
	 *        有效参数:
	 *        - \b <= ANOS_MSG_GID2_MASK: 有效组 ID
	 * @param f_msgLen        消息数据长度,16 位无符号整数
	 *        有效参数:
	 *        - \b <= ANOS_MSG_MAXLEN: 有效长度
	 *        - \b > ANOS_MSG_MAXLEN: 无效长度
	 * @param f_msgData_ptr   消息数据指针,指向待发送的数据
	 *        有效参数:
	 *        - \b 非 NULL: 有效数据缓冲区
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 消息设置并发送成功
	 *         - \b ANOS_ERROR: 参数无效 长度超限 组 ID 错误 设置失败或发送失败
	 *
	 * @note - 组播消息的目标 ID 固定为 ANOS_MSG_MULTICAST_SVCID,禁止广播 ID(ANOS_MSG_BROADCAST_GID).
	 *       - 依赖 anos_msg_set 和 anos_msg_send_to_task 的线程安全性和正确性.
	 *       - //! 发送失败时,消息帧不会自动释放,需调用者管理.
	 *       - 建议验证组 ID 是否在有效掩码范围内(如 f_gid0 <= ANOS_MSG_GID0_MASK).
	 * 		 - 仅有存在服务间消息处理任务的服务才允许发送消息
	 *
	 * @see anos_msg_set, anos_msg_send_to_task, anos_usvcd_t, anos_msg_frame_t
	 */
	anos_err_t ANOS_USvc_Send_Multicast_Msg(anos_usvcd_t *f_srcSvcd_ptr,
											anos_msg_frame_t *f_msg_ptr,
											uint32_t f_gid0,
											uint32_t f_gid1,
											uint32_t f_gid2,
											uint16_t f_msgLen,
											uint8_t *f_msgData_ptr)
	{
		if (f_srcSvcd_ptr == ANOS_NULL ||
			f_msg_ptr == ANOS_NULL ||
			f_msgData_ptr == ANOS_NULL)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Multicast_Msg Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_msgLen > ANOS_MSG_MAXLEN)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Multicast_Msg Len Error\n\r");
			return ANOS_ERROR;
		}
		if (anos_msg_gid_to_32b(f_gid0, f_gid1, f_gid2) == ANOS_MSG_BROADCAST_GID)
		{
			// 不能是广播,广播请用 ANOS_USvc_Send_Broadcast_Msg
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Multicast_Msg Group ID Error\n\r");
			return ANOS_ERROR;
		}
		if (f_srcSvcd_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr == ANOS_NULL)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Multicast_Msg Src Svc Msg Proc Invalid Error\n\r");
			return ANOS_ERROR;
		}

		anos_err_t r;
		r = anos_msg_set(f_msg_ptr,
						 ANOS_MSG_MULTICAST_SVCID,
						 f_gid0,
						 f_gid1,
						 f_gid2,
						 f_srcSvcd_ptr->m_uSvcId,
						 f_msgLen,
						 f_msgData_ptr);
		if (r != ANOS_EOK)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Multicast_Msg Set Error\n\r");
			return ANOS_ERROR;
		}

		r = anos_msg_send_to_task(f_msg_ptr);
		if (r != ANOS_EOK)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Multicast_Msg Send Error\n\r");
			return ANOS_ERROR;
		}

		_usvc_send_num_add(f_srcSvcd_ptr);
		return ANOS_EOK;
	}

	/**
	 * @brief 设置并发送微服务广播消息
	 * @details 为指定微服务设置广播消息帧,目标为所有服务(组 ID 设为全掩码),
	 *          并通过任务队列发送.目标服务 ID 固定为 ANOS_MSG_MULTICAST_SVCID.
	 *
	 * @param f_srcSvcd_ptr   源微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效服务结构体
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_msg_ptr       消息帧指针,类型为 anos_msg_frame_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效消息帧,且状态为 e_msgStatus_using
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_msgLen        消息数据长度,16 位无符号整数
	 *        有效参数:
	 *        - \b <= ANOS_MSG_MAXLEN: 有效长度
	 *        - \b > ANOS_MSG_MAXLEN: 无效长度
	 * @param f_msgData_ptr   消息数据指针,指向待发送的数据
	 *        有效参数:
	 *        - \b 非 NULL: 有效数据缓冲区
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 消息设置并发送成功
	 *         - \b ANOS_ERROR: 参数无效 长度超限 设置失败或发送失败
	 *
	 * @note - 广播消息使用全掩码组 ID(ANOS_MSG_GID0_MASK, ANOS_MSG_GID1_MASK, ANOS_MSG_GID2_MASK),
	 *         目标 ID 为 ANOS_MSG_MULTICAST_SVCID,表示发送至所有服务.
	 *       - 依赖 anos_msg_set 和 anos_msg_send_to_task 的线程安全性和正确性.
	 *       - 发送失败时,消息帧不会自动释放,需调用者管理.
	 *       - 若消息长度为 0,行为由 anos_msg_set 定义(需确认是否支持).
	 * 		 - 仅有存在服务间消息处理任务的服务才允许发送消息
	 *
	 * @see anos_msg_set, anos_msg_send_to_task, anos_usvcd_t, anos_msg_frame_t
	 */
	anos_err_t ANOS_USvc_Send_Broadcast_Msg(anos_usvcd_t *f_srcSvcd_ptr,
											anos_msg_frame_t *f_msg_ptr,
											uint16_t f_msgLen,
											uint8_t *f_msgData_ptr)
	{
		if (f_srcSvcd_ptr == ANOS_NULL ||
			f_msg_ptr == ANOS_NULL ||
			f_msgData_ptr == ANOS_NULL)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Broadcast_Msg Invalid\n\r");
			return ANOS_ERROR;
		}
		if (f_msgLen > ANOS_MSG_MAXLEN)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Broadcast_Msg Len Error\n\r");
			return ANOS_ERROR;
		}
		if (f_srcSvcd_ptr->m_uSvcMsgCtrld.m_msgProc_fun_ptr == ANOS_NULL)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Broadcast_Msg Src Svc Msg Proc Invalid Error\n\r");
			return ANOS_ERROR;
		}

		anos_err_t r;
		r = anos_msg_set(f_msg_ptr,
						 ANOS_MSG_MULTICAST_SVCID,
						 ANOS_MSG_GID0_MASK,
						 ANOS_MSG_GID1_MASK,
						 ANOS_MSG_GID2_MASK,
						 f_srcSvcd_ptr->m_uSvcId,
						 f_msgLen,
						 f_msgData_ptr);
		if (r != ANOS_EOK)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Broadcast_Msg Set Error\n\r");
			return ANOS_ERROR;
		}

		r = anos_msg_send_to_task(f_msg_ptr);
		if (r != ANOS_EOK)
		{
			_usvc_err_num_add(f_srcSvcd_ptr);
			LOCAL_PRINTF("ERR: USvc_Send_Broadcast_Msg Send Error\n\r");
			return ANOS_ERROR;
		}

		_usvc_send_num_add(f_srcSvcd_ptr);
		return ANOS_EOK;
	}

	/*-------------------------------------------------------*\
						//* uSVC Task API
	\*-------------------------------------------------------*/

	/**
	 * @brief 获取微服务内任务总状态
	 * @details 检查微服务描述符中所有任务的状态,统计普通任务和定时任务的运行状态,
	 *          并根据状态分布返回任务的总状态.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针
	 *                    - \b 非 NULL: 有效的微服务描述符指针
	 *                    - \b NULL: 无效指针
	 *
	 * @return anos_usvc_task_status_t 任务总状态
	 *         - \b e_uSvcTaskStatus_none: 无任务(普通任务和定时任务均为空)
	 *         - \b e_uSvcTaskStatus_allStopped: 所有任务均停止(状态为 e_tStatus_pool 或 e_twtStatus_pool)
	 *         - \b e_uSvcTaskStatus_allRunning: 所有任务均运行中或等待中(状态为 e_tStatus_running e_tStatus_waiting 或 e_twtStatus_running)
	 *         - \b e_uSvcTaskStatus_inter: 存在中间状态任务(状态非运行/停止)
	 *         - \b e_uSvcTaskStatus_error: 状态异常
	 *
	 * @note - 当所有任务状态为 e_tStatus_pool 或 e_twtStatus_pool 时,返回 e_uSvcTaskStatus_allStopped.
	 *       - 当所有任务状态为 e_tStatus_running e_tStatus_waiting 或 e_twtStatus_running 时,返回 e_uSvcTaskStatus_allRunning.
	 *       - 函数假设任务状态枚举(e_tStatus 和 e_twtStatus)已正确定义,未对状态值进行额外验证.
	 *
	 * @see anos_usvcd_t, anos_usvc_task_status_t, anos_tminfo_t, anos_tw_taskmd_t
	 */
	anos_usvc_task_status_t anos_usvc_get_all_task_status(anos_usvcd_t *f_usvcd_ptr)
	{

		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USVC Task Status Assert Invalid");
			return e_uSvcTaskStatus_error;
		}

		anos_tminfo_t *tinfoC_it_ptr;
		anos_tminfo_t *tinfoC_tmp_ptr;
		anos_tminfo_t *twTinfoC_it_ptr;
		anos_tminfo_t *twTinfoC_tmp_ptr;

		anos_list_t *tinfoList_ptr = &(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTminfoList);
		anos_list_t *twTinfoList_ptr = &(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTwTminfoList);

		uint32_t runningCnt = 0;
		uint32_t stoppedCnt = 0;
		uint32_t interCnt = 0;
		anos_bool_t isNoTask = ANOS_TRUE;

		anos_tw_taskmd_t *tmpTwTaskmd_ptr;

		anos_tminfo_list_foreach_entry_safe(tinfoList_ptr, tinfoC_it_ptr, tinfoC_tmp_ptr)
		{
			anos_taskmd_t *tmpTaskmd_ptr = tinfoC_it_ptr->u.m_taskmd_ptr;
			anos_taskd_t *tmpTaskd_ptr = tmpTaskmd_ptr->m_taskd_ptr;

			if (tmpTaskd_ptr != ANOS_NULL)
			{
				if (tmpTaskd_ptr->m_tInfo.m_tStatus == e_tStatus_running ||
					tmpTaskd_ptr->m_tInfo.m_tStatus == e_tStatus_waiting)
				{
					runningCnt++;
				}
				else if (tmpTaskd_ptr->m_tInfo.m_tStatus == e_tStatus_pool)
				{
					stoppedCnt++;
				}
				else
				{
					interCnt++;
				}
				isNoTask = ANOS_FALSE;
			}
		}
		anos_tminfo_list_foreach_entry_safe(twTinfoList_ptr, twTinfoC_it_ptr, twTinfoC_tmp_ptr)
		{
			anos_tw_taskmd_t *tmpTwTaskmd_ptr = twTinfoC_it_ptr->u.m_twTaskmd_ptr;
			anos_tw_taskd_t *tmpTwTaskd_ptr = tmpTwTaskmd_ptr->m_twTaskd_ptr;

			if (tmpTwTaskmd_ptr != ANOS_NULL)
			{
				if (tmpTwTaskd_ptr->m_tInfo.m_tStatus == e_twtStatus_running)
				{
					runningCnt++;
				}
				else if (tmpTwTaskd_ptr->m_tInfo.m_tStatus == e_twtStatus_pool)
				{
					stoppedCnt++;
				}
				else
				{
					interCnt++;
				}
				isNoTask = ANOS_FALSE;
			}
		}

		if (isNoTask == ANOS_TRUE)
		{
			// 无任务
			return e_uSvcTaskStatus_none;
		}

		if (interCnt > 0)
		{
			// 存在中间态任务
			return e_uSvcTaskStatus_inter;
		}
		else
		{
			if (runningCnt == 0)
			{
				// 所有任务都停止
				return e_uSvcTaskStatus_allStopped;
			}
			else if (runningCnt > 0 && stoppedCnt == 0)
			{
				// 存在运行中任务
				return e_uSvcTaskStatus_allRunning;
			}
			else
			{
				// 出错
				LOCAL_PRINTF("ERR: USVC[%s] Task Status Assert Error", f_usvcd_ptr->m_uSvcName);
				return e_uSvcTaskStatus_error;
			}
		}

		LOCAL_PRINTF("ERR: USVC[%s] Task Status Assert Error", f_usvcd_ptr->m_uSvcName);
		return e_uSvcTaskStatus_error;
	}

	/**
	 * @brief 清空微服务任务链表
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针
	 * @return anos_err_t
	 * @note 当守护任务中的删除完成断言后需要调用此函数清空微服务描
	 * 		述符内的任务列表
	 */
	anos_err_t anos_usvc_clear_task_list(anos_usvcd_t *f_usvcd_ptr)
	{
		anos_err_t r = ANOS_EOK;

		anos_tminfo_t *tinfoC_it_ptr;
		anos_tminfo_t *tinfoC_tmp_ptr;
		anos_tminfo_t *twTinfoC_it_ptr;
		anos_tminfo_t *twTinfoC_tmp_ptr;

		anos_list_t *tinfoList_ptr = &(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTminfoList);
		anos_list_t *twTinfoList_ptr = &(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTwTminfoList);

		anos_tminfo_list_foreach_entry_safe(tinfoList_ptr, tinfoC_it_ptr, tinfoC_tmp_ptr)
		{
			anos_taskmd_t *tmpTaskmd_ptr = tinfoC_it_ptr->u.m_taskmd_ptr;
			anos_taskd_t *tmpTaskd_ptr = tmpTaskmd_ptr->m_taskd_ptr;
			if (tinfoC_it_ptr != ANOS_NULL)
			{
				anos_tminfo_list_del(tinfoList_ptr, &(tinfoC_it_ptr->m_tminfoNode));
				anos_tminfo_free(tinfoC_it_ptr);
			}
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc Del Task[%s] Error\n\r", tmpTaskd_ptr->m_tName);
				return ANOS_ERROR;
			}
		}

		anos_tminfo_list_foreach_entry_safe(twTinfoList_ptr, twTinfoC_it_ptr, twTinfoC_tmp_ptr)
		{

			anos_tw_taskmd_t *tmpTwTaskmd_ptr = twTinfoC_it_ptr->u.m_twTaskmd_ptr;
			anos_tw_taskd_t *tmpTwTaskd_ptr = tmpTwTaskmd_ptr->m_twTaskd_ptr;

			if (twTinfoC_it_ptr != ANOS_NULL)
			{
				anos_tminfo_list_del(twTinfoList_ptr, &(twTinfoC_it_ptr->m_tminfoNode));
				anos_tminfo_free(twTinfoC_it_ptr);
			}
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc Del Tw Task[%s] Error\n\r", tmpTwTaskd_ptr->m_tName);
				return ANOS_ERROR;
			}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 微服务删除所有任务
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针
	 * @return anos_err_t
	 * @note 此函数一般在微服务 deinit 函数内调用,用来删除微服务
	 * 		相关任务,其原理就是遍历微服务的两个任务管理链表然后删除之
	 * 		注意此链表节点并不会被删除,直到守护任务确认后才会被删除
	 * 		这也导致了服务被销毁(Destroy)后需要重新创建(Creat)
	 */
	anos_err_t anos_usvc_del_all_task(anos_usvcd_t *f_usvcd_ptr)
	{
		anos_err_t r = ANOS_EOK;

		anos_tminfo_t *tinfoC_it_ptr;
		anos_tminfo_t *tinfoC_tmp_ptr;
		anos_tminfo_t *twTinfoC_it_ptr;
		anos_tminfo_t *twTinfoC_tmp_ptr;

		anos_list_t *tinfoList_ptr = &(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTminfoList);
		anos_list_t *twTinfoList_ptr = &(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTwTminfoList);

		anos_tminfo_list_foreach_entry_safe(tinfoList_ptr, tinfoC_it_ptr, tinfoC_tmp_ptr)
		{
			anos_taskmd_t *tmpTaskmd_ptr = tinfoC_it_ptr->u.m_taskmd_ptr;
			anos_taskd_t *tmpTaskd_ptr = tmpTaskmd_ptr->m_taskd_ptr;

			if (tmpTaskd_ptr != ANOS_NULL)
			{
				r = ANOS_Task_Del(tmpTaskmd_ptr);
			}
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc Del Task[%s] Error\n\r", tmpTaskd_ptr->m_tName);
				return ANOS_ERROR;
			}
		}

		anos_tminfo_list_foreach_entry_safe(twTinfoList_ptr, twTinfoC_it_ptr, twTinfoC_tmp_ptr)
		{
			anos_tw_taskmd_t *tmpTwTaskmd_ptr = twTinfoC_it_ptr->u.m_twTaskmd_ptr;
			anos_tw_taskd_t *tmpTwTaskd_ptr = tmpTwTaskmd_ptr->m_twTaskd_ptr;

			if (tmpTwTaskd_ptr != ANOS_NULL)
			{
				r = ANOS_Tw_Task_Del(tmpTwTaskmd_ptr);
			}
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: USvc Del Tw Task[%s] Error\n\r", tmpTwTaskd_ptr->m_tName);
				return ANOS_ERROR;
			}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief anos_usvc_del_all_task 的中断屏蔽版本
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针
	 * @return anos_err_t
	 * @note 中断屏蔽
	 */
	anos_err_t anos_usvc_del_all_task_itmask(anos_usvcd_t *f_usvcd_ptr)
	{
		anos_err_t r;
		_critical_sec_start();
		r = anos_usvc_del_all_task(f_usvcd_ptr);
		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: anos_usvc_del_all_task_itmask Error [ItMask]\n\r");
			_critical_sec_end();
			return ANOS_ERROR;
		}
		_critical_sec_end();
		return ANOS_EOK;
	}

	/**
	 * @brief       持续调度任务,直到指定服务进入运行状态
	 * @details     该函数会循环调用任务调度器 `ANOS_Task_Dispatch()`,并检查传入的用户服务状态.
	 * 只有当指定服务的状态 `m_uSvcStatus` 变为 `e_uSvcStatus_running` 时,函数才会返回.
	 * @param[in]   f_usvcd_ptr 指向目标用户服务的描述符指针.
	 * @return      返回操作结果:
	 * - ANOS_EOK: 成功, 目标服务已进入运行状态.
	 * - ANOS_ERROR: 失败, 通常因为输入参数 `f_usvcd_ptr` 为空或底层任务调度出错.
	 * @note        这是一个阻塞式函数.如果目标服务由于某些原因永远无法进入运行状态,
	 * 此函数将陷入死循环,导致系统阻塞.请谨慎使用.
	 */
	anos_err_t ANOS_USvc_Task_Dispatch_Till_Running(anos_usvcd_t *f_usvcd_ptr)
	{
		anos_err_t r;

		if (f_usvcd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_USvc_Task_Dispatch_Till_Running Invalid\n\r");
			return ANOS_ERROR;
		}

		do
		{
			r = ANOS_Task_Dispatch();
			if (r != ANOS_EOK)
			{
				LOCAL_PRINTF("ERR: ANOS_USvc_Task_Dispatch_Till_Running Dispatch Error!\n\r");
				return ANOS_ERROR;
			}
		} while (f_usvcd_ptr->m_uSvcInfo.m_uSvcStatus != e_uSvcStatus_running);

		return ANOS_EOK;
	}

	/**
	 * @brief 注册微服务守护任务
	 * @details 为指定的微服务注册一个守护任务,创建并初始化任务管理描述符,并将其绑定到微服务描述符中.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskName 任务名称,类型为 uint8_t[ANOS_TASK_NAME_MAXLEN]
	 *        有效参数:
	 *        - \b 非 NULL: 长度不超过 ANOS_TASK_NAME_MAXLEN 的任务名称
	 * @param f_taskType 任务类型,类型为 anos_task_type_t
	 *        有效参数:
	 *        - \b 有效的 anos_task_type_t 枚举值
	 * @param f_priority 任务优先级,类型为 anos_task_priority_t
	 *        有效参数:
	 *        - \b 有效的 anos_task_priority_t 枚举值
	 * @param f_taskServiceFun_ptr 任务服务函数指针,类型为 anos_task_svc_fun_ptr_t
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务服务函数
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_task_fun_param_ptr 任务服务函数参数指针,类型为 void*
	 *        有效参数:
	 *        - \b 任意指针或 NULL: 任务服务函数的参数
	 * @param f_taskAssertFun_ptr 任务断言函数指针,类型为 anos_task_assert_fun_ptr_t
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务断言函数
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_task_assert_fun_param_ptr 任务断言函数参数指针,类型为 void*
	 *        有效参数:
	 *        - \b 任意指针或 NULL: 任务断言函数的参数
	 * @return anos_taskmd_t*
	 *         - \b 非 NULL: 成功注册的任务管理描述符指针
	 *         - \b ANOS_NULL: 注册失败(参数无效或任务注册失败)
	 *
	 * @note - 操作通过 ANOS_Task_Reg_ItMask 实现,内部包含临界区保护,确保线程安全.
	 *       - 守护任务用于管理微服务的生命周期,需确保任务名称 类型和优先级有效.
	 *       - 调用者需确保 f_usvcd_ptr f_taskServiceFun_ptr 和 f_taskAssertFun_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Task_Reg_ItMask, anos_usvcd_t, anos_taskmd_t
	 */

	anos_taskmd_t *ANOS_USvc_Daemon_Task_Reg(anos_usvcd_t *f_usvcd_ptr,
											 uint8_t f_taskName[ANOS_TASK_NAME_MAXLEN],
											 anos_task_type_t f_taskType,
											 anos_task_priority_t f_priority,
											 anos_task_svc_fun_ptr_t f_taskServiceFun_ptr,
											 void *f_task_fun_param_ptr,
											 anos_task_assert_fun_ptr_t f_taskAssertFun_ptr,
											 void *f_task_assert_fun_param_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL ||
			f_taskServiceFun_ptr == ANOS_NULL ||
			f_taskAssertFun_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Daemon_Task_Reg Invalid\n\r");
			return ANOS_NULL;
		}
		anos_taskmd_t *r_taskmd_ptr;
		r_taskmd_ptr = ANOS_Task_Reg_ItMask(f_taskName,
											f_taskType,
											f_priority,
											f_taskServiceFun_ptr,
											f_task_fun_param_ptr,
											f_taskAssertFun_ptr,
											f_task_assert_fun_param_ptr,
											ANOS_NULL,
											ANOS_NULL,
											ANOS_NULL,
											ANOS_NULL);
		if (r_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Daemon_Task_Reg Error\n\r");
			return ANOS_NULL;
		}

		return (r_taskmd_ptr);
	}

	/**
	 * @brief 注册微服务常规任务
	 * @details 为指定的微服务注册一个常规任务,创建并初始化任务管理描述符,用于微服务的任务执行.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskName 任务名称,类型为 uint8_t[ANOS_TASK_NAME_MAXLEN]
	 *        有效参数:
	 *        - \b 非 NULL: 长度不超过 ANOS_TASK_NAME_MAXLEN 的任务名称
	 * @param f_taskType 任务类型,类型为 anos_task_type_t
	 *        有效参数:
	 *        - \b 有效的 anos_task_type_t 枚举值
	 * @param f_priority 任务优先级,类型为 anos_task_priority_t
	 *        有效参数:
	 *        - \b 有效的 anos_task_priority_t 枚举值
	 * @param f_taskServiceFun_ptr 任务服务函数指针,类型为 anos_task_svc_fun_ptr_t
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务服务函数
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_task_fun_param_ptr 任务服务函数参数指针,类型为 void*
	 *        有效参数:
	 *        - \b 任意指针或 NULL: 任务服务函数的参数
	 * @param f_taskAssertFun_ptr 任务断言函数指针,类型为 anos_task_assert_fun_ptr_t
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务断言函数
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_task_assert_fun_param_ptr 任务断言函数参数指针,类型为 void*
	 *        有效参数:
	 *        - \b 任意指针或 NULL: 任务断言函数的参数
	 * @return anos_taskmd_t*
	 *         - \b 非 NULL: 成功注册的任务管理描述符指针
	 *         - \b ANOS_NULL: 注册失败(参数无效或任务注册失败)
	 *
	 * @note - 操作通过 ANOS_Task_Reg_ItMask 实现,内部包含临界区保护,确保线程安全.
	 *       - 常规任务用于微服务的业务逻辑执行,需确保任务名称 类型和优先级有效.
	 *       - 调用者需确保 f_usvcd_ptr f_taskServiceFun_ptr 和 f_taskAssertFun_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Task_Reg_ItMask, anos_usvcd_t, anos_taskmd_t
	 */
	anos_taskmd_t *ANOS_USvc_Task_Reg(anos_usvcd_t *f_usvcd_ptr,
									  uint8_t f_taskName[ANOS_TASK_NAME_MAXLEN],
									  anos_task_type_t f_taskType,
									  anos_task_priority_t f_priority,
									  anos_task_svc_fun_ptr_t f_taskServiceFun_ptr,
									  void *f_task_fun_param_ptr,
									  anos_task_assert_fun_ptr_t f_taskAssertFun_ptr,
									  void *f_task_assert_fun_param_ptr,
									  anos_task_init_fun_ptr_t f_tInitFun_ptr,
									  void *f_tInitFunPara_ptr,
									  anos_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
									  void *f_tDeinitFunPara_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL ||
			f_taskServiceFun_ptr == ANOS_NULL ||
			f_taskAssertFun_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Reg Invalid\n\r");
			return ANOS_NULL;
		}
		anos_taskmd_t *r_taskmd_ptr;
		r_taskmd_ptr = ANOS_Task_Reg_ItMask(f_taskName,
											f_taskType,
											f_priority,
											f_taskServiceFun_ptr,
											f_task_fun_param_ptr,
											f_taskAssertFun_ptr,
											f_task_assert_fun_param_ptr,
											f_tInitFun_ptr,
											f_tInitFunPara_ptr,
											f_tDeinitFun_ptr,
											f_tDeinitFunPara_ptr);
		if (r_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Reg Error\n\r");
			return ANOS_NULL;
		}
		return (r_taskmd_ptr);
	}

	/**
	 * @brief 注册微服务时间轮任务
	 * @details 为指定微服务注册一个时间轮任务,创建并初始化时间轮任务管理描述符,用于执行周期性或定时任务.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 微服务描述符指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskName 任务名称,类型为 uint8_t[ANOS_TW_TASK_NAME_MAXLEN]
	 *        有效参数:
	 *        - \b 非 NULL: 长度不超过 ANOS_TW_TASK_NAME_MAXLEN 的字符串
	 * @param f_taskServiceFun_ptr 时间轮任务服务函数指针,类型为 anos_tw_task_svc_fun_ptr_t
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务服务函数指针
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_task_fun_param_ptr 任务服务函数参数指针,类型为 void*
	 *        有效参数:
	 *        - \b 任意指针或 NULL: 传递给任务服务函数的参数
	 * @param f_execOffsetInTick 任务首次执行的偏移时间(以 tick 为单位),类型为 anos_tick_t
	 *        有效参数:
	 *        - \b 非负值: 任务加入后首次执行的延迟时间
	 * @param f_periodInTick 任务执行周期(以 tick 为单位),类型为 anos_tick_t
	 *        有效参数:
	 *        - \b 非负值: 任务重复执行的间隔时间(0 表示非周期性任务)
	 * @param f_tInitFun_ptr 时间轮任务初始化函数指针,类型为 anos_tw_task_init_fun_ptr_t
	 *        有效参数:
	 *        - \b 非 NULL 或 NULL: 任务初始化函数指针
	 * @param f_tInitFunPara_ptr 时间轮任务初始化函数参数指针,类型为 void*
	 *        有效参数:
	 *        - \b 任意指针或 NULL: 传递给初始化函数的参数
	 * @param f_tDeinitFun_ptr 时间轮任务逆初始化函数指针,类型为 anos_tw_task_deinit_fun_ptr_t
	 *        有效参数:
	 *        - \b 非 NULL 或 NULL: 任务逆初始化函数指针
	 * @param f_tDeinitFunPara_ptr 时间轮任务逆初始化函数参数指针,类型为 void*
	 *        有效参数:
	 *        - \b 任意指针或 NULL: 传递给逆初始化函数的参数
	 * @return anos_tw_taskmd_t*
	 *         - \b 非 NULL: 成功注册的时间轮任务管理描述符指针
	 *         - \b ANOS_NULL: 注册失败(参数无效或任务注册失败)
	 *
	 * @note - 通过 ANOS_Tw_Task_Reg_ItMask 实现,内部包含临界区保护,确保线程安全.
	 *       - 时间轮任务适用于微服务的定时或周期性任务,需确保任务名称 微服务描述符和服务函数指针有效.
	 *       - 若注册失败,错误日志会记录详细信息,便于调试.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_taskServiceFun_ptr 非空,否则注册失败.
	 *
	 * @see ANOS_Tw_Task_Reg_ItMask, anos_usvcd_t, anos_tw_taskmd_t
	 */
	anos_tw_taskmd_t *ANOS_USvc_Tw_Task_Reg(anos_usvcd_t *f_usvcd_ptr,
											uint8_t f_taskName[ANOS_TW_TASK_NAME_MAXLEN],
											anos_tw_task_svc_fun_ptr_t f_taskServiceFun_ptr,
											void *f_task_fun_param_ptr,
											anos_tick_t f_execOffsetInTick,
											anos_tick_t f_periodInTick,
											anos_tw_task_init_fun_ptr_t f_tInitFun_ptr,
											void *f_tInitFunPara_ptr,
											anos_tw_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
											void *f_tDeinitFunPara_ptr)
	{
		if (f_usvcd_ptr == ANOS_NULL || f_taskServiceFun_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Reg Invalid\n\r");
			return ANOS_NULL;
		}

		anos_tw_taskmd_t *r_tw_taskmd_ptr;
		r_tw_taskmd_ptr = ANOS_Tw_Task_Reg_ItMask(f_taskName,
												  f_taskServiceFun_ptr,
												  f_task_fun_param_ptr,
												  f_execOffsetInTick,
												  f_periodInTick,
												  f_tInitFun_ptr,
												  f_tInitFunPara_ptr,
												  f_tDeinitFun_ptr,
												  f_tDeinitFunPara_ptr);
		if (r_tw_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Reg Error\n\r");
			return ANOS_NULL;
		}
		return (r_tw_taskmd_ptr);
	}

	/**
	 * @brief 添加微服务守护任务
	 * @details 将指定的守护任务添加到系统中,通过任务管理描述符与微服务描述符关联,确保守护任务正确绑定到微服务.
	 *          操作受临界区保护,以确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 包含有效守护任务描述符的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskmd_ptr 用户提供的任务管理描述符指针,类型为 anos_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 必须与 f_usvcd_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr 匹配的任务管理描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 守护任务添加成功
	 *         - \b ANOS_ERROR: 添加失败(参数无效 任务不匹配或任务添加失败)
	 *
	 * @note - 操作包含临界区保护 (ANOS_Task_Add_ItMask).
	 *       - 要求 f_taskmd_ptr 与 f_usvcd_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr 一致,否则返回 ANOS_ERROR.
	 *       - 调用 ANOS_Task_Add 执行任务添加,依赖其正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_taskmd_ptr 非空,且任务描述符匹配.
	 *
	 * @see ANOS_Task_Add, anos_usvcd_t, anos_taskmd_t
	 */
	anos_err_t ANOS_USvc_Daemon_Task_Add(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr)
	{
		anos_err_t r;
		if (f_usvcd_ptr == ANOS_NULL || f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Daemon_Task_Add Invalid\n\r");
			return ANOS_ERROR;
		}

		if (f_usvcd_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr != f_taskmd_ptr)
		{
			// 添加守护任务不匹配
			LOCAL_PRINTF("ERR: USvc_Daemon_Task_Add Task Error\n\r");
			return ANOS_ERROR;
		}

		r = ANOS_Task_Add_ItMask(f_usvcd_ptr->m_uSvcDaemon.m_uSvcDaemonTaskmd_ptr);

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: USvc_Daemon_Task_Add Error\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 微服务添加任务
	 * @details 将用户提供的任务管理描述符添加到微服务,并将其记录到微服务的任务管理链表中.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 包含有效任务管理链表的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskmd_ptr 用户提供的任务管理描述符指针,类型为 anos_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 任务添加成功
	 *         - \b ANOS_ERROR: 任务添加失败(参数无效或任务添加失败)
	 *
	 * @note - 操作包含临界区保护 (_critical_sec_start/_critical_sec_end & ANOS_Task_Add_ItMask).
	 *       - 任务添加后,会自动将其记录到微服务的任务管理链表 (m_uSvcTminfoList) 中.
	 *       - 依赖 ANOS_Task_Add 和 anos_tminfo_alloc 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_taskmd_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Task_Add, anos_tminfo_alloc, anos_tminfo_copy, anos_tminfo_list_add_tail
	 */
	anos_err_t ANOS_USvc_Task_Add(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr)
	{
		anos_err_t r;
		anos_tminfo_t *tminfo_ptr;

		if (f_usvcd_ptr == ANOS_NULL || f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Add Invalid\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = ANOS_Task_Add_ItMask(f_taskmd_ptr);
		if (r == ANOS_ERROR)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: USvc_Task_Add Error\n\r");
			return ANOS_ERROR;
		}

		tminfo_ptr = anos_tminfo_alloc();
		if (tminfo_ptr == ANOS_NULL)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: USvc_Task_Add tminfo_alloc Error\n\r");
			return ANOS_ERROR;
		}

		anos_tminfo_copy(tminfo_ptr, f_taskmd_ptr, e_tminfoType_taskmd);
		anos_tminfo_list_add_tail(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTminfoList), &(tminfo_ptr->m_tminfoNode));
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 微服务添加时间轮任务
	 * @details 将用户提供的时间轮任务管理描述符添加到微服务,并将其记录到微服务的时间轮任务管理链表中.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 包含有效时间轮任务管理链表的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_twTaskmd_ptr 用户提供的时间轮任务管理描述符指针,类型为 anos_tw_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的时间轮任务管理描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 时间轮任务添加成功
	 *         - \b ANOS_ERROR: 时间轮任务添加失败(参数无效或任务添加失败)
	 *
	 * @note - 操作包含临界区保护 (_critical_sec_start/_critical_sec_end & ANOS_Tw_Task_Add_ItMask).
	 *       - 任务添加后,会自动将其记录到微服务的时间轮任务管理链表 (m_uSvcTwTminfoList) 中.
	 *       - 依赖 ANOS_Tw_Task_Add 和 anos_tminfo_alloc 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_twTaskmd_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Tw_Task_Add, anos_tminfo_alloc, anos_tminfo_copy, anos_tminfo_list_add_tail
	 */
	anos_err_t ANOS_USvc_Tw_Task_Add(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_err_t r;
		anos_tminfo_t *twTminfo_ptr;

		if (f_usvcd_ptr == ANOS_NULL || f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Add Invalid\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = ANOS_Tw_Task_Add_ItMask(f_twTaskmd_ptr);
		if (r == ANOS_ERROR)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Add Error\n\r");
			return ANOS_ERROR;
		}

		twTminfo_ptr = anos_tminfo_alloc();
		if (twTminfo_ptr == ANOS_NULL)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Add tminfo_alloc Error\n\r");
			return ANOS_ERROR;
		}

		anos_tminfo_copy(twTminfo_ptr, f_twTaskmd_ptr, e_tminfoType_twTaskmd);
		anos_tminfo_list_add_tail(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTwTminfoList), &(twTminfo_ptr->m_tminfoNode));
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 微服务删除任务
	 * @details 从微服务中删除指定的任务管理描述符,并从微服务的任务管理链表中移除相关记录.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 包含有效任务管理链表的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskmd_ptr 用户提供的任务管理描述符指针,类型为 anos_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符,且必须是通过 ANOS_USvc_Task_Add 添加的任务
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 任务删除成功
	 *         - \b ANOS_ERROR: 任务删除失败(参数无效 任务未找到或删除失败)
	 *
	 * @note - 操作包含临界区保护 (_critical_sec_start/_critical_sec_end & ANOS_Task_Del_ItMask).
	 *       - 仅允许删除通过 ANOS_USvc_Task_Add 添加的任务,仅注册任务不可删除.
	 *       - 删除任务后,会从微服务的任务管理链表 (m_uSvcTminfoList) 中移除对应记录并释放内存.
	 *       - 依赖 ANOS_Task_Del 和 anos_tminfo_free 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_taskmd_ptr 非空,且任务已添加.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Task_Del, anos_tminfo_list_del, anos_tminfo_free, ANOS_USvc_Task_Add
	 */
	anos_err_t ANOS_USvc_Task_Del(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr)
	{
		anos_err_t r;
		anos_tminfo_t *itTminfo_ptr;
		anos_tminfo_t *tmpCTminfo_ptr;

		if (f_usvcd_ptr == ANOS_NULL || f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Del Invalid\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = ANOS_Task_Del_ItMask(f_taskmd_ptr);
		if (r == ANOS_ERROR)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: USvc_Task_Del Del Error \n\r");
			return ANOS_ERROR;
		}

		anos_tminfo_list_foreach_entry_safe(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTminfoList),
											itTminfo_ptr,
											tmpCTminfo_ptr)
		{
			if (itTminfo_ptr->u.m_taskmd_ptr == f_taskmd_ptr && itTminfo_ptr->m_tminfoType == e_tminfoType_taskmd)
			{
				anos_tminfo_list_del(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTminfoList), &(itTminfo_ptr->m_tminfoNode));
				anos_tminfo_free(itTminfo_ptr);
				_critical_sec_end();
				return ANOS_EOK;
			}
		}
		_critical_sec_end();

		LOCAL_PRINTF("ERR: USvc_Task_Del Free Error \n\r");
		return ANOS_ERROR;
	}

	/**
	 * @brief 微服务删除时间轮任务
	 * @details 从微服务中删除指定的时间轮任务管理描述符,并从微服务的时间轮任务管理链表中移除相关记录.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 包含有效时间轮任务管理链表的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_twTaskmd_ptr 用户提供的时间轮任务管理描述符指针,类型为 anos_tw_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的时间轮任务管理描述符,且必须是通过 ANOS_USvc_Tw_Task_Add 添加的任务
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 时间轮任务删除成功
	 *         - \b ANOS_ERROR: 时间轮任务删除失败(参数无效 任务未找到或删除失败)
	 *
	 * @note - 操作包含临界区保护 (_critical_sec_start/_critical_sec_end & ANOS_Tw_Task_Del_ItMask).
	 *       - 仅允许删除通过 ANOS_USvc_Tw_Task_Add 添加的时间轮任务.仅注册任务不可删除.
	 *       - 删除任务后,会从微服务的时间轮任务管理链表 (m_uSvcTwTminfoList) 中移除对应记录并释放内存.
	 *       - 依赖 ANOS_Tw_Task_Del 和 anos_tminfo_free 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_twTaskmd_ptr 非空,且任务已添加.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Tw_Task_Del, anos_tminfo_list_del, anos_tminfo_free, ANOS_USvc_Tw_Task_Add
	 */
	anos_err_t ANOS_USvc_Tw_Task_Del(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_err_t r;
		anos_tminfo_t *itTminfo_ptr;
		anos_tminfo_t *tmpCTminfo_ptr;

		if (f_usvcd_ptr == ANOS_NULL || f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Del Invalid\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = ANOS_Tw_Task_Del_ItMask(f_twTaskmd_ptr);
		if (r == ANOS_ERROR)
		{
			_critical_sec_end();
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Del Del Error \n\r");
			return ANOS_ERROR;
		}

		anos_tminfo_list_foreach_entry_safe(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTwTminfoList),
											itTminfo_ptr,
											tmpCTminfo_ptr)
		{
			if (itTminfo_ptr->u.m_twTaskmd_ptr == f_twTaskmd_ptr && itTminfo_ptr->m_tminfoType == e_tminfoType_twTaskmd)
			{
				anos_tminfo_list_del(&(f_usvcd_ptr->m_uSvcDaemon.m_uSvcTwTminfoList), &(itTminfo_ptr->m_tminfoNode));
				anos_tminfo_free(itTminfo_ptr);
				_critical_sec_end();
				return ANOS_EOK;
			}
		}
		_critical_sec_end();

		LOCAL_PRINTF("ERR: USvc_Tw_Task_Del Del Free \n\r");
		return ANOS_ERROR;
	}

	/**
	 * @brief 微服务挂起任务
	 * @details 挂起微服务中指定的任务管理描述符,使其暂停执行.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskmd_ptr 用户提供的任务管理描述符指针,类型为 anos_taskmd *
	 * 		  有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 任务挂起成功
	 *         - \b ANOS_ERROR: 任务挂起失败(参数无效或挂起失败)
	 *
	 * @note - 操作包含临界区保护 (ANOS_Task_Suspend_ItMask).
	 *       - 依赖 ANOS_Task_Suspend 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_taskmd_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Task_Suspend
	 */
	anos_err_t ANOS_USvc_Task_Suspend(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr)
	{
		anos_err_t r;

		if (f_usvcd_ptr == ANOS_NULL || f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Suspend Invalid\n\r");
			return ANOS_ERROR;
		}

		r = ANOS_Task_Suspend_ItMask(f_taskmd_ptr);

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Suspend Error \n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 微服务挂起时间轮任务
	 * @details 挂起微服务中指定的时间轮任务管理描述符,使其暂停执行.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_twTaskmd_ptr 用户提供的时间轮任务管理描述符指针,类型为 anos_tw_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的时间轮任务管理描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 时间轮任务挂起成功
	 *         - \b ANOS_ERROR: 时间轮任务挂起失败(参数无效或挂起失败)
	 *
	 * @note - 操作包含临界区保护 (ANOS_Tw_Task_Suspend_ItMask).
	 *       - 依赖 ANOS_Tw_Task_Suspend 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_twTaskmd_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Tw_Task_Suspend
	 */
	anos_err_t ANOS_USvc_Tw_Task_Suspend(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_err_t r;

		if (f_usvcd_ptr == ANOS_NULL || f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Suspend Invalid\n\r");
			return ANOS_ERROR;
		}

		r = ANOS_Tw_Task_Suspend_ItMask(f_twTaskmd_ptr);

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Suspend Error \n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 微服务恢复任务
	 * @details 恢复微服务中指定的任务管理描述符,使其继续执行.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_taskmd_ptr 用户提供的任务管理描述符指针,类型为 anos_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的任务管理描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 任务恢复成功
	 *         - \b ANOS_ERROR: 任务恢复失败(参数无效或恢复失败)
	 *
	 * @note - 操作包含临界区保护 (ANOS_Task_Resume_ItMask).
	 *       - 依赖 ANOS_Task_Resume 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_taskmd_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Task_Resume
	 */
	anos_err_t ANOS_USvc_Task_Resume(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr)
	{
		anos_err_t r;

		if (f_usvcd_ptr == ANOS_NULL || f_taskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Resume Invalid\n\r");
			return ANOS_ERROR;
		}

		r = ANOS_Task_Resume_ItMask(f_taskmd_ptr);

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: USvc_Task_Resume Error \n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 微服务恢复时间轮任务
	 * @details 恢复微服务中指定的时间轮任务管理描述符,使其继续执行.
	 *          操作受临界区保护,确保线程安全.
	 *
	 * @param f_usvcd_ptr 指向微服务描述符结构体的指针,类型为 anos_usvcd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的微服务描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @param f_twTaskmd_ptr 用户提供的时间轮任务管理描述符指针,类型为 anos_tw_taskmd_t*
	 *        有效参数:
	 *        - \b 非 NULL: 有效的时间轮任务管理描述符
	 *        - \b ANOS_NULL: 无效参数
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 时间轮任务恢复成功
	 *         - \b ANOS_ERROR: 时间轮任务恢复失败(参数无效或恢复失败)
	 *
	 * @note - 操作包含临界区保护 (ANOS_Tw_Task_Resume_ItMask)
	 *       - 依赖 ANOS_Tw_Task_Resume 的正确性.
	 *       - 调用者需确保 f_usvcd_ptr 和 f_twTaskmd_ptr 非空.
	 *       - 失败时记录错误日志,便于调试.
	 *
	 * @see ANOS_Tw_Task_Resume
	 */
	anos_err_t ANOS_USvc_Tw_Task_Resume(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr)
	{
		anos_err_t r;

		if (f_usvcd_ptr == ANOS_NULL || f_twTaskmd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Resume Invalid \n\r");
			return ANOS_ERROR;
		}

		r = ANOS_Tw_Task_Resume_ItMask(f_twTaskmd_ptr);

		if (r == ANOS_ERROR)
		{
			LOCAL_PRINTF("ERR: USvc_Tw_Task_Resume Error \n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}

	/**
	 * @brief 查找微服务是否已注册并处于活动状态
	 * @details 在全局微服务哈希表 g_anos_usvc_ht_ptr 中查找指定服务ID (f_usvcID) 的微服务是否已注册,
	 *          并检查其状态是否为运行或注册状态.操作通过 ANOS_USvc_Hash_Find_ID 实现,包含临界区保护以确保线程安全.
	 *
	 * @param f_usvcID 待查找的微服务ID,类型为 uint16_t
	 *        有效参数:
	 *        - \b 任意有效的 uint16_t 值(除 0xffff 外): 用于查找的服务ID
	 *        - \b 0xffff: 无效参数(非法服务ID)
	 * @return anos_bool_t
	 *         - \b ANOS_TRUE: 微服务已注册(存在于哈希表且状态为 running)
	 *         - \b ANOS_FALSE: 微服务未注册 状态为错误或参数无效
	 *
	 * @note - 通过 ANOS_USvc_Hash_Find_ID 进行查找,内部包含临界区保护 (ANOS_USvc_Hash_Find_ID内带有),确保线程安全.
	 *       - 禁止查找非法服务ID (0xffff),直接返回 ANOS_FALSE .
	 *       - 未找到服务或服务状态非 running 均返回 ANOS_FALSE,适用于验证服务可用性场景.
	 *       - 调用者需确保 f_usvcID 有效且不为 0xffff.
	 * 		 - 此函数建议在临界区内调用,防止服务的异步销毁带来影响
	 *
	 * @see ANOS_USvc_Hash_Find_ID, anos_usvcd_t, g_anos_usvc_ht_ptr
	 */
	anos_bool_t ANOS_USvc_Is_Svc_Active(uint16_t f_usvcID)
	{
		anos_usvcd_t *r_uSvc_ptr;

		//* 禁止查找非法服务ID
		if (f_usvcID == 0xffff)
		{
			LOCAL_PRINTF("ERR: ANOS_USvc_Is_Svc_Active Invalid ID[0xffff].\n\r");
			return ANOS_FALSE;
		}

		r_uSvc_ptr = ANOS_USvc_Hash_Find_ID(g_anos_usvc_ht_ptr, f_usvcID);
		if (r_uSvc_ptr == ANOS_NULL)
		{
			// LOCAL_PRINTF("ERR: ANOS_USvc_Is_Svc_Active found failed.\n\r");
			// 允许未查到
			return ANOS_FALSE;
		}

		//* 如果服务正在运行则返回ture
		if (r_uSvc_ptr->m_uSvcInfo.m_uSvcStatus == e_uSvcStatus_running)
		{
			return ANOS_TRUE;
		}

		return ANOS_FALSE;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
