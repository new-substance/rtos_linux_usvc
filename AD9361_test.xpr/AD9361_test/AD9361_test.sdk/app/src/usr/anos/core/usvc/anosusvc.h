//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-28 10:56:30
 * File Name: anosusvc.h
 * Module Name: anos u service (静态)
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-28
 * ------------------
 * Description:
 * 内核的主要服务都在 anos u service 内完成
 * 注意:
 * 1. 本系统中的微服务(uService)只作为资源分配的单位,例如网络转发微服务
 * 		(uSvc_forwarding0)内包含了 netDev0 和 netDev1 之间的所有转发任务,
 * 		而微服务只是将对应任务打包,方便初始化;而 MAC 层收发微服务内则包含了
 * 		MAC层收发包函数,相应收发队列指针,也有其他相关任务,这个微服务主要是
 * 		为了方便用户调用底层资源
 * 2. 微服务的类型(m_uSvcType)决定了其调用方式,而其私有操作(mu_uSvcPrv)则
 * 		提供了各种私有的操作方法以供上层使用.
 * 3. 微服务内部私有操作的初始化和逆初始化是必须提供的API,微服务仅支持注入(即一旦注册
 * 		一般情况下无法动态卸载),用户主要根据服务状态来判断服务是否可用
 * 4. 微服务间使用消息队列通信
 * 5. 对于轻量化嵌入式系统,微服务基本上不会频繁挂起,因此为了简洁性仅提供 creat 和 destroy
 * 		方法(其实是甲方催更写不完了,你要有能耐你就补上名字就叫 resume 和 suspend )
 * 6. 微服务在申请任务时要将任务就加入管理链表,方便逆初始化时删除,这是因为任务
 * 		由调度器管理,不支持突发的删除操作,因此服务的关闭和开启才有暂态过程;而对于
 * 		软件计时器或其他用户定义的支持实时操作的实例,就没有预设管理队列,由用户在
 * 		服务的init和deinit内自行管理.
 * 7. 微服务作为上层用户与底层交互的接口,也是资源分配的最大单位,其作为上层与下层的"中转站"
 * 		承担了上层 数据 指令 操作 的缓存和实现,举个例子: 网卡服务有自己的队列实例,上下层包
 * 		描述符会被切实地放在这些队列里以供调度.
 * 8. 对于服务间通信,内核帮忙实现消息分发,而用户应当自己处理服务接收到的消息,内核不对其做处理
 * 		我对用户服务的建议是开一个低优先级任务专门处理服务内的消息分发
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSSVC_H_PROTECT
#define __ANOSSVC_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoscatlmac.h"
#include "anosnetdev.h"
#include "anoshash.h"
#include "anoslist.h"
#include "anosmsg.h"
#include "anostask.h"
#include "anostw.h"
#include "anosffilter.h"
#include "anosfhub.h"
#include "xbsp_sgdma.h"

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

#define NSTACK_TX_LIST_NUM (16U)
#define NSTACK_RX_LIST_NUM (NSTACK_TX_LIST_NUM)
#define NSTACK_TX_LIST_E0_INDEX (0U)
#define NSTACK_TX_LIST_E1_INDEX (1U)
#define NSTACK_TX_LIST_HA_INDEX (2U)
#define NSTACK_RX_LIST_E0_INDEX (0U)
#define NSTACK_RX_LIST_E1_INDEX (1U)
#define NSTACK_RX_LIST_HA_INDEX (2U)
#define NSTACK_FILTER_NUM (NSTACK_RX_LIST_NUM)
#define NSTACK_FILTER_E0_INDEX (0U)
#define NSTACK_FILTER_E1_INDEX (1U)
#define NSTACK_FILTER_HA_INDEX (2U)
#define NSTACK_HUB_NUM (NSTACK_TX_LIST_NUM)
#define NSTACK_HUB_E0_INDEX (0U)
#define NSTACK_HUB_E1_INDEX (1U)
#define NSTACK_HUB_HA_INDEX (2U)

/**
 * @brief 判断 Svc 是否收到消息
 * @param f_usvcd_ptr 相关服务描述符指针
 */
#define anos_usvc_is_msg_received(f_usvcd_ptr) ((anos_bool_t)(!anos_list_is_empty((f_usvcd_ptr)->m_uSvcMsgCtrld.m_localMsgList_ptr)))

/**
 * @brief 判断 Svc 是否具有接收消息能力
 * @param f_usvcd_ptr 相关服务描述符指针
 */
