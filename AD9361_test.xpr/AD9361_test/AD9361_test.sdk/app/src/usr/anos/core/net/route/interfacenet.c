
#include "interfacenet.h"
#include "ipcalc.h"
#include "interfaces.h"
#include "defs.h"
#include "olsr.h"
#include "net_olsr.h"
#include "parser.h"
#include "scheduler.h"
#include "generate_msg.h"
#include "mantissa.h"
#include "lq_packet.h"
// #include "log.h"
#include "link_set.h"
#include "intaddr.h"

#include <assert.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>

#include "anostime.h"
#include "anostime_ex.h"
#include "anosnetdev.h"
#include "anosrand.h"

#define IFF_UP 1
#define IFF_BROADCAST 2
#define IFF_LOOPBACK 4

#define IPTOS_CLASS(class) ((class) & IPTOS_CLASS_MASK)

#define BUFSPACE (127 * 1024) /* max. input buffer size to request */

#define ROUTE_LOCAL_IP "192.168.1.1"
#define ROUTE_NETMASK "255.255.255.0"
#define ROUTE_BROAD "192.168.1.255"

static struct interface_olsr *glb_ifs;

void check_interfacenet_updates(void *foo __attribute__((unused)))
{
	struct olsr_if *tmp_if;

#ifdef DEBUG
	OLSR_PRINTF(3, "Checking for updates in the interface set\n\r");
#endif /* DEBUG */

	//  for (tmp_if = olsr_cnf->interfaces; tmp_if != NULL; tmp_if = tmp_if->next) {
	//    if (tmp_if->host_emul)
	//      continue;
	//
	//    if (olsr_cnf->host_emul)    /* XXX: TEMPORARY! */
	//      continue;
	//
	//    if (!tmp_if->cnf->autodetect_chg) {
	// #ifdef DEBUG
	//      /* Don't check this interface */
	//      OLSR_PRINTF(3, "Not checking interface %s\n\r", tmp_if->name);
	// #endif /* DEBUG */
	//      continue;
	//    }

	/*
	if (tmp_if->configured) {
	  chk_if_changed(tmp_if);
	} else {
	  chk_if_up(tmp_if, 3);
	}
	*/
	// chk_if_up_siml(tmp_if, 3);

	return;
}

uint32_t BSWAP_32(uint32_t x)
{
	return (((uint32_t)(x) & 0xff000000) >> 24) |
		   (((uint32_t)(x) & 0x00ff0000) >> 8) |
		   (((uint32_t)(x) & 0x0000ff00) << 8) |
		   (((uint32_t)(x) & 0x000000ff) << 24);
}

// 这里是确定本地接收到此pkt的接口描述符是哪一个,当有多个接口描述符时,需要根据此包的进入设备的ip地址与本地olsr接口描述符的ip地址进行比较,选择出收到的olsr接口
struct interface_olsr *olsr_trans_ifs(anos_pktd_t *f_pbuf_ptr)
{
	struct interface_olsr *r_if_ptr;
	struct interface_olsr *tmp_if_ptr = ifnet;
	// OLSR_PRINTF(3, "Initializing parser...\n\r");

	/* Initialize the packet functions */
	// 当有多个接口描述符时,需要进行while遍历比对
	// ifnet这个头指针就可以充当glb_ifs,进而拿到整个olsr接口链表
	while (tmp_if_ptr)
	{
		r_if_ptr = if_ifwithaddr(&((anos_netdevd_t *)(f_pbuf_ptr->m_i_netdev_ptr))->m_in6Config.m_in6_addr);
		if (r_if_ptr != ANOS_NULL)
		{
			return r_if_ptr;
		}
		tmp_if_ptr = tmp_if_ptr->int_next;
	}

	// return glb_ifs;
	return ANOS_NULL;
}

/**
 * Initializes a interface described by iface,
 * if it is set up and is of the correct type.
 *
 *@param iface the olsr_if struct describing the interface
 *@param debuglvl the debug level
 *@return -1 when emulated (iface->host_emul), 0 on error, 1 on succes
 */
// int chk_if_up_siml(struct olsr_if *iface, int debuglvl __attribute__((unused)))
// {
// 	struct interface_olsr ifs, *ifp;
// 	// struct ifreq ifr;
// 	anos_netdevd_t *netdev_ptr;
// 	ip_addr_t ip_addr, ip_netmask, ip_broad;
// 	ipv6_addr_t ip6_addr, ip6_broad, ip6_eth_addr;
// 	union olsr_ip_addr null_addr;
// 	anos_tw_taskmd_t *hello_Taskmd_ptr, *tc_Taskmd_ptr, *mid_Taskmd_ptr, *hna_Taskmd_ptr, *process_route_change_Taskmd_ptr;
// 	size_t name_size;

