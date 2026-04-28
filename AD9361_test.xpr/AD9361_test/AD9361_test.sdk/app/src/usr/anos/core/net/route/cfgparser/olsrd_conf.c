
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

#include "olsrd_conf.h"
#include "../ipcalc.h"
#include "../olsr_cfg.h"
#include "../defs.h"
#include "../net_olsr.h"
#include "../olsr.h"
#include "../egressTypes.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>

// 提供了一种高效 通用的区间重叠检测方法,适用于需要快速判断数值范围交集的场景.在系统级编程(如内存管理 调度器)和算法实现中尤为常见
#define valueInRange(value, low, high) ((low <= value) && (value <= high))

#define rangesOverlap(low1, high1, low2, high2) (                          \
	valueInRange(low1, low2, high2) || valueInRange(high1, low2, high2) || \
	valueInRange(low2, low1, high1) || valueInRange(high2, low1, high1))

static char interface_defaults_name[] = "[InterfaceDefaults]";

const char *FIB_METRIC_TXT[] = {
	"flat",
	"correct",
	"approx",
};

const char *GW_UPLINK_TXT[] = {
	"none",
	"ipv4",
	"ipv6",
	"both"};

const char *OLSR_IF_MODE[] = {
	"mesh",
	"ether"};

static char copyright_string[] __attribute__((unused)) =
	"The olsr.org Optimized Link-State Routing daemon(olsrd) Copyright (c) 2004, Andreas Tonnesen(andreto@olsr.org) All rights reserved.";

int current_line;

/* Global stuff externed in defs.h */
FILE *debug_handle;			   /* Where to send debug(defaults to stdout) */
struct olsrd_config *olsr_cnf; /* The global configuration */

/* prints an interface (and checks it againt the default config) and the inverted config */
static void
olsrd_print_interface_cnf(struct if_config_options *cnf, struct if_config_options *cnfi, bool defcnf)
{
	struct olsr_lq_mult *mult;
	int lq_mult_cnt = 0;
	char ipv6_buf[INET6_ADDRSTRLEN]; /* buffer for IPv6 inet_htop */

	if (cnf->ipv4_multicast.v4.s_addr)
	{
		// printf("\tIPv4 broadcast/multicast : %s%s\n\r", inet_ntop(cnf->ipv4_multicast.v4),DEFAULT_STR(ipv4_multicast.v4.s_addr));
	}
	else
	{
		xil_printf("\tIPv4 broadcast/multicast : AUTO%s\n\r", DEFAULT_STR(ipv4_multicast.v4.s_addr));
	}

	if (cnf->mode == IF_MODE_ETHER)
	{
		xil_printf("\tMode           : ether%s\n\r", DEFAULT_STR(mode));
	}
	else
	{
		xil_printf("\tMode           : mesh%s\n\r", DEFAULT_STR(mode));
	}

	xil_printf("\tHELLO emission/validity  : %0.2f%s/%0.2f%s\n\r", (double)cnf->hello_params.emission_interval, DEFAULT_STR(hello_params.emission_interval),
			   (double)cnf->hello_params.validity_time, DEFAULT_STR(hello_params.validity_time));
	xil_printf("\tTC emission/validity     : %0.2f%s/%0.2f%s\n\r", (double)cnf->tc_params.emission_interval, DEFAULT_STR(tc_params.emission_interval),
			   (double)cnf->tc_params.validity_time, DEFAULT_STR(tc_params.validity_time));
	xil_printf("\tMID emission/validity    : %0.2f%s/%0.2f%s\n\r", (double)cnf->mid_params.emission_interval, DEFAULT_STR(mid_params.emission_interval),
			   (double)cnf->mid_params.validity_time, DEFAULT_STR(mid_params.validity_time));
	xil_printf("\tHNA emission/validity    : %0.2f%s/%0.2f%s\n\r", (double)cnf->hna_params.emission_interval, DEFAULT_STR(hna_params.emission_interval),
			   (double)cnf->hna_params.validity_time, DEFAULT_STR(hna_params.validity_time));

	for (mult = cnf->lq_mult; mult != NULL; mult = mult->next)
	{
		lq_mult_cnt++;
		xil_printf("\tLinkQualityMult          : %s %0.2f %s\n\r", inet_ntop(olsr_cnf->ip_version, &mult->addr, ipv6_buf, sizeof(ipv6_buf)),
				   (double)(mult->value) / (double)65536.0, ((lq_mult_cnt > cnf->orig_lq_mult_cnt) ? " (d)" : ""));
	}

	xil_printf("\tAutodetect changes       : %s%s\n\r", cnf->autodetect_chg ? "yes" : "no", DEFAULT_STR(autodetect_chg));
}

