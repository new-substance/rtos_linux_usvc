/*
 * The olsr.org Optimized Link-State Routing daemon(olsrd)
 * Copyright (c) 2004, Andreas Tonnesen(andreto@olsr.org)
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * * Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in
 *   the documentation and/or other materials provided with the
 *   distribution.
 * * Neither the name of olsr.org, olsrd nor the names of its
 *   contributors may be used to endorse or promote products derived
 *   from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * Visit http://www.olsr.org for more information.
 *
 * If you find this software useful feel free to make a donation
 * to the project. For more information see the website or contact
 * the copyright holders.
 *
 */

#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <assert.h>
#include <fcntl.h>
// #include <time.h>

// #include <assert.h>
#include <stdlib.h>
#include "common/list.h"
#include "defs.h"

#include "builddata.h"
#include "olsr.h"
// #include "log.h"
#include "scheduler.h"

#include "parser.h"
#include "generate_msg.h"
#include "plugin_loader.h"
#include "apm.h"
#include "net_os.h"
#include "build_msg.h"
#include "net_olsr.h"
#include "mid_set.h"
#include "mpr_selector_set.h"

static void print_usage(bool error);

static int set_default_ifcnfs(struct olsr_if *, struct if_config_options *);

struct olsr_cookie_info *def_timer_ci = NULL;

/**
 * Main entrypoint
 */

anos_err_t anos_sys_route_init()
{
	anos_err_t r;
	struct if_config_options *default_ifcnf;
	// char conf_file_name[FILENAME_MAX];
	struct ipaddr_str buf;
	bool loadedConfig = false;
	anos_netdevd_t *tmpCNetDevd_ptr;
	anos_netdevd_t *itNetDevd_ptr;

	/* Init widely used statics */
	memset(&all_zero, 0, sizeof(union olsr_ip_addr));

	/*
	 * Set configfile name and
	 * check if a configfile name was given as parameter
	 */

	olsr_cnf = olsrd_get_default_cnf();

	default_ifcnf = get_default_if_config();
	if (default_ifcnf == NULL)
	{
		fprintf(stderr, "No default ifconfig found!\n\r");
		exit(EXIT_FAILURE);
	}

	// 这里是初始化olsr定时器池子,所以应该用不到
	//  /* Initialize route timers */
	//  olsr_init_route_timers();

	anos_netdev_list_foreach_entry_safe(g_anosNetdevLookupList_ptr, itNetDevd_ptr, tmpCNetDevd_ptr)
	{
		// olsr_create_olsrif(itNetDevd_ptr->m_devName, false);
		// // 现在break是为了只注册一个与以太网网卡eth0相关的olsr接口
		// break;
		if (memcmp(itNetDevd_ptr->m_devName, HYBRID_NET_DEV_NAME, sizeof HYBRID_NET_DEV_NAME) == 0)
		{
			olsr_create_olsrif(itNetDevd_ptr->m_devName, false);
			break;
		}
	}

	/*
	 * Set configuration for command-line specified interfaces
	 */
	set_default_ifcnfs(olsr_cnf->interfaces, default_ifcnf);

	/* free the default ifcnf */
	free(default_ifcnf);

	def_timer_ci = olsr_alloc_cookie("Default Timer Cookie", OLSR_COOKIE_TYPE_TIMER);

	/* Init empty TC timer */
	set_empty_tc_timer(timer_last_run);

	/* Initialize parser */
	olsr_init_parser();

	/* Initialize message sequencnumber */
	init_msg_seqno();

	/* Initialize dynamic willingness calculation */
	olsr_init_willingness();

	/* Initialize net */
	init_net();

	// hello_gen_timer_cookie = olsr_alloc_cookie("Hello Generation", OLSR_COOKIE_TYPE_TIMER);
	// tc_gen_timer_cookie = olsr_alloc_cookie("TC Generation", OLSR_COOKIE_TYPE_TIMER);
	// mid_gen_timer_cookie = olsr_alloc_cookie("MID Generation", OLSR_COOKIE_TYPE_TIMER);
	// hna_gen_timer_cookie = olsr_alloc_cookie("HNA Generation", OLSR_COOKIE_TYPE_TIMER);

	// chk_if_up_siml(tmp_if, 1);

	// netdev_for_each(netdev_ptr)
	// {
	//   switch((netdev_ptr->flags & NETDEV_TYPE_MASK))
	//   {
	//     case NETDEV_TYPE_80211:
	//          test_80211_chk_if_up_siml(tmp_if,1,netdev_ptr);
	//          break;
	//     case NETDEV_TYPE_ETHERNET:
	// test_eth_chk_if_up_siml(tmp_if, 1, netdev_ptr);
	//          break;
	//     default:
	//          break;
	//   }
	// }

	// r = ANOS_Olsr_Timer_Init();
	// if (ANOS_ERROR == r)
	// {
	//   LOCAL_PRINTF("ERR:ANOS_Olsr_Timer_Init:Olsr Timer Init Error.\n\r");
	//   return ANOS_ERROR;
	// }

	anos_netdev_list_foreach_entry_safe(g_anosNetdevLookupList_ptr, itNetDevd_ptr, tmpCNetDevd_ptr)
	{
		// if (tmp_if != ANOS_NULL)
		// {
		struct olsr_if *tmp_if;

		tmp_if = olsr_cnf->interfaces;
		while (tmp_if)
		{
			if (strcmp(tmp_if->name, itNetDevd_ptr->m_devName) == 0)
			{
				test_eth_chk_if_up_siml(tmp_if, 1, itNetDevd_ptr);
			}
			tmp_if = tmp_if->next;
		}

		// }
	}

	// test_eth_chk_if_up_siml(tmp_if,1,netdev_ptr);

	/* Initialisation of different tables to be used. */
	olsr_init_tables();

	link_changes = false;

	/* Like we're ever going to reach this ;-) */
	return ANOS_EOK;
} /* main */