// 	if (iface->host_emul)
// 		return -1;

// 	memset(&ifs, 0, sizeof(struct interface_olsr));

// 	ifs.int_flags = (IFF_UP | IFF_BROADCAST | IFF_LOOPBACK);
// 	ifs.is_hcif = false;

// 	/* trying to detect if interface is wireless. 鍒ゆ柇璇ユ帴鍙ｆ槸鍚︿负鏃犵嚎鎺ュ彛 */

// 	ifs.is_wireless = 0; // my_test

// 	if (ifs.is_wireless)
// 		OLSR_PRINTF(debuglvl, "\tWireless interface detected\n\r");
// 	else
// 		OLSR_PRINTF(debuglvl, "\tNot a wireless interface\n\r");

// 	// netdev_for_each(netdev_ptr)
// 	// {
// 	//   switch ((netdev_ptr->flags & NETDEV_TYPE_MASK))
// 	//   {
// 	//   case NETDEV_TYPE_80211:
// 	//     // Ipv6_Addr_Aton("FF02::6D", &ip6_broad);
// 	//     // ip6_addr = netdev_ptr->ipv6_addr;
// 	//     // //ip_netmask = BSWAP_32(netdev_ptr->netmask);
// 	//     // //ip_broad = BSWAP_32(netdev_ptr->ip_addr);
// 	//     // memcpy(&ifs.int6_addr.sin6_addr, &ip6_addr, sizeof(struct in6_addr));
// 	//     // //memcpy(&ifs.int_netmask.sin_addr, &ip_netmask, sizeof(uint32_t));
// 	//     // memcpy(&ifs.int6_broadaddr.sin6_addr, &ip6_broad, sizeof(struct in6_addr));
// 	//     // //ifs.int_addr.sin_addr = uint32_t(ip_addr);
// 	//     break;
// 	//   case NETDEV_TYPE_ETHERNET:
// 	//     Ipv6_Addr_Aton("FF02::6D", &ip6_broad); // 广播地址
// 	//     ip6_eth_addr = netdev_ptr->ipv6_addr;
// 	//     memcpy(&ifs.int6_addr.sin6_addr, &ip6_eth_addr, sizeof(struct in6_addr));
// 	//     memcpy(&ifs.int6_broadaddr.sin6_addr, &ip6_broad, sizeof(struct in6_addr));
// 	//     break;
// 	//   default:
// 	//     break;
// 	//   }
// 	// }

// 	ifs.int6_addr.sin6_family = AF_INET6;
// 	/* Multicast */
// 	ifs.int6_broadaddr.sin6_family = AF_INET6;

// 	ifs.if_index = 1;

// 	/* Set interface metric */
// 	if (iface->cnf->weight.fixed)
// 		ifs.int_metric = iface->cnf->weight.value;
// 	else
// 		ifs.int_metric = 1;
// 	OLSR_PRINTF(1, "\tMetric: %d\n\r", ifs.int_metric);

// 	/* Get MTU */
// 	ifs.int_mtu = OLSR_DEFAULT_MTU;

// 	ifs.int_mtu -= (olsr_cnf->ip_version == AF_INET6) ? UDP_IPV6_HDRSIZE : UDP_IPV4_HDRSIZE;

// 	ifs.ttl_index = -32; /* For the first 32 TC's, fish-eye is disabled */

// 	name_size = strlen(iface->name) + 1;
// 	ifs.int_name = olsr_malloc(name_size, "Interface update 3");
// 	strscpy(ifs.int_name, iface->name, name_size);

// 	if (olsr_cnf->ip_version == AF_INET)
// 	{
// 		/* IP version 4 */
// 		ifs.ip_addr.v4 = ifs.int_addr.sin_addr;
// 		/*
// 		 *We create one socket for each interface and bind
// 		 *the socket to it. This to ensure that we can control
// 		 *on what interface the message is transmitted
// 		 */
// 	}
// 	else
// 	{
// 		/* IP version 6 */
// 		ifs.ip_addr.v6 = ifs.int6_addr.sin6_addr;
// 	}

// 	ifp = olsr_malloc(sizeof(struct interface_olsr), "Interface update 2");

// 	iface->configured = 1;
// 	iface->interf = ifp;

// 	/* XXX bad code */
// 	memcpy(ifp, &ifs, sizeof(struct interface_olsr));

// 	/* initialize backpointer */
// 	ifp->olsr_if = iface;