static int olsrd_sanity_check_interface_cnf(struct if_config_options *io, struct olsrd_config *cnf, char *name)
{
	struct olsr_lq_mult *mult;

	/* HELLO interval */

	if (io->hello_params.validity_time < 0.0f)
	{
		if (cnf->lq_level == 0)
			io->hello_params.validity_time = NEIGHB_HOLD_TIME;

		else
			io->hello_params.validity_time = (int)(REFRESH_INTERVAL / cnf->lq_aging);
	}

	if (io->hello_params.emission_interval < cnf->pollrate || io->hello_params.emission_interval > io->hello_params.validity_time)
	{
		fprintf(stderr, "Bad HELLO parameters! (em: %0.2f, vt: %0.2f) for dev %s\n\r", (double)io->hello_params.emission_interval,
				(double)io->hello_params.validity_time, name);
		return -1;
	}

	/* TC interval */
	if (io->tc_params.emission_interval < cnf->pollrate || io->tc_params.emission_interval > io->tc_params.validity_time)
	{
		fprintf(stderr, "Bad TC parameters! (em: %0.2f, vt: %0.2f) for dev %s\n\r", (double)io->tc_params.emission_interval,
				(double)io->tc_params.validity_time, name);
		return -1;
	}

	if (cnf->min_tc_vtime > 0.0f && (io->tc_params.validity_time / io->tc_params.emission_interval) < 128.0f)
	{
		fprintf(stderr, "Please use a tc vtime at least 128 times the emission interval while using the min_tc_vtime hack.\n\r");
		return -1;
	}
	/* MID interval */
	if (io->mid_params.emission_interval < cnf->pollrate || io->mid_params.emission_interval > io->mid_params.validity_time)
	{
		fprintf(stderr, "Bad MID parameters! (em: %0.2f, vt: %0.2f) for dev %s\n\r", (double)io->mid_params.emission_interval,
				(double)io->mid_params.validity_time, name);
		return -1;
	}

	/* HNA interval */
	if (io->hna_params.emission_interval < cnf->pollrate || io->hna_params.emission_interval > io->hna_params.validity_time)
	{
		fprintf(stderr, "Bad HNA parameters! (em: %0.2f, vt: %0.2f) for dev %s\n\r", (double)io->hna_params.emission_interval,
				(double)io->hna_params.validity_time, name);
		return -1;
	}

	for (mult = io->lq_mult; mult; mult = mult->next)
	{
		if (mult->value > LINK_LOSS_MULTIPLIER)
		{
			struct ipaddr_str buf;

			fprintf(stderr, "Bad Linkquality multiplier ('%s' on IP %s: %0.2f)\n\r",
					name, olsr_ip_to_string(&buf, &mult->addr), (double)mult->value / (double)LINK_LOSS_MULTIPLIER);
			return -1;
		}
	}
	return 0;
}

