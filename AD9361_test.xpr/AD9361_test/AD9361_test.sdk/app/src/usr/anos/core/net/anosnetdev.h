//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-02 11:44:59
 * File Name: anosnetdev.h
 * Module Name: anos network device
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-02
 * ------------------
 * Description:
 * 网络设备相关代码,包含网络设备定义,设备收发函数注册,相关中断等,也关联了ETH相关驱动(xbsp_eth.x)
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSNETDEV_H_PROTECT
#define __ANOSNETDEV_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"
#include "anosnetdef.h"
#include "anospktd.h"
#include "ipv4.h"
#include "ipv6.h"
#include "anos_hmacdef.h"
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

	/**
	 * @brief 遍历所有网卡 Entry
	 * @return 返回网卡指针 (anos_netdevd_t*)
	 */
#define anos_netdev_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), anos_netdevd_t, m_netDevNode, (c_iterator_ptr), (tmpC_ptr))

//* 混合接入网卡相关宏定义
#define HYBRID_NET_DEV_NAME "nic#_hy"
#define HYBRID_NET_DEV_MAC_ADDR ANOS_LOW_MAC_ADDR2
#define HYBRID_NET_MTU (XBSP_SGDMA_RAT_TX_MTU)
#define HYBRID_NET_DEV_ID (0U)
#define HYBRID_NET_DEV_DEFAULT_IPV4_ADDR "192.168.3.1"
#define HYBRID_NET_DEV_DEFAULT_IPV4_NETMASK "255.255.255.0"
#define HYBRID_NET_DEV_DEFAULT_IPV4_BROADCAST_ADDR "255.255.255.255"
#define HYBRID_NET_DEV_DEFAULT_IPV6_ADDR "2001:4567:6666::0000:0001"
#define HYBRID_NET_DEV_DEFAULT_IPV6_PREFIXLEN (64U)
#define HYBRID_NET_DEV_DEFAULT_IPV6_NEXT_CONFIG_PTR ANOS_NULL

//* 以太网网卡相关宏定义
#define ETHERNET_0_NET_DEV_NAME "nic#_eth0"
#define ETHERNET_0_NET_MTU (1500U)
#define ETHERNET_0_NET_DEV_ID (1U)
#define ETHERNET_0_NET_DEV_DEFAULT_IPV4_ADDR "192.168.1.1"
#define ETHERNET_0_NET_DEV_DEFAULT_IPV4_NETMASK "255.255.255.0"
#define ETHERNET_0_NET_DEV_DEFAULT_IPV4_BROADCAST_ADDR "255.255.255.255"
#define ETHERNET_0_NET_DEV_DEFAULT_IPV6_ADDR "2001:4567:5555::0000:0001"
#define ETHERNET_0_NET_DEV_DEFAULT_IPV6_PREFIXLEN (64U)
#define ETHERNET_0_NET_DEV_DEFAULT_IPV6_NEXT_CONFIG_PTR ANOS_NULL