// 	ifp->immediate_send_tc = (iface->cnf->tc_params.emission_interval < iface->cnf->hello_params.emission_interval);
// 	if (olsr_cnf->max_jitter == 0)
// 	{
// 		/* max_jitter determines the max time to store to-be-send-messages, correlated with random() */
// 		olsr_cnf->max_jitter =
// 			ifp->immediate_send_tc ? iface->cnf->tc_params.emission_interval : iface->cnf->hello_params.emission_interval;
// 	}

// 	ifp->gen_properties = NULL;
// 	ifp->int_next = ifnet;
// 	ifnet = ifp;

// 	set_buffer_timer(ifp);

// 	/*
// 	 *Initialize sequencenumber as a random 16bit value
// 	 */
// 	ifp->olsr_seqnum = random() & 0xFFFF;

// 	/*
// 	 * Set main address if this is the only interface
// 	 */
// 	memset(&null_addr, 0, olsr_cnf->ipsize);
// 	if (ipequal(&null_addr, &olsr_cnf->main_addr))
// 	{
// 		struct ipaddr_str buf;
// 		olsr_cnf->main_addr = ifp->ip_addr;
// 		olsr_cnf->unicast_src_ip = ifp->ip_addr;
// 		// OLSR_PRINTF(1, "New main address: %s\n\r", olsr_ip_to_string(&buf, &olsr_cnf->main_addr));
// 	}

// 	/*
// 	 * Register functions for periodic message generation
// 	 */

// 	hello_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("hello_gen_timer",
// 											   olsr_cnf->lq_level == 0 ? generate_hello : olsr_output_lq_hello,
// 											   ifp,
// 											   (anos_tick_t)anos_absolute_ms_to_tick(1000),
// 											   (anos_tick_t)anos_absolute_ms_to_tick(1000));
// 	ifp->hello_gen_timer = hello_Taskmd_ptr->m_twTaskd_ptr;

// 	tc_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("tc_gen_timer",
// 											olsr_cnf->lq_level == 0 ? generate_tc : olsr_output_lq_tc,
// 											ifp,
// 											(anos_tick_t)anos_absolute_ms_to_tick(2000),
// 											(anos_tick_t)anos_absolute_ms_to_tick(2000));
// 	ifp->tc_gen_timer = tc_Taskmd_ptr->m_twTaskd_ptr;

// 	process_route_change_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("process_route_change", olsr_process_changes, ifp,
// 															  (anos_tick_t)anos_absolute_ms_to_tick(20),
// 															  (anos_tick_t)anos_absolute_ms_to_tick(20));
// 	ifp->process_route_change = process_route_change_Taskmd_ptr->m_twTaskd_ptr;

// 	hna_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("hna_gen_timer", generate_hna, ifp,
// 											 (anos_tick_t)anos_absolute_ms_to_tick(5000),
// 											 (anos_tick_t)anos_absolute_ms_to_tick(5000));
// 	ifp->hna_gen_timer = hna_Taskmd_ptr->m_twTaskd_ptr;
// 	/* Recalculate max topology hold time */
// 	if (olsr_cnf->max_tc_vtime < iface->cnf->tc_params.emission_interval)
// 	{
// 		olsr_cnf->max_tc_vtime = iface->cnf->tc_params.emission_interval;
// 	}
// 	ifp->hello_etime = (olsr_reltime)(iface->cnf->hello_params.emission_interval * MSEC_PER_SEC);
// 	ifp->valtimes.hello = reltime_to_me(iface->cnf->hello_params.validity_time * MSEC_PER_SEC);
// 	ifp->valtimes.tc = reltime_to_me(iface->cnf->tc_params.validity_time * MSEC_PER_SEC);
// 	ifp->valtimes.mid = reltime_to_me(iface->cnf->mid_params.validity_time * MSEC_PER_SEC);
// 	ifp->valtimes.hna = reltime_to_me(iface->cnf->hna_params.validity_time * MSEC_PER_SEC);

// 	ifp->mode = iface->cnf->mode;
// 	/* Set up buffer */
// 	net_add_buffer(ifp);
// 	glb_ifs = ifp;

// 	/*
// 	 *Call possible ifchange functions registered by plugins
// 	 */
// 	olsr_trigger_ifchange(ifp->if_index, ifp, IFCHG_IF_ADD);

// 	ANOS_Tw_Task_Add_ItMask(hello_Taskmd_ptr);
// 	ANOS_Tw_Task_Add_ItMask(tc_Taskmd_ptr);
// 	ANOS_Tw_Task_Add_ItMask(process_route_change_Taskmd_ptr);
// 	ANOS_Tw_Task_Add_ItMask(hna_Taskmd_ptr);
// 	return 1;
// }

#define IEEE80211_NETDEV_DEST_IPV6_2 "2001:4567:1111:2000::9999"

