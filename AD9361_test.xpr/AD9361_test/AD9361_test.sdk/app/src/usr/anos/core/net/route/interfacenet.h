

#ifndef _OLSR_IFNET
#define _OLSR_IFNET

#include "olsr_cfg.h"
#include "anosnetdev.h"

#define OLSR_HELLO_OUTPUT_PERIOD (1000)          // unit:ms
#define OLSR_TC_OUTPUT_PERIOD (2000)             // unit:ms
#define OLSR_PROCESS_CHANGE_OUTPUT_PERIOD (1000) // unit:ms
extern void check_interfacenet_updates(void *);

// int chk_if_changed(struct olsr_if *);

extern int chk_if_up_siml(struct olsr_if *, int);

extern int test_eth_chk_if_up_siml(struct olsr_if *iface, int debuglvl __attribute__((unused)), anos_netdevd_t *eth_netdev_ptr);

extern int test_80211_chk_if_up_siml(struct olsr_if *, int debuglvl __attribute__((unused)), anos_netdevd_t *);

extern struct interface_olsr *olsr_trans_ifs(anos_pktd_t *f_pbuf_ptr);

#endif /* _OLSR_IFNET */