//* 以太网网卡1相关宏定义
#define ETHERNET_1_NET_DEV_NAME "nic#_eth1"
#define ETHERNET_1_NET_MTU (1500U)
#define ETHERNET_1_NET_DEV_ID (2U)
#define ETHERNET_1_NET_DEV_DEFAULT_IPV4_ADDR "192.168.2.1"
#define ETHERNET_1_NET_DEV_DEFAULT_IPV4_NETMASK "255.255.255.0"
#define ETHERNET_1_NET_DEV_DEFAULT_IPV4_BROADCAST_ADDR "255.255.255.255"
#define ETHERNET_1_NET_DEV_DEFAULT_IPV6_ADDR "2001:4567:1111::2000:0001"
#define ETHERNET_1_NET_DEV_DEFAULT_IPV6_PREFIXLEN (64U)
#define ETHERNET_1_NET_DEV_DEFAULT_IPV6_NEXT_CONFIG_PTR ANOS_NULL

	/**
	 * @brief ANOS 服务质量(QoS)优先级定义,与MAC层相关
	 * @param ANOS_QOS_LEVEL_NORMAL RAT 普通优先级,映射到PL队列
	 * @param ANOS_QOS_LEVEL_PRIORITY RAT 高优先级,映射到PL队列
	 * @param ANOS_QOS_LEVEL_IMMEDIATE RAT 立即优先级,映射到PL队列
	 * @param ANOS_QOS_LEVEL_FLASH RAT 闪送优先级,映射到PL队列
	 * @param ANOS_QOS_LEVEL_BEACON RAT 信标优先级,映射到PL队列
	 * @param ANOS_QOS_LEVEL_CAT_CTRL0 CAT控制队列0,映射到ANOS_QUEUE_PRIORITY_0
	 * @param ANOS_QOS_LEVEL_CAT_CTRL1 CAT控制队列1,映射到ANOS_QUEUE_PRIORITY_1
	 * @param ANOS_QOS_LEVEL_CAT_CTRL2 CAT控制队列2,映射到ANOS_QUEUE_PRIORITY_2
	 * @param ANOS_QOS_LEVEL_CAT_CTRL3 CAT控制队列3,映射到ANOS_QUEUE_PRIORITY_3
	 * @param ANOS_QOS_LEVEL_CAT_DATA0 CAT数据队列0,映射到ANOS_QUEUE_PRIORITY_4
	 * @param ANOS_QOS_LEVEL_CAT_DATA1 CAT数据队列1,映射到ANOS_QUEUE_PRIORITY_5
	 * @param ANOS_QOS_LEVEL_CAT_DATA2 CAT数据队列2,映射到ANOS_QUEUE_PRIORITY_6
	 * @param ANOS_QOS_LEVEL_CAT_DATA3 CAT数据队列3,映射到ANOS_QUEUE_PRIORITY_7
	 * @param ANOS_QOS_LEVEL_ETH 以太网优先级,专用于以太网传输
	 * @note 对应 RAT CAT ETH 的三个发送函数,RAT优先级映射到PL队列且固定不可更改
	 */
// RAT (CSMA-XPU)
#define ANOS_QOS_LEVEL_NORMAL (0U)	  // 普通优先级,映射到PL队列,//! 固定映射,不允许改变
#define ANOS_QOS_LEVEL_PRIORITY (1U)  // 高优先级,映射到PL队列,//! 固定映射,不允许改变
#define ANOS_QOS_LEVEL_IMMEDIATE (2U) // 立即优先级,映射到PL队列,//! 固定映射,不允许改变
#define ANOS_QOS_LEVEL_FLASH (3U)	  // 闪送优先级,映射到PL队列,//! 固定映射,不允许改变
#define ANOS_QOS_LEVEL_BEACON (4U)	  // 信标优先级,映射到PL队列,//! 固定映射,不允许改变
// CAT
#define ANOS_QOS_LEVEL_CAT_CTRL0 (5U)  // CAT 控制队列0,映射到 ANOS_QUEUE_PRIORITY_0 ,对应 e_txQ_priority_ctrl0 及 g_anosTxWaitTransQ_ctrl0
#define ANOS_QOS_LEVEL_CAT_CTRL1 (6U)  // CAT 控制队列1,映射到 ANOS_QUEUE_PRIORITY_1 ,对应 e_txQ_priority_ctrl1 及 g_anosTxWaitTransQ_ctrl1
#define ANOS_QOS_LEVEL_CAT_CTRL2 (7U)  // CAT 控制队列2,映射到 ANOS_QUEUE_PRIORITY_2 ,对应 e_txQ_priority_ctrl2 及 g_anosTxWaitTransQ_ctrl2
#define ANOS_QOS_LEVEL_CAT_CTRL3 (8U)  // CAT 控制队列3,映射到 ANOS_QUEUE_PRIORITY_3 ,对应 e_txQ_priority_ctrl3 及 g_anosTxWaitTransQ_ctrl3
#define ANOS_QOS_LEVEL_CAT_DATA0 (9U)  // CAT 数据队列0,映射到 ANOS_QUEUE_PRIORITY_4 ,对应 e_txQ_priority_data0 及 g_anosTxWaitTransQ_data0
#define ANOS_QOS_LEVEL_CAT_DATA1 (10U) // CAT 数据队列1,映射到 ANOS_QUEUE_PRIORITY_5 ,对应 e_txQ_priority_data1 及 g_anosTxWaitTransQ_data1
#define ANOS_QOS_LEVEL_CAT_DATA2 (11U) // CAT 数据队列2,映射到 ANOS_QUEUE_PRIORITY_6 ,对应 e_txQ_priority_data2 及 g_anosTxWaitTransQ_data2
#define ANOS_QOS_LEVEL_CAT_DATA3 (12U) // CAT 数据队列3,映射到 ANOS_QUEUE_PRIORITY_7 ,对应 e_txQ_priority_data3 及 g_anosTxWaitTransQ_data3
// ETH
#define ANOS_QOS_LEVEL_ETH (13U) // 以太网优先级,专用于以太网传输

