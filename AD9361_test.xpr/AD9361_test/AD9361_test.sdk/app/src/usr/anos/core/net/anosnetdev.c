//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU                    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-02 11:44:59
 * File Name: anosnetdev.c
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

/*---------------------------*\
		   Include
\*---------------------------*/

#include "string.h"
#include "anosdef.h"
#include "anosnetdef.h"
#include "xbsp_emacps.h"
#include "anospktd.h"
#include "anosnetdev.h"
#include "ipv4.h"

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
	 * @brief ANOS ETH0 网络设备
	 */
	anos_netdevd_t g_eth0_nic;

	/**
	 * @brief ANOS ETH0 网络设备指针
	 */
	anos_netdevd_t *g_eth0_nic_ptr = ANOS_NULL;

	/**
	 * @brief ANOS ETH1 网络设备
	 */
	anos_netdevd_t g_eth1_nic;

	/**
	 * @brief ANOS ETH1 网络设备指针
	 */
	anos_netdevd_t *g_eth1_nic_ptr = ANOS_NULL;

	/**
	 * @brief ANOS Hybrid 网络设备
	 */
	anos_netdevd_t g_hybrid_nic;

	/**
	 * @brief ANOS Hybrid 网络设备指针
	 */
	anos_netdevd_t *g_hybrid_nic_ptr = ANOS_NULL;

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/
	const static const uint8_t *g_eth0_default_ipv4_addr = ETHERNET_0_NET_DEV_DEFAULT_IPV4_ADDR;
	const static const uint8_t *g_eth0_default_ipv4_netmask = ETHERNET_0_NET_DEV_DEFAULT_IPV4_NETMASK;
	const static const uint8_t *g_eth0_default_ipv4_broadcast = ETHERNET_0_NET_DEV_DEFAULT_IPV4_BROADCAST_ADDR;
	const static const uint8_t *g_eth0_default_ipv6_addr = ETHERNET_0_NET_DEV_DEFAULT_IPV6_ADDR;
	const static const uint8_t g_eth0_dafault_ipv6_prefixlen = ETHERNET_0_NET_DEV_DEFAULT_IPV6_PREFIXLEN;

	const static const uint8_t *g_eth1_default_ipv4_addr = ETHERNET_1_NET_DEV_DEFAULT_IPV4_ADDR;
	const static const uint8_t *g_eth1_default_ipv4_netmask = ETHERNET_1_NET_DEV_DEFAULT_IPV4_NETMASK;
	const static const uint8_t *g_eth1_default_ipv4_broadcast = ETHERNET_1_NET_DEV_DEFAULT_IPV4_BROADCAST_ADDR;
	const static const uint8_t *g_eth1_default_ipv6_addr = ETHERNET_1_NET_DEV_DEFAULT_IPV6_ADDR;
	const static const uint8_t g_eth1_dafault_ipv6_prefixlen = ETHERNET_1_NET_DEV_DEFAULT_IPV6_PREFIXLEN;

	const static const uint8_t *g_hybrid_default_ipv4_addr = HYBRID_NET_DEV_DEFAULT_IPV4_ADDR;
	const static const uint8_t *g_hybrid_default_ipv4_netmask = HYBRID_NET_DEV_DEFAULT_IPV4_NETMASK;
	const static const uint8_t *g_hybrid_default_ipv4_broadcast = HYBRID_NET_DEV_DEFAULT_IPV4_BROADCAST_ADDR;
	const static const uint8_t *g_hybrid_default_ipv6_addr = HYBRID_NET_DEV_DEFAULT_IPV6_ADDR;
	const static const uint8_t g_hybrid_dafault_ipv6_prefixlen = HYBRID_NET_DEV_DEFAULT_IPV6_PREFIXLEN;

	/**
	 * @brief ANOS 网络设备查找链表
	 */
	anos_list_t g_anosNetdevLookupList;

	/**
	 * @brief ANOS 网络设备查找链表指针
	 */
	anos_list_t *g_anosNetdevLookupList_ptr;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	//* hybrid nic

	static anos_err_t anos_netdev_hybrid_trans(anos_netdevd_t *f_thisNetDevd_ptr,
											   anos_pktd_t *f_txNpktd_ptr,
											   anos_netdev_qos_level_t f_txQos);
	static anos_err_t anos_netdev_hybrid_recv(anos_netdevd_t *f_thisNetDevd_ptr, anos_pktd_t **f_rxNpktd_pp);
	static void anos_netdev_hybrid_err_callback(anos_netdevd_t *f_thisNetDevd_ptr, int f_errCode);

	//* eth0 nic

	static anos_err_t anos_netdev_eth_0_trans(anos_netdevd_t *f_thisNetDevd_ptr,
											  anos_pktd_t *f_txNpktd_ptr,
											  anos_netdev_qos_level_t f_txQos);
	static anos_err_t anos_netdev_eth_0_recv(anos_netdevd_t *f_thisNetDevd_ptr, anos_pktd_t **f_rxNpktd_pp);
	static anos_err_t anos_netdev_eth_0_err_callback(anos_netdevd_t *f_thisNetDevd_ptr, int f_errCode);

	//* eth0 nic

	static anos_err_t anos_netdev_eth_1_trans(anos_netdevd_t *f_thisNetDevd_ptr,
											  anos_pktd_t *f_txNpktd_ptr,
											  anos_netdev_qos_level_t f_txQos);
	static anos_err_t anos_netdev_eth_1_recv(anos_netdevd_t *f_thisNetDevd_ptr, anos_pktd_t **f_rxNpktd_pp);
	static anos_err_t anos_netdev_eth_1_err_callback(anos_netdevd_t *f_thisNetDevd_ptr, int f_errCode);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 将数据包发送到混合网络设备的发送队列
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_txNpktd_ptr 待发送的数据包描述符指针
	 * @param f_txQos 发送的QoS(服务质量)级别,参考 anos_netdev_qos_level_t
	 *        有效参数:
	 *        - \b e_qos_normal
	 *        - \b e_qos_priority
	 *        - \b e_qos_immediate
	 *        - \b e_qos_flash
	 *        - \b e_qos_beacon
	 *        - \b e_qos_cat_ctrl0
	 *        - \b e_qos_cat_ctrl1
	 *        - \b e_qos_cat_ctrl2
	 *        - \b e_qos_cat_ctrl3
	 *        - \b e_qos_cat_data0
	 *        - \b e_qos_cat_data1
	 *        - \b e_qos_cat_data2
	 *        - \b e_qos_cat_data3
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 发送成功,数据包已加入发送队列
	 *         - ANOS_ERROR: 发送失败,可能原因包括:
	 *                       - 设备ID不匹配 HYBRID_NET_DEV_ID
	 *                       - QoS级别无效
	 *                       - 添加到发送队列失败
	 * @note 该函数用于混合网络设备的发送操作.
	 *       - 验证设备ID是否为 HYBRID_NET_DEV_ID
	 *       - 检查QoS级别是否在 anos_netdev_qos_level_t 定义的范围内
	 *       - 调用 ANOS_Pktd_Tx_Wait_ProcL_Add 将数据包加入发送等待队列
	 * 		 - 入队带有临界区保护
	 */
	static anos_err_t anos_netdev_hybrid_trans(anos_netdevd_t *f_thisNetDevd_ptr,
											   anos_pktd_t *f_txNpktd_ptr,
											   anos_netdev_qos_level_t f_txQos)
	{
		anos_err_t r;

		if (f_thisNetDevd_ptr == ANOS_NULL || f_txNpktd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: netdev_hybrid_trans : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != HYBRID_NET_DEV_ID)
		{
			LOCAL_PRINTF("ERR: netdev_hybrid_trans : Dev[%d] ID Error != %d!\n\r", f_thisNetDevd_ptr->m_id, HYBRID_NET_DEV_ID);
			return ANOS_ERROR;
		}

		if (f_txQos <= e_qos_normal && f_txQos >= e_qos_cat_data3)
		{
			LOCAL_PRINTF("ERR: netdev_hybrid_trans : QoS Level [%d] Error!\n\r", f_txQos);
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = ANOS_Pktd_Tx_Wait_ProcL_Add(f_txNpktd_ptr);
		_critical_sec_end();

		if (r != ANOS_EOK)
		{
			anos_netdev_hybrid_err_callback(f_thisNetDevd_ptr, ANOS_NETDEV_ECODE_TXERR);
			LOCAL_PRINTF("ERR: netdev_hybrid_trans: Tx_Wait_ProcL_Add Error!\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 从混合网络设备的接收队列中获取数据包
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_rxNpktd_ptr 接收到的数据包描述符指针,输出参数
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 操作成功(队列为空或成功获取数据包)
	 *         - ANOS_ERROR: 操作失败,可能原因包括:
	 *                       - 设备ID不匹配 HYBRID_NET_DEV_ID
	 *                       - 从队列中弹出数据包失败
	 * @note 该函数用于从混合网络设备的接收队列中接收数据包.
	 *       - 验证设备ID是否为 HYBRID_NET_DEV_ID,若不匹配则返回错误并将 f_rxNpktd_ptr 置为 NULL
	 *       - 检查接收队列是否为空,若为空则返回成功并将 f_rxNpktd_ptr 置为 NULL
	 *       - 从队列头部弹出数据包并赋值给 f_rxNpktd_ptr,若弹出失败则记录错误
	 * 		 - 出队带有临界区保护
	 * @warning 调用者传入的 f_rxNpktd_ptr 不应是 Alloc 出的指针,因为此函数会
	 *          将 Alloc 后的 pktd 出队,相当于已经绑好相关内存
	 */
	static anos_err_t anos_netdev_hybrid_recv(anos_netdevd_t *f_thisNetDevd_ptr, anos_pktd_t **f_rxNpktd_pp)
	{
		if (f_thisNetDevd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: netdev_hybrid_recv : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != HYBRID_NET_DEV_ID)
		{
			*f_rxNpktd_pp = ANOS_NULL;
			LOCAL_PRINTF("ERR: netdev_hybrid_recv : Dev[%d] ID Error != %d!\n\r", f_thisNetDevd_ptr->m_id, HYBRID_NET_DEV_ID);
			return ANOS_ERROR;
		}

		if (anos_list_is_empty(f_thisNetDevd_ptr->m_rxWaitProcList_ptr))
		{
			*f_rxNpktd_pp = ANOS_NULL;
			return ANOS_EOK;
		}

		_critical_sec_start();
		*f_rxNpktd_pp = anos_list_pop_head(f_thisNetDevd_ptr->m_rxWaitProcList_ptr);
		_critical_sec_end();

		if (*f_rxNpktd_pp == ANOS_NULL)
		{
			*f_rxNpktd_pp = ANOS_NULL;
			anos_netdev_hybrid_err_callback(f_thisNetDevd_ptr, ANOS_NETDEV_ECODE_RXERR);
			LOCAL_PRINTF("ERR: netdev_hybrid_recv : rxQueueList Pop Error\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 混合网络设备的错误回调函数
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_usrPara_ptr 用户自定义参数指针,用于传递额外上下文
	 * @note 该函数为混合网络设备的错误处理回调.
	 *       - 当前实现为空,留待用户扩展具体错误处理逻辑.
	 *       - 建议在实现中验证设备ID并处理特定错误场景.
	 */
	static void anos_netdev_hybrid_err_callback(anos_netdevd_t *f_thisNetDevd_ptr, int f_errCode)
	{
		if (f_thisNetDevd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: nic_hybrid : Inalid Error!\n\r");
			return;
		}
		if (f_thisNetDevd_ptr->m_id != HYBRID_NET_DEV_ID)
		{
			LOCAL_PRINTF("ERR: nic_hybrid : Dev[%d] ID Error != %d!\n\r", f_thisNetDevd_ptr->m_id, ETHERNET_1_NET_DEV_ID);
			return ANOS_ERROR;
		}

		f_thisNetDevd_ptr->m_netDevStatus.m_errCallbackNum++;
		switch (f_errCode)
		{
		case ANOS_NETDEV_ECODE_TXERR:
		{
			LOCAL_PRINTF("ERR: nic_hybrid Tx Error\n\r");
			f_thisNetDevd_ptr->m_netDevStatus.m_txErrNum++;
			break;
		}
		case ANOS_NETDEV_ECODE_RXERR:
		{
			LOCAL_PRINTF("ERR: nic_hybrid Rx Error\n\r");
			f_thisNetDevd_ptr->m_netDevStatus.m_rxErrNum++;
			break;
		}
		case ANOS_NETDEV_ECODE_OTHERR:
		{
			LOCAL_PRINTF("ERR: nic_hybrid Other Error\n\r");
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: nic_hybrid : Unknow Error Code!\n\r");
			return ANOS_ERROR;
			break;
		}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 将数据包发送到以太网0设备的硬件发送接口
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_txNpktd_ptr 待发送的数据包描述符指针
	 * @param f_txQos 发送的QoS(服务质量)级别,必须为 ANOS_QOS_LEVEL_ETH
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 发送成功,数据包已通过硬件发送
	 *         - ANOS_ERROR: 发送失败,可能原因包括:
	 *                       - 设备ID不匹配 ETHERNET_0_NET_DEV_ID
	 *                       - QoS级别不等于 ANOS_QOS_LEVEL_ETH
	 *                       - 硬件发送失败(XBSP_EMACPS_0_Send 返回错误)
	 * @note 该函数用于以太网0设备的发送操作.
	 *       - 验证设备ID是否为 ETHERNET_0_NET_DEV_ID
	 *       - 检查QoS级别是否为 ANOS_QOS_LEVEL_ETH
	 *       - 调用 XBSP_EMACPS_0_Send 将数据包发送到硬件
	 * 		 - 入队带有临界区保护
	 * @warning 当前实现中 Eth_dest_mac 和 Eth_type 未初始化,需补充查找逻辑以确保正确发送.
	 */
	static anos_err_t anos_netdev_eth_0_trans(anos_netdevd_t *f_thisNetDevd_ptr,
											  anos_pktd_t *f_txNpktd_ptr,
											  anos_netdev_qos_level_t f_txQos)
	{
		anos_err_t r;

		if (f_thisNetDevd_ptr == ANOS_NULL || f_txNpktd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: netdev_eth_0_trans : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != ETHERNET_0_NET_DEV_ID)
		{
			LOCAL_PRINTF("ERR: netdev_eth_0_trans : Dev[%d] ID Error != %d!\n\r", f_thisNetDevd_ptr->m_id, ETHERNET_0_NET_DEV_ID);
			return ANOS_ERROR;
		}

		if (f_txQos != ANOS_QOS_LEVEL_ETH)
		{
			LOCAL_PRINTF("ERR: netdev_eth_0_trans : QoS Level [%d] != ANOS_QOS_LEVEL_ETH [%d] Error!\n\r", f_txQos, ANOS_QOS_LEVEL_ETH);
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = XBSP_EMACPS_0_Send(f_txNpktd_ptr,
							   f_txNpktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_dest_addr,
							   f_txNpktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_type);
		_critical_sec_end();

		if (r != ANOS_EOK)
		{
			anos_netdev_eth_0_err_callback(f_thisNetDevd_ptr, ANOS_NETDEV_ECODE_TXERR);
			LOCAL_PRINTF("ERR: netdev_eth_0_trans : EMACPS Trans Error!\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 通过以太网设备0接收网络数据包
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_rxNpktd_pp 指向存储接收到的数据包指针的指针(输出参数)
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 操作成功(成功接收数据包或硬件接收无错误)
	 *         - ANOS_ERROR: 操作失败,可能原因包括:
	 *                       - 输入参数为空(f_thisNetDevd_ptr 或 f_rxNpktd_pp 为 NULL)
	 *                       - 设备ID不匹配 ETHERNET_0_NET_DEV_ID
	 *                       - 硬件接收失败(XBSP_EMACPS_0_Recv 返回错误)
	 * @note 该函数用于从以太网0设备的硬件接口接收数据包:
	 *       - 验证输入参数和设备ID的有效性
	 *       - 调用 XBSP_EMACPS_0_Recv 从硬件接收数据包并赋值给 f_rxNpktd_pp
	 *       - 成功接收后,将设备描述符绑定到数据包结构
	 * 	 	 - 出队带有临界区保护
	 * @warning 调用者需确保 f_rxNpktd_pp 在调用前未分配内存,因为此函数会直接赋值硬件返回的指针
	 */
	anos_err_t anos_netdev_eth_0_recv(anos_netdevd_t *f_thisNetDevd_ptr, anos_pktd_t **f_rxNpktd_pp)
	{
		anos_err_t r = ANOS_EOK;
		if (f_thisNetDevd_ptr == ANOS_NULL)
		{
			*f_rxNpktd_pp = ANOS_NULL;
			LOCAL_PRINTF("ERR: netdev_eth_0_recv : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != ETHERNET_0_NET_DEV_ID)
		{
			*f_rxNpktd_pp = ANOS_NULL;
			LOCAL_PRINTF("ERR: netdev_eth_0_recv : Dev[%d] ID Error != %d!\n\r",
						 f_thisNetDevd_ptr->m_id,
						 ETHERNET_0_NET_DEV_ID);
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = XBSP_EMACPS_0_Recv(f_rxNpktd_pp);
		_critical_sec_end();
		if (r != ANOS_EOK)
		{
			*f_rxNpktd_pp = ANOS_NULL;
			anos_netdev_eth_0_err_callback(f_thisNetDevd_ptr, ANOS_NETDEV_ECODE_RXERR);
			LOCAL_PRINTF("ERR: netdev_eth_0_recv : EMACPS Recv Error\n\r");
			return ANOS_ERROR;
		}
		(*f_rxNpktd_pp)->m_i_netdev_ptr = f_thisNetDevd_ptr;

		return ANOS_EOK;
	}

	/**
	 * @brief 以太网设备0的错误回调函数
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_usrPara_ptr 指向用户自定义参数的指针,用于传递额外上下文信息
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 操作成功(当前实现中未定义具体成功逻辑)
	 *         - ANOS_ERROR: 操作失败,可能原因包括:
	 *                       - 设备描述符为空
	 *                       - 设备ID不匹配 ETHERNET_0_NET_DEV_ID
	 * @note 该函数为以太网设备0的错误处理回调.
	 *       - 当前实现仅进行基本验证并记录错误,具体错误处理逻辑待扩展
	 *       - 建议根据 f_usrPara_ptr 提供上下文实现具体错误处理
	 * @warning 当前实现未使用 f_usrPara_ptr,建议完善以支持更灵活的错误处理
	 */
	anos_err_t anos_netdev_eth_0_err_callback(anos_netdevd_t *f_thisNetDevd_ptr, int f_errCode)
	{

		if (f_thisNetDevd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: nic_eth0 : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != ETHERNET_0_NET_DEV_ID)
		{
			LOCAL_PRINTF("ERR: nic_eth0 : Dev[%d] ID Error != %d!\n\r", f_thisNetDevd_ptr->m_id, ETHERNET_0_NET_DEV_ID);
			return ANOS_ERROR;
		}

		f_thisNetDevd_ptr->m_netDevStatus.m_errCallbackNum++;
		switch (f_errCode)
		{
		case ANOS_NETDEV_ECODE_TXERR:
		{
			LOCAL_PRINTF("ERR: nic_eth0 Tx Error\n\r");
			f_thisNetDevd_ptr->m_netDevStatus.m_txErrNum++;
			break;
		}
		case ANOS_NETDEV_ECODE_RXERR:
		{
			LOCAL_PRINTF("ERR: nic_eth0 Rx Error\n\r");
			f_thisNetDevd_ptr->m_netDevStatus.m_rxErrNum++;
			break;
		}
		case ANOS_NETDEV_ECODE_OTHERR:
		{
			LOCAL_PRINTF("ERR: nic_eth0 Other Error\n\r");
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: nic_eth0 : Unknow Error Code!\n\r");
			return ANOS_ERROR;
			break;
		}
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 将数据包发送到以太网1设备的硬件发送接口
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_txNpktd_ptr 待发送的数据包描述符指针
	 * @param f_txQos 发送的QoS(服务质量)级别,必须为 ANOS_QOS_LEVEL_ETH
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 发送成功,数据包已通过硬件发送
	 *         - ANOS_ERROR: 发送失败,可能原因包括:
	 *                       - 设备ID不匹配 ETHERNET_1_NET_DEV_ID
	 *                       - QoS级别不等于 ANOS_QOS_LEVEL_ETH
	 *                       - 硬件发送失败(XBSP_EMACPS_1_Send 返回错误)
	 * @note 该函数用于以太网1设备的发送操作.
	 *       - 验证设备ID是否为 ETHERNET_1_NET_DEV_ID
	 *       - 检查QoS级别是否为 ANOS_QOS_LEVEL_ETH
	 *       - 调用 XBSP_EMACPS_1_Send 将数据包发送到硬件
	 * 		 - 入队带有临界区保护
	 * @warning 当前实现中 Eth_dest_mac 和 Eth_type 未初始化,需补充查找逻辑以确保正确发送.
	 */
	static anos_err_t anos_netdev_eth_1_trans(anos_netdevd_t *f_thisNetDevd_ptr,
											  anos_pktd_t *f_txNpktd_ptr,
											  anos_netdev_qos_level_t f_txQos)
	{
		anos_err_t r;

		if (f_thisNetDevd_ptr == ANOS_NULL || f_txNpktd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: netdev_eth_1_trans : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != ETHERNET_1_NET_DEV_ID)
		{
			LOCAL_PRINTF("ERR: netdev_eth_1_trans : Dev[%d] ID Error != %d!\n\r", f_thisNetDevd_ptr->m_id, ETHERNET_1_NET_DEV_ID);
			return ANOS_ERROR;
		}

		if (f_txQos != ANOS_QOS_LEVEL_ETH)
		{
			LOCAL_PRINTF("ERR: netdev_eth_1_trans : QoS Level [%d] != ANOS_QOS_LEVEL_ETH [%d] Error!\n\r", f_txQos, ANOS_QOS_LEVEL_ETH);
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = XBSP_EMACPS_1_Send(f_txNpktd_ptr,
							   f_txNpktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr,
							   f_txNpktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_type);
		_critical_sec_end();

		if (r != ANOS_EOK)
		{
			anos_netdev_eth_1_err_callback(f_thisNetDevd_ptr, ANOS_NETDEV_ECODE_TXERR);
			LOCAL_PRINTF("ERR: netdev_eth_1_trans : EMACPS Trans Error!\n\r");
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

	/**
	 * @brief 通过以太网设备1接收网络数据包
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_rxNpktd_pp 指向存储接收到的数据包指针的指针(输出参数)
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 操作成功(成功接收数据包或硬件接收无错误)
	 *         - ANOS_ERROR: 操作失败,可能原因包括:
	 *                       - 输入参数为空(f_thisNetDevd_ptr 或 f_rxNpktd_pp 为 NULL)
	 *                       - 设备ID不匹配 ETHERNET_1_NET_DEV_ID
	 *                       - 硬件接收失败(XBSP_EMACPS_1_Recv 返回错误)
	 * @note 该函数用于从以太网1设备的硬件接口接收数据包:
	 *       - 验证输入参数和设备ID的有效性
	 *       - 调用 XBSP_EMACPS_1_Recv 从硬件接收数据包并赋值给 f_rxNpktd_pp
	 *       - 成功接收后,将设备描述符绑定到数据包结构
	 * 		 - 出队带有临界区保护
	 * @warning 调用者需确保 f_rxNpktd_pp 在调用前未分配内存,因为此函数会直接赋值硬件返回的指针
	 */
	anos_err_t anos_netdev_eth_1_recv(anos_netdevd_t *f_thisNetDevd_ptr, anos_pktd_t **f_rxNpktd_pp)
	{
		anos_err_t r = ANOS_EOK;
		if (f_thisNetDevd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: netdev_eth_1_recv : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != ETHERNET_1_NET_DEV_ID)
		{
			LOCAL_PRINTF("ERR: netdev_eth_1_recv : Dev[%d] ID Error != %d!\n\r",
						 f_thisNetDevd_ptr->m_id,
						 ETHERNET_1_NET_DEV_ID);
			return ANOS_ERROR;
		}

		_critical_sec_start();
		r = XBSP_EMACPS_1_Recv(f_rxNpktd_pp);
		_critical_sec_end();

		if (r != ANOS_EOK)
		{
			anos_netdev_eth_1_err_callback(f_thisNetDevd_ptr, ANOS_NETDEV_ECODE_RXERR);
			LOCAL_PRINTF("ERR: netdev_eth_1_recv : EMACPS Recv Error\n\r");
			return ANOS_ERROR;
		}
		(*f_rxNpktd_pp)->m_i_netdev_ptr = f_thisNetDevd_ptr;

		return ANOS_EOK;
	}

	/**
	 * @brief 以太网设备1的错误回调函数
	 * @param f_thisNetDevd_ptr 指向当前网络设备的描述符指针
	 * @param f_usrPara_ptr 指向用户自定义参数的指针,用于传递额外上下文信息
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 操作成功(当前实现中未定义具体成功逻辑)
	 *         - ANOS_ERROR: 操作失败,可能原因包括:
	 *                       - 设备描述符为空
	 *                       - 设备ID不匹配 ETHERNET_1_NET_DEV_ID
	 * @note 该函数为以太网设备1的错误处理回调.
	 *       - 当前实现仅进行基本验证并记录错误,具体错误处理逻辑待扩展
	 *       - 建议根据 f_usrPara_ptr 提供上下文实现具体错误处理
	 * @warning 当前实现未使用 f_usrPara_ptr,建议完善以支持更灵活的错误处理
	 */
	anos_err_t anos_netdev_eth_1_err_callback(anos_netdevd_t *f_thisNetDevd_ptr, int f_errCode)
	{
		if (f_thisNetDevd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: nic_eth1 : Inalid Error!\n\r");
			return ANOS_ERROR;
		}

		if (f_thisNetDevd_ptr->m_id != ETHERNET_1_NET_DEV_ID)
		{
			LOCAL_PRINTF("ERR: nic_eth1 : Dev[%d] ID Error != %d!\n\r", f_thisNetDevd_ptr->m_id, ETHERNET_1_NET_DEV_ID);
			return ANOS_ERROR;
		}

		f_thisNetDevd_ptr->m_netDevStatus.m_errCallbackNum++;
		switch (f_errCode)
		{
		case ANOS_NETDEV_ECODE_TXERR:
		{
			LOCAL_PRINTF("ERR: nic_eth1 Tx Error\n\r");
			f_thisNetDevd_ptr->m_netDevStatus.m_txErrNum++;
			break;
		}
		case ANOS_NETDEV_ECODE_RXERR:
		{
			LOCAL_PRINTF("ERR: nic_eth1 Rx Error\n\r");
			f_thisNetDevd_ptr->m_netDevStatus.m_rxErrNum++;
			break;
		}
		case ANOS_NETDEV_ECODE_OTHERR:
		{
			LOCAL_PRINTF("ERR: nic_eth1 Other Error\n\r");
			break;
		}

		default:
		{
			LOCAL_PRINTF("ERR: nic_eth1 : Unknow Error Code!\n\r");
			return ANOS_ERROR;
			break;
		}
		}

		return ANOS_EOK;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 创建网络设备
	 * @param f_netdevd_ptr 指向待初始化的网络设备描述符指针
	 * @param f_dev_name 设备名称字符串,长度不超过 ANOS_NET_DEVICE_NAME_MAXLEN
	 * @param f_dev_id 设备唯一ID,不能与已有设备ID冲突
	 * @param f_isThisNetDevVirtual 此网络设备是否是虚拟设备
	 * @param f_dev_type 设备类型(如以太网 无线等)
	 * @param f_dev_mac_addr 设备MAC地址(6字节)
	 * @param f_dev_ipv4_config_ptr IPv4配置结构体指针
	 * @param f_dev_ipv6_config_ptr IPv6配置结构体指针
	 * @param f_dev_mtu 最大传输单元(MTU)
	 * @param f_tran_list_ptr 发送队列指针
	 * @param f_recv_list_ptr 接收队列指针
	 * @param f_tx_fun_ptr 发送函数指针
	 * @param f_rx_fun_ptr 接收函数指针
	 * @param f_err_callback_ptr 错误回调函数指针
	 * @param f_errCallbackPara_ptr 错误回调参数指针
	 * @param f_user_callback_ptr 用户回调函数指针
	 * @param f_usrCallbackPara_ptr 用户回调参数指针
	 * @return anos_err_t 初始化结果
	 *         - ANOS_EOK: 初始化成功
	 *         - ANOS_ERROR: 初始化失败,可能原因包括:
	 *                       - 输入参数无效
	 *                       - 设备ID与已有设备冲突
	 * @note 该函数初始化网络设备结构体,设置基本属性和回调函数:
	 *       - 检查设备名称长度是否超过 ANOS_NET_DEVICE_NAME_MAXLEN,并确保以空字符结尾
	 *       - 检查设备ID是否重复,若重复则返回错误
	 *       - 初始操作状态为"未运行",完成后设置为"运行"
	 *       - 将设备加入全局查找链表 g_anosNetdevLookupList_ptr
	 * @warning 当前实现存在以下问题:
	 *          - 未检查指针参数(如 f_tran_list_ptr f_recv_list_ptr)的有效性,可能导致内存访问错误
	 *          - 未处理内存分配失败的情况(如链表节点)
	 */
	anos_err_t ANOS_Netdev_Creat(anos_netdevd_t *f_netdevd_ptr,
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
								 anos_netdev_callback_fun_ptr *f_err_callback_ptr)
	{
		anos_netdevd_t *it_netdevd_ptr;
		anos_netdevd_t *tmp_netdevd_ptr;

		if (f_netdevd_ptr == ANOS_NULL ||
			f_dev_mac_addr == ANOS_NULL ||
			f_dev_mtu == 0 ||
			f_tran_list_ptr == ANOS_NULL ||
			f_recv_list_ptr == ANOS_NULL ||
			f_tx_fun_ptr == ANOS_NULL ||
			f_rx_fun_ptr == ANOS_NULL ||
			f_dev_ipv4_config_ptr == ANOS_NULL ||
			f_dev_ipv6_config_ptr == ANOS_NULL ||
			f_err_callback_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Netdev_Creat : Invalid!\n\r");
			return ANOS_ERROR;
		}

		_critical_sec_start();
		//* 节点初始化
		anos_list_init(&(f_netdevd_ptr->m_netDevNode));

		//* 禁止相同网卡ID
		anos_netdev_list_foreach_entry_safe(g_anosNetdevLookupList_ptr, it_netdevd_ptr, tmp_netdevd_ptr)
		{
			if (it_netdevd_ptr->m_id == f_dev_id)
			{
				_critical_sec_end();
				LOCAL_PRINTF("ERR: ANOS_Netdev_Creat : Net Dev ID[%d] Readded!\n\r", f_dev_id);
				return ANOS_ERROR;
			}
		}

		//* 参数配置赋值
		f_netdevd_ptr->m_id = f_dev_id;
		f_netdevd_ptr->m_flags = e_flag_up;
		f_netdevd_ptr->m_operstate = e_oper_down;
		f_netdevd_ptr->m_type = f_dev_type;
		f_netdevd_ptr->isThisNetDevVirtual = f_isThisNetDevVirtual;

		uint32_t ix = 0;
		for (ix = 0; ix < ANOS_NET_DEVICE_NAME_MAXLEN; ix++)
		{
			if (ix == ANOS_NET_DEVICE_NAME_MAXLEN - 1 || f_dev_name[ix] == '\0')
			{
				f_netdevd_ptr->m_devName[ix] = '\0';
			}
			else
			{
				f_netdevd_ptr->m_devName[ix] = f_dev_name[ix];
			}
		}

		memcpy(f_netdevd_ptr->m_macAddr, f_dev_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
		memcpy(&(f_netdevd_ptr->m_in4Config), f_dev_ipv4_config_ptr, sizeof(anos_in4_config_t));
		memcpy(&(f_netdevd_ptr->m_in6Config), f_dev_ipv6_config_ptr, sizeof(anos_in6_config_t));

		f_netdevd_ptr->mtu = f_dev_mtu;
		f_netdevd_ptr->m_txWaitTransList_ptr = f_tran_list_ptr;
		f_netdevd_ptr->m_rxWaitProcList_ptr = f_recv_list_ptr;
		f_netdevd_ptr->m_doTx_ptr = f_tx_fun_ptr;
		f_netdevd_ptr->m_doRx_ptr = f_rx_fun_ptr;
		f_netdevd_ptr->m_errCallback_ptr = f_err_callback_ptr;
		f_netdevd_ptr->m_netDevStatus.m_rxBytes = 0;
		f_netdevd_ptr->m_netDevStatus.m_rxErrNum = 0;
		f_netdevd_ptr->m_netDevStatus.m_rxPackets = 0;
		f_netdevd_ptr->m_netDevStatus.m_txBytes = 0;
		f_netdevd_ptr->m_netDevStatus.m_txErrNum = 0;
		f_netdevd_ptr->m_netDevStatus.m_txPackets = 0;
		f_netdevd_ptr->m_netDevStatus.m_rxFilterDropPackets = 0;
		f_netdevd_ptr->m_netDevStatus.m_txHubDropPackets = 0;

		anos_list_add_tail(g_anosNetdevLookupList_ptr, &(f_netdevd_ptr->m_netDevNode));
		_critical_sec_end();

		f_netdevd_ptr->m_operstate = e_oper_up;

		return ANOS_EOK;
	}

	/**
	 * @brief 销毁网络设备
	 * @param f_netdevd_ptr 指向待销毁的网络设备描述符指针
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 销毁成功
	 *         - ANOS_ERROR: 当前实现未定义失败场景(建议完善)
	 * @note 该函数用于清理网络设备结构体并从全局查找链表中移除:
	 *       - 将所有成员变量重置为初始状态(如 NULL 或 0)
	 *       - 从 g_anosNetdevLookupList_ptr 中移除设备节点
	 *       - 设置设备操作状态为"未运行"
	 * @warning 当前实现未检查 f_netdevd_ptr 是否有效,可能导致未定义行为
	 */
	anos_err_t ANOS_Netdev_Destroy(anos_netdevd_t *f_netdevd_ptr)
	{
		if (f_netdevd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ANOS_Netdev_Destroy : Invalid!\n\r");
			return ANOS_ERROR;
		}

		uint32_t ix;

		_critical_sec_start();
		f_netdevd_ptr->m_operstate = e_oper_down;

		anos_list_del(g_anosNetdevLookupList_ptr, &(f_netdevd_ptr->m_netDevNode));
		for (ix = 0; ix < ANOS_NET_DEVICE_NAME_MAXLEN; ix++)
		{
			f_netdevd_ptr->m_devName[ix] = ANOS_NULL;
		}
		f_netdevd_ptr->m_doRx_ptr = ANOS_NULL;
		f_netdevd_ptr->m_doTx_ptr = ANOS_NULL;
		f_netdevd_ptr->m_errCallback_ptr = ANOS_NULL;
		f_netdevd_ptr->m_flags = e_flag_up;
		f_netdevd_ptr->m_id = -1;
		f_netdevd_ptr->isThisNetDevVirtual = ANOS_FALSE;
		memset(&(f_netdevd_ptr->m_in4Config), 0, sizeof(anos_in4_config_t));
		memset(&(f_netdevd_ptr->m_in6Config), 0, sizeof(anos_in6_config_t));
		memset(f_netdevd_ptr->m_macAddr, 0, ANOS_HIGH_MAC_ADDR_MAXLEN);
		f_netdevd_ptr->m_netDevStatus.m_rxBytes = 0;
		f_netdevd_ptr->m_netDevStatus.m_rxErrNum = 0;
		f_netdevd_ptr->m_netDevStatus.m_rxPackets = 0;
		f_netdevd_ptr->m_netDevStatus.m_txBytes = 0;
		f_netdevd_ptr->m_netDevStatus.m_txErrNum = 0;
		f_netdevd_ptr->m_netDevStatus.m_txPackets = 0;
		f_netdevd_ptr->m_netDevStatus.m_rxFilterDropPackets = 0;
		f_netdevd_ptr->m_netDevStatus.m_txHubDropPackets = 0;
		f_netdevd_ptr->m_rxWaitProcList_ptr = ANOS_NULL;
		f_netdevd_ptr->m_txWaitTransList_ptr = ANOS_NULL;
		f_netdevd_ptr->m_type = e_type_void;
		f_netdevd_ptr->mtu = 0;
		_critical_sec_end();

		return ANOS_EOK;
	}

	/**
	 * @brief 初始化ANOS网络设备模块
	 * @param None
	 * @return anos_err_t 操作结果
	 *         - ANOS_EOK: 初始化成功
	 *         - ANOS_ERROR: 初始化失败,可能原因包括:
	 *                       - 以太网0设备(ETH0)创建失败
	 *                       - 以太网1设备(ETH1)创建失败
	 *                       - 混合接入网卡(Hybrid NIC)创建失败
	 * @note 该函数用于初始化ANOS网络设备模块:
	 *       - 初始化全局设备查找链表 g_anosNetdevLookupList
	 *       - 创建并配置以太网0设备(ETH0),包括IPv4和IPv6默认配置
	 *       - 创建并配置以太网1设备(ETH1),包括IPv4和IPv6默认配置
	 *       - 创建并配置混合接入网卡(Hybrid NIC),支持IEEE802类型
	 *       - 预留其他网卡初始化的扩展位置
	 *       - 调用前需确保硬件配置(如MAC地址 IP地址 队列指针)已正确定义
	 */
	anos_err_t ANOS_Netdev_Init(void)
	{
		anos_err_t r = ANOS_EOK;

		//* 初始化网卡链表
		g_anosNetdevLookupList_ptr = &g_anosNetdevLookupList;
		anos_list_init(g_anosNetdevLookupList_ptr);

#if (ANOS_DEVICE_ETH0_ENABLE)
		//* 以太网0 网卡初始化
		g_eth0_nic_ptr = &g_eth0_nic;
		anos_in4_config_t eth0_ipv4_default_config;
		anos_in6_config_t eth0_ipv6_default_config;
		Ipv4_Aton(g_eth0_default_ipv4_addr, &(eth0_ipv4_default_config.m_in4_addr));
		Ipv4_Aton(g_eth0_default_ipv4_netmask, &(eth0_ipv4_default_config.m_netmask));
		Ipv4_Aton(g_eth0_default_ipv4_broadcast, &(eth0_ipv4_default_config.m_broadcast));
		// Ipv6_Addr_Aton(&(eth0_ipv6_default_config.m_in6_addr), g_eth0_default_ipv6_addr);
		Ipv6_Addr_Aton(g_eth0_default_ipv6_addr, &(eth0_ipv6_default_config.m_in6_addr));
		eth0_ipv6_default_config.m_prefixLen = g_eth0_dafault_ipv6_prefixlen;
		eth0_ipv6_default_config.m_nextConfig_ptr = ETHERNET_0_NET_DEV_DEFAULT_IPV6_NEXT_CONFIG_PTR;

		r = ANOS_Netdev_Creat(g_eth0_nic_ptr,
							  ETHERNET_0_NET_DEV_NAME,
							  ETHERNET_0_NET_DEV_ID,
							  ANOS_FALSE,
							  e_type_ether,
							  g_eth0_macAddr,			   // 来自 xbsp_emacps.h
							  &(eth0_ipv4_default_config), // 默认 ipv4 配置
							  &(eth0_ipv6_default_config), // 默认 ipv6 配置
							  ETHERNET_0_NET_MTU,
							  g_eth0_txWaitTransQ_ptr, // 来自 xbsp_emacps.h
							  g_eth0_rxWaitRecvQ_ptr,  // 来自 xbsp_emacps.h
							  anos_netdev_eth_0_trans,
							  anos_netdev_eth_0_recv,
							  anos_netdev_eth_0_err_callback);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Netdev_Init : Eth0 Creat Error!\n\r");
			return ANOS_ERROR;
		}
#endif

#if (ANOS_DEVICE_ETH1_ENABLE)
		//* 以太网1 网卡初始化
		g_eth1_nic_ptr = &g_eth1_nic;
		anos_in4_config_t eth1_ipv4_default_config;
		anos_in6_config_t eth1_ipv6_default_config;
		Ipv4_Aton(g_eth1_default_ipv4_addr, &(eth1_ipv4_default_config.m_in4_addr));
		Ipv4_Aton(g_eth1_default_ipv4_netmask, &(eth1_ipv4_default_config.m_netmask));
		Ipv4_Aton(g_eth1_default_ipv4_broadcast, &(eth1_ipv4_default_config.m_broadcast));
		Ipv6_Addr_Aton(g_eth1_default_ipv6_addr, &(eth1_ipv6_default_config.m_in6_addr));
		eth1_ipv6_default_config.m_prefixLen = g_eth1_dafault_ipv6_prefixlen;
		eth1_ipv6_default_config.m_nextConfig_ptr = ETHERNET_1_NET_DEV_DEFAULT_IPV6_NEXT_CONFIG_PTR;

		r = ANOS_Netdev_Creat(g_eth1_nic_ptr,
							  ETHERNET_1_NET_DEV_NAME,
							  ETHERNET_1_NET_DEV_ID,
							  ANOS_FALSE,
							  e_type_ether,
							  g_eth1_macAddr,			   // 来自 xbsp_emacps.h
							  &(eth1_ipv4_default_config), // 默认 ipv4 配置
							  &(eth1_ipv6_default_config), // 默认 ipv6 配置
							  ETHERNET_1_NET_MTU,
							  g_eth1_txWaitTransQ_ptr, // 来自 xbsp_emacps.h
							  g_eth1_rxWaitRecvQ_ptr,  // 来自 xbsp_emacps.h
							  anos_netdev_eth_1_trans,
							  anos_netdev_eth_1_recv,
							  anos_netdev_eth_1_err_callback);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Netdev_Init : Eth1 Creat Error!\n\r");
			return ANOS_ERROR;
		}
#endif

		//* 混合接入 网卡初始化
		// TODO: Implement hybrid NIC initialization if required
		g_hybrid_nic_ptr = &g_hybrid_nic;
		uint8_t g_hybrid_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = HYBRID_NET_DEV_MAC_ADDR;
		anos_in4_config_t hybrid_ipv4_default_config;
		anos_in6_config_t hybrid_ipv6_default_config;
		Ipv4_Aton(g_hybrid_default_ipv4_addr, &(hybrid_ipv4_default_config.m_in4_addr));
		Ipv4_Aton(g_hybrid_default_ipv4_netmask, &(hybrid_ipv4_default_config.m_netmask));
		Ipv4_Aton(g_hybrid_default_ipv4_broadcast, &(hybrid_ipv4_default_config.m_broadcast));
		Ipv6_Addr_Aton(g_hybrid_default_ipv6_addr, &(hybrid_ipv6_default_config.m_in6_addr));
		hybrid_ipv6_default_config.m_prefixLen = g_hybrid_dafault_ipv6_prefixlen;
		hybrid_ipv6_default_config.m_nextConfig_ptr = HYBRID_NET_DEV_DEFAULT_IPV6_NEXT_CONFIG_PTR;
		r = ANOS_Netdev_Creat(g_hybrid_nic_ptr,
							  HYBRID_NET_DEV_NAME,
							  HYBRID_NET_DEV_ID,
							  ANOS_FALSE,
							  e_type_ieee802,
							  g_hybrid_mac_addr,			 // g_eth0_macAddr, // 来自 xbsp_emacps.h
							  &(hybrid_ipv4_default_config), // 默认 ipv4 配置
							  &(hybrid_ipv6_default_config), // 默认 ipv6 配置
							  HYBRID_NET_MTU,
							  g_anosTxWaitProcList_ptr, // 来自 xbsp_emacps.h
							  g_anosRxWaitProcQ_ptr,
							  anos_netdev_hybrid_trans,
							  anos_netdev_hybrid_recv,
							  anos_netdev_hybrid_err_callback);
		if (r != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_Netdev_Init : Hybrid Creat Error!\n\r");
			return ANOS_ERROR;
		}

		//* 其他 网卡初始化
		// TODO: Implement other NIC initialization if required

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++