// struct olsr_if类型与struct interface_olsr类型之间的关系示意图

/*olsr_if1  ->  olsr_if2  ->  olsr_if3->null
 *	^  |          ^  |            ^    |
 *	|  ^		  |  ^            |    ^
 *interface_olsr1->interface_olsr2->interface_olsr3->null
 */
int test_eth_chk_if_up_siml(struct olsr_if *iface, int debuglvl __attribute__((unused)), anos_netdevd_t *f_netdev_ptr)
{
	struct interface_olsr ifs, *ifp;
	// struct ifreq ifr;
	ip_addr_t ip_addr, ip_netmask, ip_broad;
	ipv6_addr_t ip6_addr, ip6_broad, ip6_eth_addr;
	union olsr_ip_addr null_addr;
	anos_tw_taskmd_t *hello_Taskmd_ptr, *tc_Taskmd_ptr, *mid_Taskmd_ptr, *hna_Taskmd_ptr, *process_route_change_Taskmd_ptr;
	size_t name_size;
	anos_netdevd_t *tmpCNetDevd_ptr;
	anos_netdevd_t *itNetDevd_ptr;
	anos_err_t r;

	if (iface->host_emul)
		return -1;

	memset(&ifs, 0, sizeof(struct interface_olsr));

	ifs.int_flags = (IFF_UP | IFF_BROADCAST | IFF_LOOPBACK);
	ifs.is_hcif = false;

	/* trying to detect if interface is wireless. */

	ifs.is_wireless = 0; // my_test

	if (ifs.is_wireless)
		OLSR_PRINTF(debuglvl, "\tWireless interface detected\n\r");
	else
		OLSR_PRINTF(debuglvl, "\tNot a wireless interface\n\r");

	//  netdev_for_each(netdev_ptr)
	//  {
	//   switch((netdev_ptr->flags & NETDEV_TYPE_MASK))
	//   {
	//     case NETDEV_TYPE_80211:
	//       // Ipv6_Addr_Aton("FF02::6D", &ip6_broad);
	//       // ip6_addr = netdev_ptr->ipv6_addr;
	//       // //ip_netmask = BSWAP_32(netdev_ptr->netmask);
	//       // //ip_broad = BSWAP_32(netdev_ptr->ip_addr);
	//       // memcpy(&ifs.int6_addr.sin6_addr, &ip6_addr, sizeof(struct in6_addr));
	//       // //memcpy(&ifs.int_netmask.sin_addr, &ip_netmask, sizeof(uint32_t));
	//       // memcpy(&ifs.int6_broadaddr.sin6_addr, &ip6_broad, sizeof(struct in6_addr));
	//       // //ifs.int_addr.sin_addr = uint32_t(ip_addr);
	//       break;
	//     case NETDEV_TYPE_ETHERNET:
	// Ipv6_Addr_Aton("FF02::6D", &ip6_broad); // 广播地址
	// // 有网卡遍历后,后面要用
	// //  ip6_eth_addr = eth_netdev_ptr->mu_ip_config.m_in6_config.m_in6_addr;
	// Ipv6_Addr_Aton(IEEE80211_NETDEV_DEST_IPV6_2, &ip6_eth_addr);
	// memcpy(&ifs.int6_addr.sin6_addr, &ip6_eth_addr, sizeof(struct in6_addr));
	// memcpy(&ifs.int6_broadaddr.sin6_addr, &ip6_broad, sizeof(struct in6_addr));
	//       break;
	//     default:
	//       break;
	//   }
	//  }

	// anos_netdev_list_foreach_entry_safe(g_anosNetdevLookupList_ptr, itNetDevd_ptr, tmpCNetDevd_ptr)
	// {
	// 	if (strcmp(iface->name, itNetDevd_ptr->m_devName) == 0)
	// 	{
	Ipv6_Addr_Aton("FF02::6D", &ip6_broad); // 广播地址
	ip6_addr = f_netdev_ptr->m_in6Config.m_in6_addr;
	memcpy(&ifs.int6_addr.sin6_addr, &ip6_addr, sizeof(struct in6_addr));
	memcpy(&ifs.int6_broadaddr.sin6_addr, &ip6_broad, sizeof(struct in6_addr));
	// }
	//		else
	//		{
	//			LOCAL_PRINTF("ERR:name not match.\n\r");
	//			return 0;
	//		}
	// }

	ifs.int6_addr.sin6_family = AF_INET6;
	/* Multicast */
	ifs.int6_broadaddr.sin6_family = AF_INET6;

	ifs.if_index = 1;

	/* Set interface metric */
	if (iface->cnf->weight.fixed)
		ifs.int_metric = iface->cnf->weight.value;
	else
		ifs.int_metric = 1;
	OLSR_PRINTF(1, "\tMetric: %d\n\r", ifs.int_metric);

	/* Get MTU */
	ifs.int_mtu = OLSR_DEFAULT_MTU;

	ifs.int_mtu -= (olsr_cnf->ip_version == AF_INET6) ? UDP_IPV6_HDRSIZE : UDP_IPV4_HDRSIZE;

	ifs.ttl_index = -32; /* For the first 32 TC's, fish-eye is disabled */

	name_size = strlen(iface->name) + 1;
	ifs.int_name = olsr_malloc(name_size, "Interface update 3");
	strscpy(ifs.int_name, iface->name, name_size);

	if (olsr_cnf->ip_version == AF_INET)
	{
		/* IP version 4 */
		ifs.ip_addr.v4 = ifs.int_addr.sin_addr;
		/*
		 *We create one socket for each interface and bind
		 *the socket to it. This to ensure that we can control
		 *on what interface the message is transmitted
		 */
	}
	else
	{
		/* IP version 6 */
		// 设置ifs的ipv6地址
		ifs.ip_addr.v6 = ifs.int6_addr.sin6_addr;
	}

	// ifp才是真的interface_olsr.ifs是临时变量相当于tmp
	ifp = olsr_malloc(sizeof(struct interface_olsr), "Interface update 2");

	iface->configured = 1;
	// 链接olsr接口ifp
	iface->interf = ifp;

	/* XXX bad code */
	// 将tmp olsr接口ifs的内容copy给ifp
	memcpy(ifp, &ifs, sizeof(struct interface_olsr));

	/* initialize backpointer */
	// 初始化链接回指指针
	ifp->olsr_if = iface;

	ifp->immediate_send_tc = (iface->cnf->tc_params.emission_interval < iface->cnf->hello_params.emission_interval);
	if (olsr_cnf->max_jitter == 0)
	{
		/* max_jitter determines the max time to store to-be-send-messages, correlated with random() */
		olsr_cnf->max_jitter = ifp->immediate_send_tc ? iface->cnf->tc_params.emission_interval : iface->cnf->hello_params.emission_interval;
	}

	ifp->gen_properties = NULL;

	// 链接interface_olsr节点链表(头插)
	// 第一个ifp的尾指针指向ifnet(其内容尾为null)
	ifp->int_next = ifnet;
	// 更新ifnet当前所指:指向olsr接口的最新节点
	ifnet = ifp;

	set_buffer_timer(ifp);

	/*
	 *Initialize sequencenumber as a random 16bit value
	 */
	ifp->olsr_seqnum = random() & 0xFFFF;

	/*
	 * Set main address if this is the only interface
	 */
	memset(&null_addr, 0, olsr_cnf->ipsize);
	if (ipequal(&null_addr, &olsr_cnf->main_addr))
	{
		struct ipaddr_str buf;
		olsr_cnf->main_addr = ifp->ip_addr;
		olsr_cnf->unicast_src_ip = ifp->ip_addr;
		// OLSR_PRINTF(1, "New main address: %s\n\r", olsr_ip_to_string(&buf, &olsr_cnf->main_addr));
	}

	/*
	 * Register functions for periodic message generation
	 */
	// 给每个olsr接口创建路由造包定时器
	ifp->hello_gen_timer = anos_twtim_alloc();
	r = anos_twtim_reg(ifp->hello_gen_timer,
					   anos_time_twtim_set_abs_ms(OLSR_HELLO_OUTPUT_PERIOD),
					   e_twtimCountMode_down,
					   e_twtim_ctype_olsrInterface,
					   ifp,
					   olsr_cnf->lq_level == 0 ? generate_hello : olsr_output_lq_hello,
					   ifp);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr hello gen register failed.\n\r");
		return 0;
	}
	ifp->tc_gen_timer = anos_twtim_alloc();
	r = anos_twtim_reg(ifp->tc_gen_timer,
					   anos_time_twtim_set_abs_ms(OLSR_TC_OUTPUT_PERIOD),
					   e_twtimCountMode_down,
					   e_twtim_ctype_olsrInterface,
					   ifp,
					   olsr_cnf->lq_level == 0 ? generate_tc : olsr_output_lq_tc,
					   ifp);
	// r = ANOS_Olsr_Timer_Reg(&ifp->tc_gen_timer,
	// 						olsr_cnf->lq_level == 0 ? generate_tc : olsr_output_lq_tc,
	// 						ifp,
	// 						anos_time_twtim_set_abs_ms(1000),
	// 						ANOS_TRUE,
	// 						ifp,
	// 						e_olsr_interface_olsr);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr tc gen register failed.\n\r");
		return 0;
	}
	ifp->process_route_change = anos_twtim_alloc();
	r = anos_twtim_reg(ifp->process_route_change,
					   anos_time_twtim_set_abs_ms(OLSR_PROCESS_CHANGE_OUTPUT_PERIOD),
					   e_twtimCountMode_down,
					   e_twtim_ctype_olsrInterface,
					   ifp,
					   olsr_process_changes,
					   ifp);
	// r = ANOS_Olsr_Timer_Reg(&ifp->process_route_change,
	// 						olsr_process_changes,
	// 						ifp,
	// 						anos_time_twtim_set_abs_ms(1000),
	// 						ANOS_TRUE,
	// 						ifp,
	// 						e_olsr_interface_olsr);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr process_route_change gen register failed.\n\r");
		return 0;
	}

	ifp->hna_gen_timer = anos_twtim_alloc();
	r = anos_twtim_reg(ifp->hna_gen_timer,
					   anos_time_twtim_set_abs_ms(1000),
					   e_twtimCountMode_down,
					   e_twtim_ctype_olsrInterface,
					   ifp,
					   generate_hna,
					   ifp);
	// r = ANOS_Olsr_Timer_Reg(&ifp->hna_gen_timer,
	// 						generate_hna,
	// 						ifp,
	// 						anos_time_twtim_set_abs_ms(1000),
	// 						ANOS_TRUE,
	// 						ifp,
	// 						e_olsr_interface_olsr);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr hna gen register failed.\n\r");
		return 0;
	}

	if (olsr_cnf->max_tc_vtime < iface->cnf->tc_params.emission_interval)
	{
		olsr_cnf->max_tc_vtime = iface->cnf->tc_params.emission_interval;
	}
	ifp->hello_etime = (olsr_reltime)(iface->cnf->hello_params.emission_interval * MSEC_PER_SEC);
	ifp->valtimes.hello = reltime_to_me(iface->cnf->hello_params.validity_time * MSEC_PER_SEC);
	ifp->valtimes.tc = reltime_to_me(iface->cnf->tc_params.validity_time * MSEC_PER_SEC);
	ifp->valtimes.mid = reltime_to_me(iface->cnf->mid_params.validity_time * MSEC_PER_SEC);
	ifp->valtimes.hna = reltime_to_me(iface->cnf->hna_params.validity_time * MSEC_PER_SEC);

	ifp->mode = iface->cnf->mode;
	/* Set up buffer */
	// 给每个olsr接口创建输出缓冲区
	net_add_buffer(ifp);
	// ifnet这个头指针就可以充当glb_ifs,进而拿到整个olsr接口链表
	glb_ifs = ifp;

	/*
	 *Call possible ifchange functions registered by plugins
	 */
	olsr_trigger_ifchange(ifp->if_index, ifp, IFCHG_IF_ADD);

	// 启动定时器

	r = anos_twtim_add(ifp->hello_gen_timer);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr hello gen add failed.\n\r");
		return 0;
	}
	anos_twtim_it_enable(ifp->hello_gen_timer);
	anos_twtim_autoreload_enable(ifp->hello_gen_timer);
	anos_twtim_start(ifp->hello_gen_timer);

	r = anos_twtim_add(ifp->tc_gen_timer);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr tc gen add failed.\n\r");
		return 0;
	}
	anos_twtim_it_enable(ifp->tc_gen_timer);
	anos_twtim_autoreload_enable(ifp->tc_gen_timer);
	anos_twtim_start(ifp->tc_gen_timer);

	r = anos_twtim_add(ifp->process_route_change);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr process_route_change gen add failed.\n\r");
		return 0;
	}
	anos_twtim_it_enable(ifp->process_route_change);
	anos_twtim_autoreload_enable(ifp->process_route_change);
	anos_twtim_start(ifp->process_route_change);

	r = anos_twtim_add(ifp->hna_gen_timer);
	if (ANOS_ERROR == r)
	{
		LOCAL_PRINTF("ERR:chk_if_up_siml:interface_olsr hna gen add failed.\n\r");
		return 0;
	}
	anos_twtim_it_enable(ifp->hna_gen_timer);
	anos_twtim_autoreload_enable(ifp->hna_gen_timer);
	anos_twtim_start(ifp->hna_gen_timer);

	return 1;
}