static void olsr_shutdown_messages(void)
{
	struct interface_olsr *ifn;

	/* send TC reset */
	for (ifn = ifnet; ifn; ifn = ifn->int_next)
	{
		/* clean output buffer */
		net_output(ifn);

		/* send 'I'm gone' messages */
		if (olsr_cnf->lq_level > 0)
		{
			olsr_output_lq_tc(ANOS_NULL, ifn);
			olsr_output_lq_hello(ANOS_NULL, ifn);
		}
		else
		{
			generate_tc(ANOS_NULL, ifn);
			generate_hello(ANOS_NULL, ifn);
		}
		net_output(ifn);
	}
}

/**
 * Print the command line usage
 */
static void print_usage(bool error)
{
	fprintf(
		stderr,
		"%s"
		"usage: olsrd [-f <configfile>] [ -i interface1 interface2 ... ]\n\r"
		"  [-d <debug_level>] [-ipv6] [-multi <IPv6 multicast address>]\n\r"
		"  [-lql <LQ level>] [-lqw <LQ winsize>] [-lqnt <nat threshold>]\n\r"
		"  [-bcast <broadcastaddr>] [-ipc] [-delgw]\n\r"
		"  [-hint <hello interval (secs)>] [-tcint <tc interval (secs)>]\n\r"
		"  [-midint <mid interval (secs)>] [-hnaint <hna interval (secs)>]\n\r"
		"  [-T <Polling Rate (secs)>] [-nofork] [-hemu <ip_address>]\n\r"
		"  [-lql <LQ level>] [-lqa <LQ aging factor>]\n\r"
		"  [-pidfile <pid file>]\n\r",
		error ? "Error in command line parameters!\n\r" : "");
}

/**
 * Sets the provided configuration on all unconfigured
 * interfaces
 *
 * @param ifs a linked list of interfaces to check and possible update
 * @param cnf the default configuration to set on unconfigured interfaces
 */
// int set_default_ifcnfs(struct olsr_if *ifs, struct if_config_options *cnf)
// {
//   int changes = 0;

//   memset(ifs, 0, sizeof(struct olsr_if));
//   ifs->name = "routeinterface";

//   // while (ifs) {
//   // if (ifs->cnf == NULL) {
//   ifs->cnf = olsr_malloc(sizeof(struct if_config_options),
//                          "Set default config");
//   ifs->configured = false;
//   // 所指的olsr接口初始化置为空指针
//   ifs->interf = NULL;
//   ifs->host_emul = false;
//   // 将cnf的if_config_options配置copy到ifs->cnf
//   *ifs->cnf = *cnf;
//   changes++;
//   //}
//   // ifs = ifs->next;

//   return changes;
// }

int set_default_ifcnfs(struct olsr_if *ifs, struct if_config_options *cnf)
{
	int changes = 0;

	while (ifs)
	{
		// if (ifs->cnf == NULL)
		// {
		//   ifs->cnf = olsr_malloc(sizeof(struct if_config_options),
		//                          "Set default config");
		//   *ifs->cnf = *cnf;
		//   changes++;
		// }
		*ifs->cnf = *cnf;
		ifs = ifs->next;
	}
	return changes;
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