#define anos_usvc_is_msg_compatible(f_usvcd_ptr) ((anos_bool_t)(!(!((f_usvcd_ptr)->m_uSvcMsgCtrld.m_msgProc_fun_ptr))))

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 微服务类型枚举
	 * @param anos_usvc_type_t 微服务类型
	 *        有效值:
	 *        - \b e_uSvcType_none 无类型,占位符
	 *        - \b e_uSvcType_hatrx 混合接入包收发处理类型
	 *        - \b e_uSvcType_ethtrx 以太网包收发处理类型
	 *        - \b e_uSvcType_nic 网卡类型,支持以太网和混合接入网卡设备
	 *        - \b e_uSvcType_nstack 网络协议栈类型, IP网络协议栈
	 *        - \b e_uSvcType_hamac 混合接入MAC层处理类型,处理混合接入的MAC层功能
	 *        - \b e_uSvcType_anosApp ANOS系统应用
	 *        - \b e_uSvcType_usrApp 用户应用
	 *        - \b e_uSvcType_dbg 调试类型,用于调试和诊断功能
	 * @note 该枚举定义了系统中支持的微服务类型:
	 *       - 用于标识不同功能的微服务
	 *       - 可通过用户扩展添加新的服务类型
	 */
	typedef enum
	{
		e_uSvcType_none = 0,

		e_uSvcType_hatrx,
		e_uSvcType_ethtrx,
		e_uSvcType_nic,
		e_uSvcType_hamac,
		e_uSvcType_nstack,
		e_uSvcType_anosApp,
		e_uSvcType_usrApp,
		e_uSvcType_dbg

		//... usr add
	} anos_usvc_type_t;

	/**
	 * @brief 微服务状态
	 * @param anos_usvc_status_t
	 *        有效参数:
	 *        - \b e_uSvcStatus_stopped 服务已停止
	 *        - \b e_uSvcStatus_starting 服务正在启动
	 *        - \b e_uSvcStatus_running 服务运行中
	 *        - \b e_uSvcStatus_error 服务出错
	 *        - \b e_uSvcStatus_shutting_down 服务正在关闭
	 * @note 服务状态需要用户自己去维护(考验你编程水平的时候到了)
	 */
	typedef enum
	{
		e_uSvcStatus_stopped = 0,  // 服务已停止
		e_uSvcStatus_starting,	   // 服务正在启动
		e_uSvcStatus_running,	   // 服务运行中
		e_uSvcStatus_error,		   // 服务出错
		e_uSvcStatus_shutting_down // 服务正在关闭
	} anos_usvc_status_t;

	/**
	 * @brief 微服务信息
	 * @param m_uSvcStatus 微服务状态
	 * @param m_isHealthy 微服务是否健康(未使用,没有维护-因为懒)
	 * @param m_errorCode 错误代码(参数见手册,但是我不一定会写手册,而
	 * 						且错误代码每个服务可能不同,你自己写吧)
	 */
	typedef struct
	{
		anos_usvc_status_t m_uSvcStatus;
		anos_bool_t m_isHealthy;
		uint32_t m_errorCode;
	} anos_usvc_info_t;

	/**
	 * @brief 数据包发送/接收服务的私有数据结构,用于管理收发器设备 队列 过滤器和回调函数.
	 * @param m_trxDev_ptr 指向收发器设备的指针,用于与硬件交互.
	 *        有效参数:
	 *        - \b 非空指针,指向有效的收发器设备.
	 * @param m_txWaitTransList_ptr 待发送数据包列表的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向包含 anos_pktd_t 节点的列表.
	 * @param m_rxWaitProcList_ptr 待处理接收数据包列表的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向包含 anos_pktd_t 节点的列表.
	 * @param m_ffEntryWaitMatchListFromUsr 等待匹配的过滤器条目链表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_ffilter_entry_t 节点.
	 * @param m_ffEntryMatchedListFromUsr 已匹配的过滤器条目链表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_ffilter_entry_t 节点.
	 * @param m_fhEntryListFromUsr 发送集线条目链表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_fhub_entry_t 节点.
	 * @param m_get_status 回调函数,用于获取服务状态.
	 *        有效参数:
	 *        - \b 非空函数指针,指向有效的状态获取函数.
	 * @param m_get_stats 回调函数,用于获取服务统计信息.
	 *        有效参数:
	 *        - \b 非空函数指针,指向有效的统计信息获取函数.
	 * @param m_err_callback 回调函数,用于处理错误事件.
	 *        有效参数:
	 *        - \b 非空函数指针,指向有效的错误处理函数.
	 * @return 无返回值(结构体定义).
	 * @note 此结构用于 e_uSvcType_ethtrx 类型的服务,负责接管硬件队列并为注册的服务分发数据包.
	 */
	typedef struct
	{
		//* 被代理的收发器设备和队列
		void *m_trxDev_ptr;
		anos_list_t *m_txWaitTransList_ptr; // (anos_pktd_t node) 数据包会被先收集到此MAC层队列然后执行发送
		anos_list_t *m_rxWaitProcList_ptr;	// (anos_pktd_t node) MAC层收到帧后会自动填充此队列,TRX服务监控此队列

		//* 过滤器分流链表 (TRX-Filter 分流服务) 此服务一般接管硬件发送和接收队列,为注册的服务分发数据包
		anos_list_t m_ffEntryWaitMatchListFromUsr; // (anos_ffilter_entry_t node)
		anos_list_t m_ffEntryMatchedListFromUsr;   // (anos_ffilter_entry_t node)
		//* 发送集线条目链表 (TRX-Tx 发送服务)
		anos_list_t m_fhEntryListFromUsr; // (anos_fhub_entry_t node)

		//* 状态获取与回调
		void (*m_get_status)(void);
		void (*m_get_stats)(void);
		void (*m_err_callback)(void);
	} anos_usvc_prv_ethtrx_t; // e_uSvcType_ethtrx

	/**
	 * @brief 混合接入数据包发送/接收服务的私有数据结构,用于管理收发器队列 过滤器和回调函数.
	 * @param m_cat_sgdma_devd_ptr 混合接入 CAT DMA设备指针
	 * 		  有效参数:
	 * 		  - \b 非空指针,指向有效的CAT_DMA设备
	 * @param m_queue_cat_trans_ptr 混合接入 CAT 等待传输队列数组 0~7 分别对应 CAT 8 个发送优先级
	 * 		  有效参数:
	 * 		  - \b 非空指针,指向有效的CAT等待传输队列
	 * @param m_rat_sgdma_devd_ptr 混合接入 RAT DMA设备指针
	 * 		  有效参数:
	 * 		  - \b 非空指针,指向有效的RAT_DMA设备
	 * @param m_queue_rat_trans_ptr 混合接入 RAT 等待传输队列
	 * 		  有效参数:
	 * 		  - \b 非空指针,指向有效的RAT等待传输队列
	 * @param m_txWaitTransList_ptr 待发送数据包列表的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向包含 anos_pktd_t 节点的列表.
	 * @param m_rxWaitProcList_ptr 待处理接收数据包列表的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向包含 anos_pktd_t 节点的列表.
	 * @param m_ffEntryWaitMatchListFromUsr 等待匹配的过滤器条目链表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_ffilter_entry_t 节点.
	 * @param m_ffEntryMatchedListFromUsr 已匹配的过滤器条目链表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_ffilter_entry_t 节点.
	 * @param m_fhEntryListFromUsr 发送集线条目链表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_fhub_entry_t 节点.
	 * @param m_get_status 回调函数,用于获取服务状态.
	 *        有效参数:
	 *        - \b 非空函数指针,指向有效的状态获取函数.
	 * @param m_get_stats 回调函数,用于获取服务统计信息.
	 *        有效参数:
	 *        - \b 非空函数指针,指向有效的统计信息获取函数.
	 * @param m_err_callback 回调函数,用于处理错误事件.
	 *        有效参数:
	 *        - \b 非空函数指针,指向有效的错误处理函数.
	 * @return 无返回值(结构体定义).
	 * @note 此结构用于 e_uSvcType_ethtrx 类型的服务,负责接管硬件队列并为注册的服务分发数据包.
	 */
	typedef struct
	{
		//* 被代理的收发器队列
		xbsp_sgdma_devd_t *m_cat_sgdma_devd_ptr;		   // cat dma device
		anos_queue_cat_transq_t *m_queue_cat_trans_ptr[8]; // cat 8 wait trans queues

		xbsp_sgdma_devd_t *m_rat_sgdma_devd_ptr;		// rat dma device
		anos_queue_rat_transq_t *m_queue_rat_trans_ptr; // rat waut trans queue

		anos_list_t *m_txWaitTransList_ptr; // (anos_pktd_t node) 数据包会被先收集到此MAC层队列然后执行发送
		anos_list_t *m_rxWaitProcList_ptr;	// (anos_pktd_t node) MAC层收到帧后会自动填充此队列,TRX服务监控此队列

		//* 过滤器分流链表 (TRX-Filter 分流服务) 此服务一般接管硬件发送和接收队列,为注册的服务分发数据包
		anos_list_t m_ffEntryWaitMatchListFromUsr; // (anos_ffilter_entry_t node)
		anos_list_t m_ffEntryMatchedListFromUsr;   // (anos_ffilter_entry_t node)
		//* 发送集线条目链表 (TRX-Tx 发送服务)
		anos_list_t m_fhEntryListFromUsr; // (anos_fhub_entry_t node)

		//* 状态获取与回调
		void (*m_get_status)(void);
		void (*m_get_stats)(void);
		void (*m_err_callback)(void);
	} anos_usvc_prv_hatrx_t; // e_uSvcType_hatrx

	/**
	 * @brief 网卡微服务私有数据结构,用于管理网卡设备 收发队列 过滤器 集线条目及回调函数.
	 * @param m_netdev_ptr 指向底层网络设备描述符的指针.
	 *        有效参数:
	 *        - \b 非空指针,指向已初始化的 anos_netdevd_t 结构.
	 * @param m_netdevTxList 网卡私有发送队列(链表).
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_pktd_t 节点,仅通过 API 操作.
	 * @param m_netdevRxList 网卡私有接收队列(链表).
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_pktd_t 节点,仅通过 API 操作.
	 * @param m_doTx 网卡发送函数指针,用于处理数据包发送.
	 *        有效参数:
	 *        - \b 非空函数指针,指向将数据包加入 m_netdevTxList 的函数.
	 * @param m_doRx 网卡接收函数指针,用于处理数据包接收.
	 *        有效参数:
	 *        - \b 非空函数指针,指向从 m_netdevRxList 获取数据包的函数.
	 * @param m_ffEntryToFilterSvc 向接收过滤服务注册的过滤条目,用于帧过滤.
	 *        有效参数:
	 *        - \b 已初始化的 anos_ffilter_entry_t 结构,定义网卡作为包库时的过滤规则(包流向:filter -> nic rx).
	 * @param m_fhEntryToHubSvc 向发送集线器服务注册的集线条目,用于帧集线.
	 *        有效参数:
	 *        - \b 已初始化的 anos_fhub_entry_t 结构,定义网卡作为包源时的集线规则(包流向:nic tx -> hub ).
	 * @param m_ffEntryWaitMatchListFromUsr 用户注册的待匹配过滤列表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_ffilter_entry_t 节点,定义网卡作为包源时的用户过滤规则(包流向:nic -> usr rx).
	 * @param m_ffEntryMatchedListFromUsr 用户注册的已匹配过滤列表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_ffilter_entry_t 节点,存储网卡作为包源时的匹配结果(包流向:nic -> usr rx).
	 * @param m_fhEntryListFromUsr 用户注册的发送集线条目列表.
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_fhub_entry_t 节点,定义网卡作为包库时的用户发送规则(包流向:usr tx -> nic tx).
	 * @param m_get_status 获取网卡设备状态的函数指针.
	 *        有效参数:
	 *        - \b 非空函数指针,指向查询硬件状态的函数.
	 * @param m_get_stats 获取网卡统计信息的函数指针.
	 *        有效参数:
	 *        - \b 非空函数指针,指向获取运行时统计数据的函数.
	 * @param m_err_callback 处理网卡错误的回调函数指针.
	 *        有效参数:
	 *        - \b 非空函数指针,指向处理硬件或操作错误事件的函数.
	 * @return 无返回值(结构体定义).
	 * @note 此结构用于 e_uSvcType_nic 类型的网卡微服务,支持发送 接收 过滤和集线功能:
	 *       - 网卡服务可在包源(向用户服务分发包)和包库(从过滤服务接收包)角色间切换.
	 *       - 使用前需确保 m_netdev_ptr 已正确初始化,队列和过滤器链表需通过 API 安全操作.
	 *       - 建议验证回调函数的有效性以避免运行时错误.
	 */
	typedef struct
	{
		//* 网卡设备相关
		anos_netdevd_t *m_netdev_ptr; // 与本服务绑定的目标网卡设备,需要事先初始化完成

		//* 网卡服务收发包
		anos_list_t m_netdevTxList;															 // (anos_fhub_entry_t node) 网卡私有发送队列(链表),仅通过API操作
		anos_list_t m_netdevRxList;															 // (anos_fhub_entry_t node) 网卡私有接收队列(链表),仅通过API操作
		anos_err_t (*m_doTx)(anos_pktd_t *f_pktd_ptr, uint8_t *f_dst_addr, uint16_t f_type); // 本质上是 m_netdevTxList 入队
		anos_err_t (*m_doRx)(anos_pktd_t **f_pkt_pp);										 // 本质上是 m_netdevRxList 出队

		//* 接收过滤条目 (ETHc-Rx 接收服务) 此时网卡服务作为包库 过滤器服务为包源
		anos_ffilter_entry_t m_ffEntryToFilterSvc; // 包流向: filter -> nic rx
		anos_fhub_entry_t m_fhEntryToHubSvc;	   // 包流向: nic tx -> hub
		//* 网卡分流链表 (ETHc-Filter 分流服务) 此时网卡服务作为包源 用户服务为包库
		anos_list_t m_ffEntryWaitMatchListFromUsr; // (anos_ffilter_entry_t node) 包流向: nic -> usr rx
		anos_list_t m_ffEntryMatchedListFromUsr;   // (anos_ffilter_entry_t node) 包流向: nic -> usr rx
		//* 发送集线条目链表 (ETHc-Tx 发送服务) 此时网卡服务作为包库 用户服务为包源
		anos_list_t m_fhEntryListFromUsr; // (anos_fhub_entry_t node) 包流向: usr tx -> nic tx

		//* 状态获取与回调
		void (*m_get_status)(void);
		void (*m_get_stats)(void);
		void (*m_err_callback)(void);
	} anos_usvc_prv_nic_t; // e_uSvcType_nic

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	typedef struct
	{
		//* 指向已注册的网卡链表,方便IP网络协议栈后续使用
		anos_list_t *m_anosNetdevLookupList_ptr;

		//* 网络协议栈服务收发包
		anos_list_t m_netdevTxListArr[NSTACK_TX_LIST_NUM];
		anos_list_t m_netdevRxListArr[NSTACK_RX_LIST_NUM];

		// anos_err_t (*m_doTx)(anos_pktd_t *f_pktd_ptr, uint8_t *f_dst_addr, uint16_t f_type); // 本质上是 m_netdevTxList 入队
		// anos_err_t (*m_doRx)(anos_pktd_t **f_pkt_pp);										 // 本质上是 m_netdevRxList 出队

		//* 接收过滤条目 (ETHc-Rx 接收服务) 此时网卡服务作为包库 过滤器服务为包源
		anos_ffilter_entry_t m_ffEntryToFilterSvcArr[NSTACK_FILTER_NUM];
		anos_fhub_entry_t m_fhEntryToHubSvcArr[NSTACK_HUB_NUM];
		// anos_ffilter_entry_t m_ethffEntryToFilterSvc; // 包流向: e0 nic filter -> nstack eth rx
		// anos_fhub_entry_t m_ethfhEntryToHubSvc;		  // 包流向: nstack eth tx -> e0 hub
		// anos_ffilter_entry_t m_haffEntryToFilterSvc;  // 包流向: ha nic filter -> nstack ha rx
		// anos_fhub_entry_t m_hafhEntryToHubSvc;		  // 包流向: nstack ha tx -> ha hub
		// //* 网络协议栈分流链表 (ETHc-Filter 分流服务) 此时网卡服务作为包源 用户服务为包库
		// anos_list_t m_ffEntryWaitMatchListFromUsr; // (anos_ffilter_entry_t node) 包流向: nic -> usr rx
		// anos_list_t m_ffEntryMatchedListFromUsr;   // (anos_ffilter_entry_t node) 包流向: nic -> usr rx
		// //* 发送集线条目链表 (ETHc-Tx 发送服务) 此时网卡服务作为包库 用户服务为包源
		// anos_list_t m_fhEntryListFromUsr; // (anos_fhub_entry_t node) 包流向: usr tx -> nic tx

		//* 状态获取与回调
		void (*m_get_status)(void);
		void (*m_get_stats)(void);
		void (*m_err_callback)(void);
	} anos_usvc_prv_nstack_t; // e_uSvcType_nstack

	/**
	 * @brief 混合接入 MAC 层服务的私有数据结构,用于管理收发队列 过滤器 集线条目及回调函数.
	 * @param m_hamacTxList 混合接入 MAC 层服务的私有发送队列(链表).
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_pktd_t 节点,仅通过 API 操作.
	 * @param m_hamacRxList 混合接入 MAC 层服务的私有接收队列(链表).
	 *        有效参数:
	 *        - \b 已初始化的 anos_list_t 链表,包含 anos_pktd_t 节点,仅通过 API 操作.
	 * @param m_doTx 发送函数指针,用于处理数据包发送.
	 *        有效参数:
	 *        - \b 非空函数指针,指向将数据包加入 m_hamacTxList 的函数.
	 * @param m_doRx 接收函数指针,用于处理数据包接收.
	 *        有效参数:
	 *        - \b 非空函数指针,指向从 m_hamacRxList 获取数据包的函数.
	 * @param m_ffEntryToFilterSvc 向接收过滤服务注册的过滤条目,用于帧过滤.
	 *        有效参数:
	 *        - \b 已初始化的 anos_ffilter_entry_t 结构,定义混合接入 MAC 服务作为包库时的过滤规则(包流向:filter -> hamac rx).
	 * @param m_fhToHubSvc 向发送集线服务注册的集线条目,用于数据包发送.
	 *        有效参数:
	 *        - \b 已初始化的 anos_fhub_entry_t 结构,定义混合接入 MAC 服务作为包源时的发送规则(包流向:hamac -> hub tx).
	 * @param m_get_status 获取服务状态的函数指针.
	 *        有效参数:
	 *        - \b 非空函数指针,指向查询服务状态的函数.
	 * @param m_get_stats 获取服务统计信息的函数指针.
	 *        有效参数:
	 *        - \b 非空函数指针,指向获取运行时统计数据的函数.
	 * @param m_err_callback 处理服务错误的回调函数指针.
	 *        有效参数:
	 *        - \b 非空函数指针,指向处理错误事件的函数.
	 * @return 无返回值(结构体定义).
	 * @note 此结构用于 e_uSvcType_hamac 类型的混合接入 MAC 层服务,负责站点接入 支持数据包收发:
	 *       - 支持作为包库(从过滤服务接收包)和包源(向集线服务发送包)的角色.
	 *       - 使用前需确保队列和过滤器/集线条目已正确初始化.
	 *       - 建议验证回调函数的有效性以避免运行时错误.
	 */
	typedef struct
	{
		//* 网卡服务收发包
		anos_list_t m_hamacTxList;					  // (anos_fhub_entry_t node) 混合接入 MAC 层服务私有发送队列(链表),仅通过API操作
		anos_list_t m_hamacRxList;					  // (anos_fhub_entry_t node) 混合接入 MAC 层服务私有接收队列(链表),仅通过API操作
		anos_err_t (*m_doTx)(anos_pktd_t *f_pkt_ptr); // 本质上是 m_hamacTxList 入队
		anos_err_t (*m_doRx)(anos_pktd_t **f_pkt_pp); // 本质上是 m_hamacRxList 出队

		//* 接收过滤条目 (ETHc-Rx 接收服务) 此时网卡服务作为包库 过滤器服务为包源
		anos_ffilter_entry_t m_ffEntryToFilterSvc; // 包流向: filter -> hamac (rx)
		anos_fhub_entry_t m_fhEntryToHubSvc;	   // 包流向: hamac -> hub (tx)

		//* 状态获取与回调
		void (*m_get_status)(void);
		void (*m_get_stats)(void);
		void (*m_err_callback)(void);
	} anos_usvc_prv_hamac_t; // e_uSvcType_hamac

	/**
	 * @brief 调试 微服务私有操作
	 * @param m_get_status 调试微服务 获取状态
	 * @param m_get_stats 调试微服务 获取统计信息
	 * @param m_err_callback 调试微服务 错误回调
	 * @note 仅测试时使用此服务类型
	 */
	typedef struct
	{
		void (*m_get_status)(void);
		void (*m_get_stats)(void);
		void (*m_err_callback)(void);
	} anos_usvc_prv_dbg_t;

	/**
	 * @brief 微服务守护任务结构
	 * @param m_uSvcDaemonTaskmd_ptr 服务守护任务管理描述符
	 * @param m_uSvcTminfoList 服务的主线程任务链表
	 * @param m_uSvcTwTminfoList 服务的时间轮任务链表
	 */
	typedef struct
	{
		anos_taskmd_t *m_uSvcDaemonTaskmd_ptr;
		anos_list_t m_uSvcTminfoList;
		anos_list_t m_uSvcTwTminfoList;
	} anos_usvc_daemon_t;

	/**
	 * @brief 微服务通信结构
	 * @param
	 */
	typedef struct
	{

	} anos_usvc_comm_t;

	/**
	 * @brief 微服务任务状态
	 * @param anos_usvc_task_status_t
	 *        有效参数:
	 *        - \b e_uSvcTaskStatus_error 错误状态
	 *        - \b e_uSvcTaskStatus_none 无任务
	 *        - \b e_uSvcTaskStatus_allRunning 全部运行中
	 *        - \b e_uSvcTaskStatus_allStopped 全部已停止
	 *        - \b e_uSvcTaskStatus_inter 中间态
	 */
	typedef enum
	{
		e_uSvcTaskStatus_error = 0,
		e_uSvcTaskStatus_none,
		e_uSvcTaskStatus_allRunning,
		e_uSvcTaskStatus_allStopped,
		e_uSvcTaskStatus_inter
	} anos_usvc_task_status_t;

	/**
	 * @brief 服务消息控制描述符
	 * @details 定义消息控制描述符结构体,用于管理微服务实例(anos_usvcd_t)的消息处理.
	 *          该结构体包含本地消息链表 消息处理函数和相关控制信息.
	 *
	 * @param m_localMsgList     本地消息链表实例,用于存储微服务实例的本地消息队列
	 * @param m_localMsgList_ptr 本地消息链表指针,指向 m_localMsgList
	 * @param m_msgCtrldInfo 消息控制信息,包含消息处理统计数据(如错误计数)
	 * @param m_msgProc_fun_ptr   消息处理函数指针,指向微服务实例的消息处理函数
	 *                           - \b 非 NULL: 有效的消息处理函数
	 *                           - \b NULL: 未设置消息处理函数
	 * @param m_msgProcPara_ptr 消息处理函数参数指针,传递给消息处理函数的用户参数
	 *                             - \b 非 NULL: 有效的用户参数
	 *                             - \b NULL: 无用户参数
	 *
	 * @note - 此控制块位于每个独立的微服务实例(anos_usvcd_t)中.
	 *       - m_remoteMsgList_ptr 字段已废弃,原计划用于指向消息调度任务的接收链表(fg_anos_uSvcMsgTaskRecvList_ptr).
	 *
	 * @see anos_usvcd_t, anos_msg_proc_fun_ptr, anos_msg_ctrld_info_t
	 */
	typedef struct
	{
		anos_list_t m_localMsgList;
		anos_list_t *m_localMsgList_ptr;
		// anos_list_t *m_remoteMsgList_ptr; // 默认 fg_anos_uSvcMsgTaskRecvList_ptr
		anos_msg_ctrld_info_t m_msgCtrldInfo;
		anos_msg_proc_fun_ptr m_msgProc_fun_ptr;
		void *m_msgProcPara_ptr;
	} anos_svc_msg_ctrld_t;

	/**
	 * @brief 微服务描述符
	 * @param m_uSvcName      		微服务名称(固定长度数组)
	 * @param m_uSvcId        		微服务ID(唯一,手动指定,作为哈希键)
	 * 			用户可用ID:0-0xff00
	 * 			无效ID:0xffff
	 * @param m_uSvcVer       		微服务版本
	 * @param m_uSvcType      		微服务类型(枚举值)
	 * @param m_uSvcInfo      		微服务附加信息(自定义结构体)
	 * @param ms_uSvcGroup			组播消息组(同组消息可以实现组播)
	 * 		@param m_groupMask0_4b 	组掩码0 (0~15) 最高级组掩码
	 * 		@param m_groupMask1_12b 组掩码1 (0~4095)
	 * 		@param m_groupMask2_16b 组掩码2 (0~65535) 最低级组掩码
	 * @param m_uSvcMsgCtrld   			微服务消息控制(链表节点实例)
	 * @param m_uSvcInit_fun_ptr   	微服务初始化函数指针
	 * @param m_uSvcInitPara_ptr    初始化函数参数(void* 通用指针)
	 * @param m_uSvcDeinit_fun_ptr 	微服务逆初始化函数指针
	 * @param m_uSvcDeinitPara_ptr  逆初始化函数参数(void* 通用指针)
	 * @param m_uSvcDaemon   		微服务守护任务结构体实例
	 * @param mu_uSvcPrv      		微服务私有操作联合体(根据类型选择具体成员)
	 * @note 此结构体一般静态存在,由用户定义
	 */
	typedef struct
	{
		uint8_t m_uSvcName[ANOS_USVC_NAME_MAXLEN];
		uint16_t m_uSvcId; // 0-0xff00 (usr)
		uint16_t m_uSvcVer;
		anos_usvc_type_t m_uSvcType;
		anos_usvc_info_t m_uSvcInfo;
		struct
		{
			uint32_t m_groupMask0_4b : 4;
			uint32_t m_groupMask1_12b : 12;
			uint32_t m_groupMask2_16b : 16;
		} ms_uSvcGroup;

		anos_svc_msg_ctrld_t m_uSvcMsgCtrld;

		anos_err_t (*m_uSvcInit_fun_ptr)(void *);
		void *m_uSvcInitPara_ptr;
		anos_err_t (*m_uSvcDeinit_fun_ptr)(void *);
		void *m_uSvcDeinitPara_ptr;

		anos_usvc_daemon_t m_uSvcDaemon;

		union
		{
			anos_usvc_prv_ethtrx_t m_pkttrx; // e_uSvcType_ethtrx
			anos_usvc_prv_hatrx_t m_ha_pkttrx;
			anos_usvc_prv_nic_t m_nic;		 // e_uSvcType_nic
			anos_usvc_prv_nstack_t m_nstack; // e_uSvcType_nstack
			anos_usvc_prv_hamac_t m_hamac;	 // e_uSvcType_hamac
			anos_usvc_prv_dbg_t m_debug;	 // e_uSvcType_dbg
		} mu_uSvcPrv;

	} anos_usvcd_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	//* Reg & Init API
	extern anos_err_t ANOS_USvc_Init(void);
	// uSVC Hash API
	extern anos_hash_table_t *g_anos_usvc_ht_ptr;
	extern anos_usvcd_t *ANOS_USvc_Hash_Find(anos_hash_table_t *f_hashTable_ptr, anos_usvcd_t *f_usvcd_ptr);
	extern anos_usvcd_t *ANOS_USvc_Hash_Find_ID(anos_hash_table_t *f_hashTable_ptr, uint16_t f_usvcID);
	extern anos_err_t ANOS_USvc_Hash_Add(anos_hash_table_t *f_hashTable_ptr, anos_usvcd_t *f_usvcd_ptr);

	extern anos_err_t ANOS_USvc_Reg(anos_usvcd_t *f_usvcd_ptr,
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
									void *f_uSvcMsgProcPara_ptr);

	extern anos_err_t ANOS_USvc_NIC_Reg(anos_usvcd_t *f_usvcd_ptr,
										anos_netdevd_t *f_ethdev_ptr,
										anos_err_t (*f_doTx_ptr)(anos_pktd_t *f_pktd_ptr, uint8_t *f_dst_addr, uint16_t f_type),
										anos_err_t (*f_doRx_ptr)(anos_pktd_t **f_pkt_pp),
										void (*f_get_status)(void),
										void (*f_get_stats)(void),
										void (*f_err_callback)(void));
	extern anos_err_t ANOS_USvc_NIC_Unreg(anos_usvcd_t *f_usvcd_ptr);

	extern anos_err_t ANOS_USvc_EthTrx_Reg(anos_usvcd_t *f_usvcd_ptr,
										   void *f_trxDev_ptr,
										   anos_list_t *f_txWaitTransList_ptr,
										   anos_list_t *f_rxWaitProcList_ptr,
										   void (*f_get_status)(void),
										   void (*f_get_stats)(void),
										   void (*f_err_callback)(void));
	extern anos_err_t ANOS_USvc_EthTrx_Unreg(anos_usvcd_t *f_usvcd_ptr);

	extern anos_err_t ANOS_USvc_HaTrx_Reg(anos_usvcd_t *f_usvcd_ptr,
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
										  void (*f_err_callback)(void));
	extern anos_err_t ANOS_USvc_HaTrx_Unreg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);

	extern anos_err_t ANOS_USvc_HAmac_Reg(anos_usvcd_t *f_usvcd_ptr,
										  anos_err_t (*f_doTx_ptr)(anos_pktd_t *f_pktd_ptr, uint8_t *f_dst_addr, uint16_t f_type),
										  anos_err_t (*f_doRx_ptr)(anos_pktd_t **f_pkt_pp),
										  void (*f_get_status)(void),
										  void (*f_get_stats)(void),
										  void (*f_err_callback)(void));
	extern anos_err_t ANOS_USvc_HAmac_Unreg(anos_usvcd_t *f_usvcd_ptr);

	extern anos_err_t ANOS_USvc_NStack_Reg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	extern anos_err_t ANOS_USvc_NStack_Unreg(anos_usvcd_t *f_usvcd_ptr);

	// // extern anos_err_t ANOS_USvc_TransApp_Reg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	// // extern anos_err_t ANOS_USvc_TransApp_Unreg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	// // extern anos_err_t ANOS_USvc_NetApp_Reg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	// // extern anos_err_t ANOS_USvc_NetApp_Unreg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	// // extern anos_err_t ANOS_USvc_MacApp_Reg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	// // extern anos_err_t ANOS_USvc_MacApp_Unreg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	// // extern anos_err_t ANOS_USvc_PhyApp_Reg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);
	// // extern anos_err_t ANOS_USvc_PhyApp_Unreg(anos_usvcd_t *f_usvcd_ptr /*, ...*/);

	extern anos_err_t ANOS_USvc_Dbg_Reg(anos_usvcd_t *f_usvcd_ptr,
										void (*f_get_status)(void),
										void (*f_get_stats)(void),
										void (*f_err_callback)(void));
	extern anos_err_t ANOS_USvc_Dbg_Unreg(anos_usvcd_t *f_usvcd_ptr);

	//* uSVC Ctrl API
	extern anos_err_t ANOS_USvc_Creat(anos_usvcd_t *f_usvcd_ptr);
	extern anos_err_t ANOS_USvc_Destroy(anos_usvcd_t *f_usvcd_ptr);
	extern anos_bool_t ANOS_USvc_Is_Svc_Active(uint16_t f_usvcID);

	//* uSVC MSG API

	extern anos_err_t anos_usvc_clear_msg_list(anos_usvcd_t *f_usvcd_ptr);

	extern anos_msg_frame_t *ANOS_USvc_Alloc_Msg(anos_usvcd_t *f_usvcd_ptr);
	extern anos_err_t ANOS_USvc_Free_Msg(anos_msg_frame_t *f_msg_ptr);
	extern anos_msg_frame_t *ANOS_USvc_Recv_Msg(anos_usvcd_t *f_usvcd_ptr);
	extern anos_err_t ANOS_USvc_Send_Msg(anos_usvcd_t *f_srcSvcd_ptr,
										 anos_msg_frame_t *f_msg_ptr,
										 uint16_t f_destId,
										 uint16_t f_msgLen,
										 uint8_t *f_msgData_ptr);
	extern anos_err_t ANOS_USvc_Send_Multicast_Msg(anos_usvcd_t *f_srcSvcd_ptr,
												   anos_msg_frame_t *f_msg_ptr,
												   uint32_t f_gid0,
												   uint32_t f_gid1,
												   uint32_t f_gid2,
												   uint16_t f_msgLen,
												   uint8_t *f_msgData_ptr);
	extern anos_err_t ANOS_USvc_Send_Broadcast_Msg(anos_usvcd_t *f_srcSvcd_ptr,
												   anos_msg_frame_t *f_msg_ptr,
												   uint16_t f_msgLen,
												   uint8_t *f_msgData_ptr);

	//* uSVC Task API

	extern anos_usvc_task_status_t anos_usvc_get_all_task_status(anos_usvcd_t *f_usvcd_ptr);
	extern anos_err_t anos_usvc_clear_task_list(anos_usvcd_t *f_usvcd_ptr);
	extern anos_err_t anos_usvc_del_all_task(anos_usvcd_t *f_usvcd_ptr);
	extern anos_err_t anos_usvc_del_all_task_itmask(anos_usvcd_t *f_usvcd_ptr);

	extern anos_err_t ANOS_USvc_Task_Dispatch_Till_Running(anos_usvcd_t *f_usvcd_ptr);
	extern anos_taskmd_t *ANOS_USvc_Daemon_Task_Reg(anos_usvcd_t *f_usvcd_ptr,
													uint8_t f_taskName[ANOS_TASK_NAME_MAXLEN],
													anos_task_type_t f_taskType,
													anos_task_priority_t f_priority,
													anos_task_svc_fun_ptr_t f_taskServiceFun_ptr,
													void *f_task_fun_param_ptr,
													anos_task_assert_fun_ptr_t f_taskAssertFun_ptr,
													void *f_task_assert_fun_param_ptr);
	extern anos_err_t ANOS_USvc_Daemon_Task_Add(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr);

	extern anos_taskmd_t *ANOS_USvc_Task_Reg(anos_usvcd_t *f_usvcd_ptr,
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
											 void *f_tDeinitFunPara_ptr);
	extern anos_err_t ANOS_USvc_Task_Add(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr);
	extern anos_err_t ANOS_USvc_Task_Del(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr);
	extern anos_err_t ANOS_USvc_Task_Suspend(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr);
	extern anos_err_t ANOS_USvc_Task_Resume(anos_usvcd_t *f_usvcd_ptr, anos_taskmd_t *f_taskmd_ptr);

	extern anos_tw_taskmd_t *ANOS_USvc_Tw_Task_Reg(anos_usvcd_t *f_usvcd_ptr,
												   uint8_t f_taskName[ANOS_TW_TASK_NAME_MAXLEN],
												   anos_tw_task_svc_fun_ptr_t f_taskServiceFun_ptr,
												   void *f_task_fun_param_ptr,
												   anos_tick_t f_execOffsetInTick,
												   anos_tick_t f_periodInTick,
												   anos_tw_task_init_fun_ptr_t f_tInitFun_ptr,
												   void *f_tInitFunPara_ptr,
												   anos_tw_task_deinit_fun_ptr_t f_tDeinitFun_ptr,
												   void *f_tDeinitFunPara_ptr);
	extern anos_err_t ANOS_USvc_Tw_Task_Add(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	extern anos_err_t ANOS_USvc_Tw_Task_Del(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	extern anos_err_t ANOS_USvc_Tw_Task_Suspend(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);
	extern anos_err_t ANOS_USvc_Tw_Task_Resume(anos_usvcd_t *f_usvcd_ptr, anos_tw_taskmd_t *f_twTaskmd_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSSVC_H_PROTECT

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