// int test_80211_chk_if_up_siml(struct olsr_if *iface, int debuglvl __attribute__((unused)), anos_netdevd_t *w_netdev_ptr)
// {
// 	struct interface_olsr ifs, *ifp;
// 	// struct ifreq ifr;

// 	ip_addr_t ip_addr, ip_netmask, ip_broad;
// 	ipv6_addr_t ip6_addr, ip6_broad, ip6_eth_addr;
// 	union olsr_ip_addr null_addr;
// 	anos_tw_taskmd_t *hello_Taskmd_ptr, *tc_Taskmd_ptr, *mid_Taskmd_ptr, *hna_Taskmd_ptr, *process_route_change_Taskmd_ptr;
// 	size_t name_size;

// 	if (iface->host_emul)
// 		return -1;

// 	memset(&ifs, 0, sizeof(struct interface_olsr));

// 	ifs.int_flags = (IFF_UP | IFF_BROADCAST | IFF_LOOPBACK);
// 	ifs.is_hcif = false;

// 	/* trying to detect if interface is wireless. */

// 	ifs.is_wireless = 1; // my_test

// 	if (ifs.is_wireless)
// 		OLSR_PRINTF(debuglvl, "\tWireless interface detected\n\r");
// 	else
// 		OLSR_PRINTF(debuglvl, "\tNot a wireless interface\n\r");