int olsrd_sanity_check_cnf(struct olsrd_config *cnf)
{
	struct olsr_if *in = cnf->interfaces;
	struct if_config_options *io;

	/* Debug level */
	if (cnf->debug_level < MIN_DEBUGLVL || cnf->debug_level > MAX_DEBUGLVL)
	{
		fprintf(stderr, "Debuglevel %d is not allowed\n\r", cnf->debug_level);
		return -1;
	}

	/* IP version */
	if (cnf->ip_version != AF_INET && cnf->ip_version != AF_INET6)
	{
		fprintf(stderr, "Ipversion %d not allowed!\n\r", cnf->ip_version);
		return -1;
	}

	/* TOS range */
	if (cnf->tos > MAX_TOS)
	{
		fprintf(stderr, "TOS %d is not allowed\n\r", cnf->tos);
		return -1;
	}

	/* TOS ECN */
	if (cnf->tos & 0x03)
	{
		fprintf(stderr, "TOS %d has set ECN bits, not allowed\n\r", cnf->tos);
		return -1;
	}

	if (cnf->willingness_auto == false && (cnf->willingness > MAX_WILLINGNESS))
	{
		fprintf(stderr, "Willingness %d is not allowed\n\r", cnf->willingness);
		return -1;
	}

	/* Hysteresis */
	if (cnf->use_hysteresis == true)
	{
		if (cnf->hysteresis_param.scaling < (float)MIN_HYST_PARAM || cnf->hysteresis_param.scaling > (float)MAX_HYST_PARAM)
		{
			fprintf(stderr, "Hyst scaling %0.2f is not allowed\n\r", (double)cnf->hysteresis_param.scaling);
			return -1;
		}

		if (cnf->hysteresis_param.thr_high <= cnf->hysteresis_param.thr_low)
		{
			fprintf(stderr, "Hyst upper(%0.2f) thr must be bigger than lower(%0.2f) threshold!\n\r", (double)cnf->hysteresis_param.thr_high,
					(double)cnf->hysteresis_param.thr_low);
			return -1;
		}

		if (cnf->hysteresis_param.thr_high < (float)MIN_HYST_PARAM || cnf->hysteresis_param.thr_high > (float)MAX_HYST_PARAM)
		{
			fprintf(stderr, "Hyst upper thr %0.2f is not allowed\n\r", (double)cnf->hysteresis_param.thr_high);
			return -1;
		}

		if (cnf->hysteresis_param.thr_low < (float)MIN_HYST_PARAM || cnf->hysteresis_param.thr_low > (float)MAX_HYST_PARAM)
		{
			fprintf(stderr, "Hyst lower thr %0.2f is not allowed\n\r", (double)cnf->hysteresis_param.thr_low);
			return -1;
		}
	}

	/* Pollrate */
	if (cnf->pollrate < (float)MIN_POLLRATE || cnf->pollrate > (float)MAX_POLLRATE)
	{
		fprintf(stderr, "Pollrate %0.2f is not allowed\n\r", (double)cnf->pollrate);
		return -1;
	}

	/* NIC Changes Pollrate */

	if (cnf->nic_chgs_pollrate < (float)MIN_NICCHGPOLLRT || cnf->nic_chgs_pollrate > (float)MAX_NICCHGPOLLRT)
	{
		fprintf(stderr, "NIC Changes Pollrate %0.2f is not allowed\n\r", (double)cnf->nic_chgs_pollrate);
		return -1;
	}

	/* TC redundancy */
	if (cnf->tc_redundancy != 2)
	{
		fprintf(stderr, "Sorry, tc-redundancy 0/1 are not working on 0.5.6. "
						"It was discovered late in the stable tree development and cannot "
						"be solved without a difficult change in the dijkstra code. "
						"Feel free to contact the olsr-user mailinglist "
						"(http://www.olsr.org/?q=mailing-lists) to learn more "
						"about the problem. The next version of OLSR will have working "
						"tc-redundancy again.\n\r");
		return -1;
	}

	/* MPR coverage */
	if (cnf->mpr_coverage < MIN_MPR_COVERAGE || cnf->mpr_coverage > MAX_MPR_COVERAGE)
	{
		fprintf(stderr, "MPR coverage %d is not allowed\n\r", cnf->mpr_coverage);
		return -1;
	}

	/* Link Q and hysteresis cannot be activated at the same time */
	if (cnf->use_hysteresis == true && cnf->lq_level)
	{
		fprintf(stderr, "Hysteresis and LinkQuality cannot both be active! Deactivate one of them.\n\r");
		return -1;
	}

	/* Link quality level */
	if (cnf->lq_level != 0 && cnf->lq_level != 2)
	{
		fprintf(stderr, "LQ level %d is not allowed\n\r", cnf->lq_level);
		return -1;
	}

	/* Link quality window size */
	if (cnf->lq_level && (cnf->lq_aging < (float)MIN_LQ_AGING || cnf->lq_aging > (float)MAX_LQ_AGING))
	{
		fprintf(stderr, "LQ aging factor %f is not allowed\n\r", (double)cnf->lq_aging);
		return -1;
	}

	/* NAT threshold value */
	if (cnf->lq_level && (cnf->lq_nat_thresh < 0.1f || cnf->lq_nat_thresh > 1.0f))
	{
		fprintf(stderr, "NAT threshold %f is not allowed\n\r", (double)cnf->lq_nat_thresh);
		return -1;
	}

	if (in == NULL)
	{
		fprintf(stderr, "No interfaces configured!\n\r");
		return -1;
	}

	if (cnf->min_tc_vtime < 0.0f)
	{
		fprintf(stderr, "Error, negative minimal tc time not allowed.\n\r");
		return -1;
	}
	if (cnf->min_tc_vtime > 0.0f)
	{
		fprintf(stderr, "Warning, you are using the min_tc_vtime hack. We hope you know what you are doing... contact olsr.org otherwise.\n\r");
	}

	if (cnf->interface_defaults == NULL)
	{
		/* get a default configuration if the user did not specify one */
		cnf->interface_defaults = get_default_if_config();
	}
	else
	{
		olsrd_print_interface_cnf(cnf->interface_defaults, cnf->interface_defaults, false);
		olsrd_sanity_check_interface_cnf(cnf->interface_defaults, cnf, interface_defaults_name);
	}

	/* Interfaces */
	struct olsr_lq_mult *mult, *mult_orig;

	assert(in->cnf);
	assert(in->cnfi);

	io = in->cnf;

	olsrd_print_interface_cnf(in->cnf, in->cnfi, false);

	/*apply defaults*/
	{
		size_t pos;
		struct olsr_lq_mult *mult_temp, *mult_orig_walk;
		uint8_t *cnfptr = (uint8_t *)in->cnf;
		uint8_t *cnfiptr = (uint8_t *)in->cnfi;
		uint8_t *defptr = (uint8_t *)cnf->interface_defaults;

		/*save interface specific lqmults, as they are merged togehter later*/
		mult_orig = io->lq_mult;

		for (pos = 0; pos < sizeof(*in->cnf); pos++)
		{
			if (cnfptr[pos] != cnfiptr[pos])
			{
				cnfptr[pos] = defptr[pos];
				cnfiptr[pos] = 0x00;
			}
			else
				cnfiptr[pos] = 0xFF;
		}

		io->lq_mult = NULL;
		/*copy default lqmults into this interface*/
		for (mult = cnf->interface_defaults->lq_mult; mult; mult = mult->next)
		{
			/*search same lqmult in orig_list*/
			for (mult_orig_walk = mult_orig; mult_orig_walk; mult_orig_walk = mult_orig_walk->next)
			{
				if (ipequal(&mult_orig_walk->addr, &mult->addr))
				{
					break;
				}
			}
			if (mult_orig_walk == NULL)
			{
				mult_temp = malloc(sizeof(struct olsr_lq_mult));
				memcpy(mult_temp, mult, sizeof(struct olsr_lq_mult));
				mult_temp->next = io->lq_mult;
				io->lq_mult = mult_temp;
			}
		}
	}

	if (in->name == NULL || !strlen(in->name))
	{
		fprintf(stderr, "Interface has no name!\n\r");
		return -1;
	}

	if (io == NULL)
	{
		fprintf(stderr, "Interface %s has no configuration!\n\r", in->name);
		return -1;
	}

	/*merge lqmults*/
	if (mult_orig != NULL)
	{
		io->orig_lq_mult_cnt = 1;
		/*search last of interface specific lqmults*/
		mult = mult_orig;
		while (mult->next != NULL)
		{
			mult = mult->next;
		}
		/*append default lqmults ath the end of the interface specific (to ensure they can overwrite them)*/
		mult->next = io->lq_mult;
		io->lq_mult = mult_orig;
	}

	if (olsrd_sanity_check_interface_cnf(io, cnf, in->name))
		return -1;

	return 0;
}