/**
 * @brief 无效ID
 */
/**/ #define ANOS_NETDEV_ID_NULL (0xFFFFFFFF)

/**
 * @brief 网络设备错误码
 * @param ANOS_NETDEV_ECODE_OK 无错误
 * @param ANOS_NETDEV_ECODE_TXERR 发送错误
 * @param ANOS_NETDEV_ECODE_RXERR 接收错误
 * @param ANOS_NETDEV_ECODE_OTHERR 其它错误
 */
#define ANOS_NETDEV_ECODE_OK (0)
#define ANOS_NETDEV_ECODE_TXERR (1)
#define ANOS_NETDEV_ECODE_RXERR (2)
#define ANOS_NETDEV_ECODE_OTHERR (3)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 网络设备服务质量(QoS)级别枚举类型
	 * @note 定义了网络设备发送数据包时的QoS优先级,分为无线和有线两类.
	 *       - 无线部分包括RAT(与PL CSMA-XPU相关)和CAT(与PS TDMA-LowMAC相关).
	 *       - 有线部分包括ETH(以太网).
	 *       - 每个级别对应一个预定义的宏(ANOS_QOS_LEVEL_*),优先级从低到高排列.
	 *       - 当前枚举未经过测试,使用前需验证具体实现.
	 */
	typedef enum
	{
		/* 无线相关QoS级别 */
		/* RAT (与PL CSMA-XPU相关) */
		e_qos_normal = ANOS_QOS_LEVEL_NORMAL,		///< 普通优先级,最低级别,与PL CSMA-XPU相关
		e_qos_priority = ANOS_QOS_LEVEL_PRIORITY,	///< 优先级,略高于普通级别,与PL CSMA-XPU相关
		e_qos_immediate = ANOS_QOS_LEVEL_IMMEDIATE, ///< 即时级别,中等优先级,与PL CSMA-XPU相关
		e_qos_flash = ANOS_QOS_LEVEL_FLASH,			///< 闪送级别,较高优先级,与PL CSMA-XPU相关
		e_qos_beacon = ANOS_QOS_LEVEL_BEACON,		///< 信标级别,最高级别,与PL CSMA-XPU相关

		/* CAT (与PS TDMA-LowMAC相关) */
		e_qos_cat_ctrl0 = ANOS_QOS_LEVEL_CAT_CTRL0, ///< CAT控制级别0,最高优先级,与PS TDMA-LowMAC相关
		e_qos_cat_ctrl1 = ANOS_QOS_LEVEL_CAT_CTRL1, ///< CAT控制级别1,次高优先级,与PS TDMA-LowMAC相关
		e_qos_cat_ctrl2 = ANOS_QOS_LEVEL_CAT_CTRL2, ///< CAT控制级别2,中高优先级,与PS TDMA-LowMAC相关
		e_qos_cat_ctrl3 = ANOS_QOS_LEVEL_CAT_CTRL3, ///< CAT控制级别3,中低优先级,与PS TDMA-LowMAC相关
		e_qos_cat_data0 = ANOS_QOS_LEVEL_CAT_DATA0, ///< CAT数据级别0,高优先级,与PS TDMA-LowMAC相关
		e_qos_cat_data1 = ANOS_QOS_LEVEL_CAT_DATA1, ///< CAT数据级别1,中高优先级,与PS TDMA-LowMAC相关
		e_qos_cat_data2 = ANOS_QOS_LEVEL_CAT_DATA2, ///< CAT数据级别2,中低优先级,与PS TDMA-LowMAC相关
		e_qos_cat_data3 = ANOS_QOS_LEVEL_CAT_DATA3, ///< CAT数据级别3,最低优先级,与PS TDMA-LowMAC相关

		/* 有线相关QoS级别 */
		/* ETH (以太网) */
		e_qos_eth = ANOS_QOS_LEVEL_ETH ///< 以太网级别,适用于有线网络传输

	} anos_netdev_qos_level_t;

	/**
	 * @brief ANOS 网络设备描述符
	 * @struct anos_netdevd
	 *
	 * @param m_netDevNode 设备链表节点
	 *        - 用于将设备挂载到全局设备链表
	 *        - 操作时需使用临界区保护
	 *
	 * @param m_id 设备唯一标识符
	 *        - 系统分配的全局唯一ID
	 *        - 取值范围 0x00000001 ~ 0xFFFFFFFE (-1为不可用ID)
	 *
	 * @param isThisNetDevVirtual 本网络设备是否为虚拟网络设备
	 *        - ANOS_TRUE
	 *        - ANOS_FASLE
	 *
	 * @param m_flags 设备标志位域
	 *        - 按位存储设备属性标志,参见 anos_netdev_flags_t 枚举:
	 *
	 * @param m_operstate 设备操作状态
	 *        - 参见 anos_netdev_operstate_t 枚举:
	 *
	 * @param m_type 设备类型
	 *        - 参见 anos_netdev_type_t 枚举:
	 *
	 * @param m_devName 设备名称
	 *        - 符合POSIX标准的网络接口名称
	 *        - 最大长度由ANOS_NET_DEVICE_NAME_MAXLEN定义
	 *        - 格式示例:eth0, wlan1
	 *
	 * @param m_macAddr MAC地址
	 *        - 6字节IEEE 802格式MAC地址
	 *        - 当设备为虚拟设备时可设置为00:00:00:00:00:00
	 *
	 * @param m_in4Config IPv4配置
	 *        - 包含IPv4地址/子网掩码/网关等
	 *        - 参见 anos_in4_config_t 结构体定义
	 *
	 * @param m_in6Config IPv6配置
	 *        - 包含IPv6地址/前缀长度等
	 *        - 参见 anos_in6_config_t 结构体定义
	 *
	 * @param mtu 最大传输单元
	 *        - 取值范围:68 ~ 1500(标准以太网)
	 *        - 特殊设备可扩展至9000(巨型帧,本驱动未兼容)
	 *
	 * @param m_txWaitTransList_ptr 发送队列链表头指针
	 *        - 指向待发送数据包队列
	 *        - 操作需使用临界区保护
	 *
	 * @param m_rxWaitProcList_ptr 接收队列链表头指针
	 *        - 指向已接收数据包队列
	 *        - 操作需使用临界区保护
	 *
	 * @param m_doTx_ptr 数据发送函数指针
	 *        - 原型:int (*)(struct anos_netdevd*, struct sk_buff*)
	 *        - 返回值:成功发送的字节数,负数表示错误
	 *
	 * @param m_doRx_ptr 数据接收函数指针
	 *        - 原型:int (*)(struct anos_netdevd*, struct sk_buff**)
	 *        - 负责将数据包存入接收队列
	 *
	 * @param m_errCallback_ptr 错误回调函数
	 *        - 当设备发生硬件错误时触发
	 *        - 原型:void (*)(struct anos_netdevd*, int errcode)
	 *
	 * @param m_netDevStatus 设备运行时状态
	 *        - 参见 anos_netdev_status_t 枚举:
	 *        - 0: ANOS_NETDEV_STATUS_INIT      初始化状态
	 *        - 1: ANOS_NETDEV_STATUS_RUNNING   运行状态
	 *        - 2: ANOS_NETDEV_STATUS_SUSPEND   挂起状态
	 *        - 3: ANOS_NETDEV_STATUS_STOPPED   停止状态
	 *
	 * @note
	 * - 设备创建后需调用 netdev_register() 注册到系统
	 * - MTU修改后需重新协商链路参数
	 * - 发送/接收队列建议使用无锁队列实现
	 *
	 * @warning
	 * - 操作链表节点时必须使用临界区保护
	 * - MAC地址修改后需调用 netdev_update_link() 同步到物理层
	 */
	typedef struct anos_netdevd anos_netdevd_t;

	/**
	 * @brief 网络设备回调函数指针类型定义
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_errCode 错误代码
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 操作成功
	 *         - ANOS_ERROR: 操作失败(具体原因由实现定义)
	 * @note 该回调函数用于处理网络设备的事件或错误,具体功能由实现者定义.
	 *       当前未经过测试,调用前需验证实现.
	 */
	typedef anos_err_t (*anos_netdev_callback_fun_ptr)(anos_netdevd_t *f_thisNetDevd_ptr, int f_errCode);

	/**
	 * @brief 网络设备发送函数指针类型定义
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_txPktd_ptr 待发送的数据包描述符指针
	 * @param f_txQos 发送的QoS(服务质量)级别
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 发送成功
	 *         - ANOS_ERROR: 发送失败(例如设备ID不匹配或队列满)
	 * @note 该函数负责将数据包发送到网络设备.
	 *       - 发送时会根据数据包的申请情况(例如IP头部)区分IPv4或IPv6.
	 *       - QoS级别影响发送优先级,具体实现需支持 anos_netdev_qos_level_t 定义的级别.
	 */
	typedef anos_err_t (*anos_netdev_tx_fun_ptr)(anos_netdevd_t *f_thisNetDevd_ptr,
												 anos_pktd_t *f_txPktd_ptr,
												 anos_netdev_qos_level_t f_txQos);
	/**
	 * @brief 网络设备接收函数指针类型定义
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_rxPktd_ptr 接收到的数据包描述符指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 接收成功
	 *         - ANOS_ERROR: 接收失败(例如队列为空或硬件错误)
	 * @note 该函数负责从网络设备接收数据包.
	 *       - 接收时会根据IP头部版本字段区分IPv4或IPv6.
	 *       - 调用者需确保 f_rxPktd_ptr 指向有效内存以存储接收到的数据包.
	 */
	typedef anos_err_t (*anos_netdev_rx_fun_ptr)(anos_netdevd_t *f_thisNetDevd_ptr, anos_pktd_t **f_rxPktd_pp);

	/**
	 * @brief 网络设备状态结构体
	 * @param m_rxPackets 接收的数据包总数
	 * @param m_txPackets 发送的数据包总数
	 * @param m_rxFilterDropPackets 接收过滤丢弃的数据包数 (可能会重复计数)
	 * @param m_txHubDropPackets 发送集线丢弃的数据包数 (可能会重复计数)
	 * @param m_rxBytes 接收的字节总数(不包含MAC头部)
	 * @param m_txBytes 发送的字节总数(不包含MAC头部)
	 * @param m_rxErrNum 接收错误次数(错误码为 ANOS_NETDEV_ECODE_RXERR)
	 * @param m_txErrNum 发送错误次数(错误码为 ANOS_NETDEV_ECODE_TXERR)
	 * @param m_errCallbackNum 错误回调触发次数(错误码包括 ANOS_NETDEV_ECODE_TXERR ANOS_NETDEV_ECODE_RXERR 或 ANOS_NETDEV_ECODE_OTHERR)
	 * @note 该结构体用于记录网络设备的运行时统计信息:
	 *       - 当前未经过测试,使用前需验证数据准确性
	 *       - 所有字段均为无符号64位整数,确保支持大容量统计
	 *       - 适用于监控网络设备的性能和错误状态
	 */
	typedef struct
	{
		uint64_t m_rxPackets;			/* 接收的数据包数 */
		uint64_t m_txPackets;			/* 发送的数据包数 */
		uint64_t m_rxFilterDropPackets; /* 接收过滤丢弃的数据包数 (可能会重复计数) */
		uint64_t m_txHubDropPackets;	/* 发送集线丢弃的数据包数 (可能会重复计数) */
		uint64_t m_rxBytes;				/* 接收的字节数(不算MAC头) */
		uint64_t m_txBytes;				/* 发送的字节数(不算MAC头) */

		// Err Stats
		uint64_t m_rxErrNum;	   /* 接收错误数 error code = ANOS_NETDEV_ECODE_TXERR*/
		uint64_t m_txErrNum;	   /* 发送错误数 error code = ANOS_NETDEV_ECODE_RXERR*/
		uint64_t m_errCallbackNum; /* 错误回调数 error code = ANOS_NETDEV_ECODE_TXERR | ANOS_NETDEV_ECODE_RXERR |ANOS_NETDEV_ECODE_OTHERR*/
	} anos_netdev_status_t;

	/* 接口标志(位字段) */
	typedef enum
	{
		e_flag_up = ANOS_BIT0,			// 接口启用
		e_flag_broadcast = ANOS_BIT1,	// 支持广播(IPv4常用)
		e_flag_debug = ANOS_BIT2,		// 调试模式
		e_flag_loopback = ANOS_BIT3,	// 回环接口(IPv4/IPv6通用)
		e_flag_pointopoint = ANOS_BIT4, // 点对点接口(IPv4/IPv6通用)
		// e_flag_notrailers = ANOS_BIT5,	// 不使用尾部封装(已废弃)
		e_flag_running = ANOS_BIT6,	   // 接口运行中
		e_flag_noarp = ANOS_BIT7,	   // 不使用ARP(IPv6默认无ARP)
		e_flag_promisc = ANOS_BIT8,	   // 混杂模式
		e_flag_allmulti = ANOS_BIT9,   // 接收所有组播(IPv4/IPv6通用)
		e_flag_master = ANOS_BIT10,	   // 主接口(绑定)
		e_flag_slave = ANOS_BIT11,	   // 从接口(绑定)
		e_flag_multicast = ANOS_BIT12, // 支持组播(IPv6默认支持)
		// e_flag_portsel = ANOS_BIT13,	// 可选端口(已废弃)
		e_flag_automedia = ANOS_BIT14, // 自动介质选择
		e_flag_dynamic = ANOS_BIT15	   // 动态接口
	} anos_netdev_flags_t;

	/* 操作状态 */
	typedef enum
	{
		e_oper_unknown = 0,		   // 未知状态
		e_oper_notpresent = 1,	   // 设备不存在
		e_oper_down = 2,		   // 设备已关闭
		e_oper_lowerlayerdown = 3, // 底层不可用
		e_oper_testing = 4,		   // 测试中
		e_oper_dormant = 5,		   // 休眠
		e_oper_up = 6			   // 正常运行
	} anos_netdev_operstate_t;

	/* 接口类型(扩展支持IPv6相关类型) */
	typedef enum
	{
		e_type_ether = 1, // 以太网(IPv4/IPv6通用)
		// e_type_eether = 2,	   // 实验性以太网(已废弃)
		// e_type_ax25 = 3,	   // AX.25无线电
		// e_type_pronet = 4,	   // PROnet令牌环
		// e_type_chaos = 5,	   // Chaosnet
		e_type_ieee802 = 6, // IEEE 802网络
		// e_type_arcnet = 7,	   // ARCnet
		// e_type_slip = 256,	   // 串行线路IP(IPv4)
		// e_type_ppp = 512,	   // 点对点协议(IPv4/IPv6通用)
		// e_type_tunnel = 768,   // IP隧道(IPv4)
		// e_type_tunnel6 = 769,  // IPv6隧道
		// e_type_frad = 770,	   // 帧中继访问设备
		// e_type_sit = 776,	   // SIT隧道(IPv6 over IPv4)
		// e_type_ipgre = 778,	   // GRE隧道(IPv4/IPv6通用)
		// e_type_loopback = 772, // 回环接口(IPv4/IPv6通用)
		e_type_void = 0xFFFF // 无类型
							 // e_usr = ...
	} anos_netdev_type_t;

	/**
	 * @brief anos_netdevd_t (net device description)(续)
	 * @note anos网络设备描述符(网卡描述符)
	 */
	struct anos_netdevd
	{
		anos_list_t m_netDevNode;

		uint32_t m_id;
		anos_bool_t isThisNetDevVirtual;
		anos_netdev_flags_t m_flags;
		anos_netdev_operstate_t m_operstate;
		anos_netdev_type_t m_type;
		uint8_t m_devName[ANOS_NET_DEVICE_NAME_MAXLEN];
		uint8_t m_macAddr[ANOS_HIGH_MAC_ADDR_MAXLEN];
		anos_in4_config_t m_in4Config;
		anos_in6_config_t m_in6Config;
		anos_netdev_status_t m_netDevStatus;
		uint32_t mtu;

		anos_list_t *m_txWaitTransList_ptr;
		anos_list_t *m_rxWaitProcList_ptr;

		anos_netdev_tx_fun_ptr m_doTx_ptr;
		anos_netdev_rx_fun_ptr m_doRx_ptr;

		anos_netdev_callback_fun_ptr m_errCallback_ptr;
	};

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern anos_netdevd_t g_eth0_nic;
	extern anos_netdevd_t *g_eth0_nic_ptr;
	extern anos_netdevd_t g_eth1_nic;
	extern anos_netdevd_t *g_eth1_nic_ptr;
	extern anos_netdevd_t g_hybrid_nic;
	extern anos_netdevd_t *g_hybrid_nic_ptr;

	extern anos_list_t g_anosNetdevLookupList;
	extern anos_list_t *g_anosNetdevLookupList_ptr;

	extern anos_err_t ANOS_Netdev_Init(void);
	extern anos_err_t ANOS_Netdev_Creat(anos_netdevd_t *f_netdevd_ptr,
										uint8_t f_dev_name[ANOS_NET_DEVICE_NAME_MAXLEN],
										uint32_t f_dev_id,
										anos_bool_t f_isThisNetDevVirtual,
										anos_netdev_type_t f_dev_type,
										uint8_t *f_dev_mac_addr,
										anos_in4_config_t *f_dev_ipv4_config_ptr,
										anos_in6_config_t *f_dev_ipv6_config_ptr,
										uint32_t f_dev_mtu,
										anos_list_t *f_tran_list_ptr,
										anos_list_t *f_recv_list_ptr,
										anos_netdev_tx_fun_ptr *f_tx_fun_ptr,
										anos_netdev_rx_fun_ptr *f_rx_fun_ptr,
										anos_netdev_callback_fun_ptr *f_err_callback_ptr);
	extern anos_err_t ANOS_Netdev_Destroy(anos_netdevd_t *f_netdevd_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSNETDEV_H_PROTECT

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