// 	//  netdev_for_each(netdev_ptr)
// 	//  {
// 	//   switch((netdev_ptr->flags & NETDEV_TYPE_MASK))
// 	//   {
// 	//     case NETDEV_TYPE_80211:
// 	Ipv6_Addr_Aton("FF02::6D", &ip6_broad);
// 	ipv6_addr_copy(ip6_addr, w_netdev_ptr->m_in6Config.m_in6_addr);

// 	// ip_netmask = BSWAP_32(netdev_ptr->netmask);
// 	// ip_broad = BSWAP_32(netdev_ptr->ip_addr);
// 	memcpy(&ifs.int6_addr.sin6_addr, &ip6_addr, sizeof(struct in6_addr));
// 	// memcpy(&ifs.int_netmask.sin_addr, &ip_netmask, sizeof(uint32_t));
// 	memcpy(&ifs.int6_broadaddr.sin6_addr, &ip6_broad, sizeof(struct in6_addr));
// 	// ifs.int_addr.sin_addr = uint32_t(ip_addr);
// 	//       break;
// 	//     case NETDEV_TYPE_ETHERNET:
// 	//       // Ipv6_Addr_Aton("FF02::6D", &ip6_broad);//广播地址
// 	//       // ip6_eth_addr = netdev_ptr->ipv6_addr;
// 	//       // memcpy(&ifs.int6_addr.sin6_addr, &ip6_eth_addr, sizeof(struct in6_addr));
// 	//       // memcpy(&ifs.int6_broadaddr.sin6_addr, &ip6_broad, sizeof(struct in6_addr));
// 	//       break;
// 	//     default:
// 	//       break;
// 	//   }
// 	//  }