void olsrd_free_cnf(struct olsrd_config *cnf)
{
	struct ip_prefix_list *hd, *h = cnf->hna_entries;
	struct olsr_if *ind, *in = cnf->interfaces;
	struct plugin_entry *ped, *pe = cnf->plugins;
	struct olsr_lq_mult *mult, *next_mult;

	while (h)
	{
		hd = h;
		h = h->next;
		free(hd);
	}

	for (mult = in->cnf->lq_mult; mult != NULL; mult = next_mult)
	{
		next_mult = mult->next;
		free(mult);
	}

	free(in->cnf);
	free(in->cnfi);

	ind = in;

	free(ind);

	while (pe)
	{
		ped = pe;
		pe = pe->next;
		free(ped->name);
		free(ped);
	}

	return;
}

struct olsrd_config *
olsrd_get_default_cnf(void)
{
	struct olsrd_config *c = malloc(sizeof(struct olsrd_config));
	if (c == NULL)
	{
		fprintf(stderr, "Out of memory %s\n\r", __func__);
		return NULL;
	}

	set_default_cnf(c);
	return c;
}

void set_default_hna_entries(struct olsrd_config *cnf)
{
	ipv6_addr_t eth_ipv6_addr;
	Ipv6_Addr_Aton(ETH_NETDEV_REMOTE_IPV6, &eth_ipv6_addr);
	struct ip_prefix_list *tmp = (struct ip_prefix_list *)malloc(sizeof(struct ip_prefix_list));
	memcpy(&(tmp->net.prefix.v6), &eth_ipv6_addr, sizeof(struct in6_addr));
	tmp->net.prefix_len = 80;
	tmp->next = NULL;
	cnf->hna_entries = tmp;
}

void set_default_cnf(struct olsrd_config *cnf)
{
	memset(cnf, 0, sizeof(*cnf));

	// cnf->interfaces = malloc(sizeof(struct olsr_if));
	// memset(cnf->interfaces, 0, sizeof(struct olsr_if));
	cnf->debug_level = DEF_DEBUGLVL;
	cnf->no_fork = false;
	cnf->pidfile = NULL;
	cnf->host_emul = false;
	cnf->ip_version = AF_INET6;
	cnf->ipsize = sizeof(struct in6_addr);
	cnf->maxplen = 128;
	cnf->allow_no_interfaces = DEF_ALLOW_NO_INTS;
	cnf->tos = DEF_TOS;
	cnf->olsrport = DEF_OLSRPORT;
	cnf->rt_proto = DEF_RTPROTO;
	cnf->rt_table = DEF_RT_AUTO;
	cnf->rt_table_default = DEF_RT_AUTO;
	cnf->rt_table_tunnel = DEF_RT_AUTO;
	cnf->rt_table_pri = DEF_RT_AUTO;
	cnf->rt_table_default_pri = DEF_RT_AUTO;
	cnf->rt_table_defaultolsr_pri = DEF_RT_AUTO;
	cnf->rt_table_tunnel_pri = DEF_RT_AUTO;

	cnf->willingness_auto = DEF_WILL_AUTO;
	cnf->willingness = DEF_WILLINGNESS;
	cnf->ipc_connections = DEF_IPC_CONNECTIONS;
	cnf->fib_metric = DEF_FIB_METRIC;
	cnf->fib_metric_default = DEF_FIB_METRIC_DEFAULT;

	cnf->use_hysteresis = DEF_USE_HYST;
	cnf->hysteresis_param.scaling = HYST_SCALING;
	cnf->hysteresis_param.thr_high = HYST_THRESHOLD_HIGH;
	cnf->hysteresis_param.thr_low = HYST_THRESHOLD_LOW;

	cnf->pollrate = DEF_POLLRATE;
	cnf->nic_chgs_pollrate = DEF_NICCHGPOLLRT;

	// 这里的配置关系到本地组tc包的时候对于邻居的选择.
	// 如果配置是2 TC_REDUNDANCY,则本地组包时会选择对称邻居作为tc的对端全网发送
	// 如果配置是7 MPR_COVERAGE,则本地组包时会选择本地节点的mprs邻居节点作为tc的对端全网发送
	cnf->tc_redundancy = TC_REDUNDANCY;
	cnf->mpr_coverage = MPR_COVERAGE;
	cnf->lq_level = 0; // DEF_LQ_LEVEL;
	cnf->lq_fish = DEF_LQ_FISH;
	cnf->lq_aging = DEF_LQ_AGING;
	cnf->lq_algorithm = NULL;
	cnf->lq_nat_thresh = DEF_LQ_NAT_THRESH;
	cnf->clear_screen = DEF_CLEAR_SCREEN;

	cnf->del_gws = false;
	cnf->will_int = 10 * HELLO_INTERVAL;
	cnf->max_jitter = 0.0;
	cnf->exit_value = EXIT_SUCCESS;
	cnf->max_tc_vtime = 0.0;
	cnf->use_niit = DEF_USE_NIIT;
	cnf->niit4to6_if_index = 0;
	cnf->niit6to4_if_index = 0;

	cnf->smart_gw_active = DEF_SMART_GW;
	cnf->smart_gw_always_remove_server_tunnel = DEF_SMART_GW_ALWAYS_REMOVE_SERVER_TUNNEL;
	cnf->smart_gw_use_count = DEF_GW_USE_COUNT;
	cnf->smart_gw_takedown_percentage = DEF_GW_TAKEDOWN_PERCENTAGE;
	cnf->smart_gw_policyrouting_script = NULL;
	cnf->smart_gw_egress_interfaces = NULL;
	cnf->smart_gw_egress_interfaces_count = 0;
	cnf->smart_gw_egress_file = NULL;
	cnf->smart_gw_egress_file_period = DEF_GW_EGRESS_FILE_PERIOD;
	cnf->smart_gw_status_file = NULL;
	cnf->smart_gw_offset_tables = DEF_GW_OFFSET_TABLES;
	cnf->smart_gw_offset_rules = DEF_GW_OFFSET_RULES;
	cnf->smart_gw_allow_nat = DEF_GW_ALLOW_NAT;
	cnf->smart_gw_period = DEF_GW_PERIOD;
	cnf->smart_gw_stablecount = DEF_GW_STABLE_COUNT;
	cnf->smart_gw_thresh = DEF_GW_THRESH;
	cnf->smart_gw_weight_exitlink_up = DEF_GW_WEIGHT_EXITLINK_UP;
	cnf->smart_gw_weight_exitlink_down = DEF_GW_WEIGHT_EXITLINK_DOWN;
	cnf->smart_gw_weight_etx = DEF_GW_WEIGHT_ETX;
	cnf->smart_gw_divider_etx = DEF_GW_DIVIDER_ETX;
	cnf->smart_gw_type = DEF_GW_TYPE;
	cnf->smart_gw_uplink = DEF_UPLINK_SPEED;
	cnf->smart_gw_uplink_nat = DEF_GW_UPLINK_NAT;
	cnf->smart_gw_downlink = DEF_DOWNLINK_SPEED;

	cnf->use_src_ip_routes = DEF_USE_SRCIP_ROUTES;
	cnf->set_ip_forward = true;

	// set_default_hna_entries(cnf);
}