// 	ifs.int6_addr.sin6_family = AF_INET6;
// 	/* Multicast */
// 	ifs.int6_broadaddr.sin6_family = AF_INET6;

// 	ifs.if_index = 1;

// 	/* Set interface metric */
// 	if (iface->cnf->weight.fixed)
// 		ifs.int_metric = iface->cnf->weight.value;
// 	else
// 		ifs.int_metric = 1;
// 	OLSR_PRINTF(1, "\tMetric: %d\n\r", ifs.int_metric);

// 	/* Get MTU */
// 	ifs.int_mtu = OLSR_DEFAULT_MTU;

// 	ifs.int_mtu -= (olsr_cnf->ip_version == AF_INET6) ? UDP_IPV6_HDRSIZE : UDP_IPV4_HDRSIZE;

// 	ifs.ttl_index = -32; /* For the first 32 TC's, fish-eye is disabled */

// 	name_size = strlen(iface->name) + 1;
// 	ifs.int_name = olsr_malloc(name_size, "Interface update 3");
// 	strscpy(ifs.int_name, iface->name, name_size);

// 	if (olsr_cnf->ip_version == AF_INET)
// 	{
// 		/* IP version 4 */
// 		ifs.ip_addr.v4 = ifs.int_addr.sin_addr;
// 		/*
// 		 *We create one socket for each interface and bind
// 		 *the socket to it. This to ensure that we can control
// 		 *on what interface the message is transmitted
// 		 */
// 	}
// 	else
// 	{
// 		/* IP version 6 */
// 		ifs.ip_addr.v6 = ifs.int6_addr.sin6_addr;
// 	}

// 	ifp = olsr_malloc(sizeof(struct interface_olsr), "Interface update 2");

// 	iface->configured = 1;
// 	iface->interf = ifp;

// 	/* XXX bad code */
// 	memcpy(ifp, &ifs, sizeof(struct interface_olsr));

// 	/* initialize backpointer */
// 	ifp->olsr_if = iface;