// 获取olsr接口配置选项
struct if_config_options *
get_default_if_config(void)
{
	struct if_config_options *io = malloc(sizeof(*io));

	if (io == NULL)
	{
		fprintf(stderr, "Out of memory %s\n\r", __func__);
		return NULL;
	}

	memset(io, 0, sizeof(*io));

	io->mode = DEF_IF_MODE;

	io->ipv6_multicast = ipv6_def_multicast;

	io->lq_mult = NULL;

	io->weight.fixed = false;
	io->weight.value = 0;

	io->hello_params.emission_interval = HELLO_INTERVAL;
	io->hello_params.validity_time = NEIGHB_HOLD_TIME;
	io->tc_params.emission_interval = TC_INTERVAL;
	io->tc_params.validity_time = TOP_HOLD_TIME;
	io->mid_params.emission_interval = MID_INTERVAL;
	io->mid_params.validity_time = MID_HOLD_TIME;
	io->hna_params.emission_interval = HNA_INTERVAL;
	io->hna_params.validity_time = HNA_HOLD_TIME;
	io->autodetect_chg = true;

	return io;
}

void olsrd_print_cnf(struct olsrd_config *cnf)
{
	struct ip_prefix_list *h = cnf->hna_entries;
	struct olsr_if *in = cnf->interfaces;
	struct plugin_entry *pe = cnf->plugins;
	struct ip_prefix_list *ie = cnf->ipc_nets;

	xil_printf(" *** olsrd configuration ***\n\r");

	xil_printf("Debug Level      : %d\n\r", cnf->debug_level);
	if (cnf->ip_version == AF_INET6)
		xil_printf("IpVersion        : 6\n\r");
	else
		xil_printf("IpVersion        : 4\n\r");
	if (cnf->allow_no_interfaces)
		xil_printf("No interfaces    : ALLOWED\n\r");
	else
		xil_printf("No interfaces    : NOT ALLOWED\n\r");
	xil_printf("TOS              : 0x%02x\n\r", cnf->tos);
	xil_printf("OlsrPort          : %d\n\r", cnf->olsrport);
	xil_printf("RtTable          : %u\n\r", cnf->rt_table);
	xil_printf("RtTableDefault   : %u\n\r", cnf->rt_table_default);
	xil_printf("RtTableTunnel    : %u\n\r", cnf->rt_table_tunnel);
	if (cnf->willingness_auto)
		xil_printf("Willingness      : AUTO\n\r");
	else
		xil_printf("Willingness      : %d\n\r", cnf->willingness);

	xil_printf("IPC connections  : %d\n\r", cnf->ipc_connections);
	while (ie)
	{
		struct ipaddr_str strbuf;
		if (ie->net.prefix_len == olsr_cnf->maxplen)
		{
			xil_printf("\tHost %s\n\r", olsr_ip_to_string(&strbuf, &ie->net.prefix));
		}
		else
		{
			xil_printf("\tNet %s/%d\n\r", olsr_ip_to_string(&strbuf, &ie->net.prefix), ie->net.prefix_len);
		}
		ie = ie->next;
	}

	xil_printf("Pollrate         : %0.2f\n\r", (double)cnf->pollrate);

	xil_printf("NIC ChangPollrate: %0.2f\n\r", (double)cnf->nic_chgs_pollrate);

	xil_printf("TC redundancy    : %d\n\r", cnf->tc_redundancy);

	xil_printf("MPR coverage     : %d\n\r", cnf->mpr_coverage);

	xil_printf("LQ level         : %d\n\r", cnf->lq_level);

	xil_printf("LQ fish eye      : %d\n\r", cnf->lq_fish);

	xil_printf("LQ aging factor  : %f\n\r", (double)cnf->lq_aging);

	xil_printf("LQ algorithm name: %s\n\r", cnf->lq_algorithm ? cnf->lq_algorithm : "default");

	xil_printf("NAT threshold    : %f\n\r", (double)cnf->lq_nat_thresh);

	xil_printf("Clear screen     : %s\n\r", cnf->clear_screen ? "yes" : "no");

	xil_printf("Use niit         : %s\n\r", cnf->use_niit ? "yes" : "no");

	xil_printf("Smart Gateway    : %s\n\r", cnf->smart_gw_active ? "yes" : "no");

	xil_printf("SmGw. Del Srv Tun: %s\n\r", cnf->smart_gw_always_remove_server_tunnel ? "yes" : "no");

	xil_printf("SmGw. Use Count  : %u\n\r", cnf->smart_gw_use_count);

	xil_printf("SmGw. Takedown%%  : %u\n\r", cnf->smart_gw_takedown_percentage);

	xil_printf("SmGw. Pol. Script: %s\n\r", cnf->smart_gw_policyrouting_script);

	xil_printf("SmGw. Egress I/Fs:");
	{
		struct sgw_egress_if *sgwegressif = cnf->smart_gw_egress_interfaces;
		while (sgwegressif)
		{
			xil_printf(" %s", sgwegressif->name);
			sgwegressif = sgwegressif->next;
		}
	}
	xil_printf("\n\r");

	xil_printf("SmGw. Egress File: %s\n\r", !cnf->smart_gw_egress_file ? DEF_GW_EGRESS_FILE : cnf->smart_gw_egress_file);

	xil_printf("SmGw. Egr Fl Per.: %u\n\r", cnf->smart_gw_egress_file_period);

	xil_printf("SmGw. Status File: %s\n\r", cnf->smart_gw_status_file);

	xil_printf("SmGw. Offst Tabls: %u\n\r", cnf->smart_gw_offset_tables);

	xil_printf("SmGw. Offst Rules: %u\n\r", cnf->smart_gw_offset_rules);

	xil_printf("SmGw. Allow NAT  : %s\n\r", cnf->smart_gw_allow_nat ? "yes" : "no");

	xil_printf("SmGw. period     : %d\n\r", cnf->smart_gw_period);

	xil_printf("SmGw. stablecount: %d\n\r", cnf->smart_gw_stablecount);

	xil_printf("SmGw. threshold  : %d%%\n\r", cnf->smart_gw_thresh);

	xil_printf("Smart Gw. Uplink : %s\n\r", GW_UPLINK_TXT[cnf->smart_gw_type]);

	xil_printf("SmGw. Uplink NAT : %s\n\r", cnf->smart_gw_uplink_nat ? "yes" : "no");

	xil_printf("Smart Gw. speed  : %d kbit/s up, %d kbit/s down\n\r",
			   cnf->smart_gw_uplink, cnf->smart_gw_downlink);

	if (olsr_cnf->smart_gw_prefix.prefix_len == 0)
	{
		xil_printf("# Smart Gw. prefix : ::/0\n\r");
	}
	else
	{
		xil_printf("Smart Gw. prefix : %s\n\r", olsr_ip_prefix_to_string(&cnf->smart_gw_prefix));
	}

	/* Interfaces */
	if (in)
	{
		/*print interface default config*/
		xil_printf(" InterfaceDefaults: \n\r");
		olsrd_print_interface_cnf(cnf->interface_defaults, cnf->interface_defaults, true);
		//
		//    while (in)
		//    {
		//      if (cnf->interface_defaults!=in->cnf)
		//      {
		//        xil_printf(" dev: \"%s\"\n\r", in->name);
		//
		//        olsrd_print_interface_cnf(in->cnf, in->cnfi, false);
		//      }
		//      in = in->next;
		//    }
	}

	/* Plugins */
	if (pe)
	{
		xil_printf("Plugins:\n\r");

		while (pe)
		{
			xil_printf("\tName: \"%s\"\n\r", pe->name);
			pe = pe->next;
		}
	}

	/* Hysteresis */
	if (cnf->use_hysteresis)
	{
		xil_printf("Using hysteresis:\n\r");
		xil_printf("\tScaling      : %0.2f\n\r", (double)cnf->hysteresis_param.scaling);
		xil_printf("\tThr high/low : %0.2f/%0.2f\n\r", (double)cnf->hysteresis_param.thr_high, (double)cnf->hysteresis_param.thr_low);
	}
	else
	{
		xil_printf("Not using hysteresis\n\r");
	}

	/* HNA IPv4 and IPv6 */
	if (h)
	{
		xil_printf("HNA%d entries:\n\r", cnf->ip_version == AF_INET ? 4 : 6);
		while (h)
		{
			struct ipaddr_str buf;
			xil_printf("\t%s/", olsr_ip_to_string(&buf, &h->net.prefix));
			if (cnf->ip_version == AF_INET)
			{
				union olsr_ip_addr ip;
				olsr_prefix_to_netmask(&ip, h->net.prefix_len);
				xil_printf("%s\n\r", olsr_ip_to_string(&buf, &ip));
			}
			else
			{
				xil_printf("%d\n\r", h->net.prefix_len);
			}
			h = h->next;
		}
	}
}

static void update_has_gateway_fields(void)
{
	struct ip_prefix_list *h;

	olsr_cnf->has_ipv4_gateway = false;
	olsr_cnf->has_ipv6_gateway = false;

	for (h = olsr_cnf->hna_entries; h != NULL; h = h->next)
	{
		olsr_cnf->has_ipv4_gateway |= ip_prefix_is_v4_inetgw(&h->net) || ip_prefix_is_mappedv4_inetgw(&h->net);
		olsr_cnf->has_ipv6_gateway |= ip_prefix_is_v6_inetgw(&h->net);
	}
}

void ip_prefix_list_add(struct ip_prefix_list **list, const union olsr_ip_addr *net, uint8_t prefix_len)
{
	struct ip_prefix_list *new_entry = malloc(sizeof(*new_entry));

	new_entry->net.prefix = *net;
	new_entry->net.prefix_len = prefix_len;

	/* Queue */
	new_entry->next = *list;
	*list = new_entry;

	/* update gateway flags */
	update_has_gateway_fields();
}

int ip_prefix_list_remove(struct ip_prefix_list **list, const union olsr_ip_addr *net, uint8_t prefix_len)
{
	struct ip_prefix_list *h = *list, *prev = NULL;

	while (h != NULL)
	{
		if (ipequal(net, &h->net.prefix) && h->net.prefix_len == prefix_len)
		{
			/* Dequeue */
			if (prev == NULL)
			{
				*list = h->next;
			}
			else
			{
				prev->next = h->next;
			}
			free(h);

			/* update gateway flags */
			update_has_gateway_fields();
			return 1;
		}
		prev = h;
		h = h->next;
	}
	return 0;
}

struct ip_prefix_list *
ip_prefix_list_find(struct ip_prefix_list *list, const union olsr_ip_addr *net, uint8_t prefix_len)
{
	struct ip_prefix_list *h;
	for (h = list; h != NULL; h = h->next)
	{
		if (prefix_len == h->net.prefix_len && ipequal(net, &h->net.prefix))
		{
			return h;
		}
	}
	return NULL;
}

/*
 * Local Variables:
 * c-basic-offset: 2
 * indent-tabs-mode: nil
 * End:
 */