// 	ifp->immediate_send_tc = (iface->cnf->tc_params.emission_interval < iface->cnf->hello_params.emission_interval);
// 	if (olsr_cnf->max_jitter == 0)
// 	{
// 		/* max_jitter determines the max time to store to-be-send-messages, correlated with random() */
// 		olsr_cnf->max_jitter =
// 			ifp->immediate_send_tc ? iface->cnf->tc_params.emission_interval : iface->cnf->hello_params.emission_interval;
// 	}

// 	ifp->gen_properties = NULL;
// 	ifp->int_next = ifnet;
// 	ifnet = ifp;

// 	set_buffer_timer(ifp);

// 	/*
// 	 *Initialize sequencenumber as a random 16bit value
// 	 */
// 	ifp->olsr_seqnum = random() & 0xFFFF;

// 	/*
// 	 * Set main address if this is the only interface
// 	 */
// 	memset(&null_addr, 0, olsr_cnf->ipsize);
// 	if (ipequal(&null_addr, &olsr_cnf->main_addr))
// 	{
// 		struct ipaddr_str buf;
// 		olsr_cnf->main_addr = ifp->ip_addr;
// 		olsr_cnf->unicast_src_ip = ifp->ip_addr;
// 		// OLSR_PRINTF(1, "New main address: %s\n\r", olsr_ip_to_string(&buf, &olsr_cnf->main_addr));
// 	}

// 	/*
// 	 * Register functions for periodic message generation
// 	 */

// 	hello_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("hello_gen_timer", olsr_cnf->lq_level == 0 ? test_80211_generate_hello : test_80211_olsr_output_lq_hello,
// 											   ifp,
// 											   (anos_tick_t)anos_absolute_ms_to_tick(1000),
// 											   (anos_tick_t)anos_absolute_ms_to_tick(1000));
// 	ifp->hello_gen_timer = hello_Taskmd_ptr->m_twTaskd_ptr;

// 	tc_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("tc_gen_timer", olsr_cnf->lq_level == 0 ? test_80211_generate_tc : olsr_output_lq_tc,
// 											ifp,
// 											(anos_tick_t)anos_absolute_ms_to_tick(2000),
// 											(anos_tick_t)anos_absolute_ms_to_tick(2000));
// 	ifp->tc_gen_timer = tc_Taskmd_ptr->m_twTaskd_ptr;

// 	process_route_change_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("process_route_change", olsr_process_changes, ifp,
// 															  (anos_tick_t)anos_absolute_ms_to_tick(20),
// 															  (anos_tick_t)anos_absolute_ms_to_tick(20));
// 	ifp->process_route_change = process_route_change_Taskmd_ptr->m_twTaskd_ptr;

// 	hna_Taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("hna_gen_timer", test_80211_generate_hna, ifp,
// 											 (anos_tick_t)anos_absolute_ms_to_tick(5000),
// 											 (anos_tick_t)anos_absolute_ms_to_tick(5000));
// 	ifp->hna_gen_timer = hna_Taskmd_ptr->m_twTaskd_ptr;

// 	/* Recalculate max topology hold time */
// 	if (olsr_cnf->max_tc_vtime < iface->cnf->tc_params.emission_interval)
// 	{
// 		olsr_cnf->max_tc_vtime = iface->cnf->tc_params.emission_interval;
// 	}
// 	ifp->hello_etime = (olsr_reltime)(iface->cnf->hello_params.emission_interval * MSEC_PER_SEC);
// 	ifp->valtimes.hello = reltime_to_me(iface->cnf->hello_params.validity_time * MSEC_PER_SEC);
// 	ifp->valtimes.tc = reltime_to_me(iface->cnf->tc_params.validity_time * MSEC_PER_SEC);
// 	ifp->valtimes.mid = reltime_to_me(iface->cnf->mid_params.validity_time * MSEC_PER_SEC);
// 	ifp->valtimes.hna = reltime_to_me(iface->cnf->hna_params.validity_time * MSEC_PER_SEC);

// 	ifp->mode = iface->cnf->mode;
// 	/* Set up buffer */
// 	net_add_buffer(ifp);
// 	glb_ifs = ifp;

// 	/*
// 	 *Call possible ifchange functions registered by plugins
// 	 */
// 	olsr_trigger_ifchange(ifp->if_index, ifp, IFCHG_IF_ADD);

// 	ANOS_Tw_Task_Add_ItMask(hello_Taskmd_ptr);
// 	ANOS_Tw_Task_Add_ItMask(tc_Taskmd_ptr);
// 	ANOS_Tw_Task_Add_ItMask(process_route_change_Taskmd_ptr);
// 	ANOS_Tw_Task_Add_ItMask(hna_Taskmd_ptr);
// 	return 1;
// }
