// /*---------------------------*\
//             Include
// \*---------------------------*/
#include <string.h>
#include "ipv6.h"

#include "routing_table.h"
#include "scheduler.h"
#include "parser.h"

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
//     /*-------------------------------------------------------*\
//                           Static PV
//     \*-------------------------------------------------------*/
    struct avl_tree routingtree;
//     /*-------------------------------------------------------*\
//                     Static fun declaration
//     \*-------------------------------------------------------*/

//     /*-------------------------------------------------------*\
//                     Static function body
//     \*-------------------------------------------------------*/

//     /*-------------------------------------------------------*\
//                     Extern function body
//     \*-------------------------------------------------------*/
//     void ip_alloc_add_rt_entry(const ipv6_addr_t *dest_addr, uint8_t prefix_len, const ipv6_addr_t *gateway_addr);

//     /**
//      * Initialize the routingtree for ip network
//      */
    void ipv6_init_routing_table()
    {
        /* the routing tree */
        avl_init(&routingtree, &avl_comp_ipv6_prefix);
    }

//     /**
//      * add a entry to the route table.
//      */
//     void anos_ip_add_route()
//     {
//         ipv6_addr_t dest_addr, gate_addr;
//         ipv6_addr_t dest_eth_addr, gate_eth_addr;
//         uint8_t prefixlen;

//         Ipv6_Addr_Aton(IEEE80211_NETDEV_DEST_IPV6, &dest_addr);
//         Ipv6_Addr_Aton(IEEE80211_NETDEV_GATEWAY_IPV6, &gate_addr);
//         prefixlen = 60;

//         // Ipv6_Addr_Aton(ETH_IPV6, &dest_eth_addr);
//         // Ipv6_Addr_Aton(ETH_REMOTE_IPV6, &gate_eth_addr);

//         //  ip_alloc_add_rt_entry(&dest_eth_addr, 128, &gate_eth_addr);
//         ip_alloc_add_rt_entry(&dest_addr, prefixlen, &gate_addr);
//     }

//     /**
//      * Alloc and key a new rt_entry.
//      */
//     void ip_alloc_add_rt_entry(const ipv6_addr_t *dest_addr, uint8_t prefix_len, const ipv6_addr_t *gateway_addr)
//     {
//         union olsr_ip_addr ipv6_mask, dest_ip, gate_ip;

//         struct olsr_ip_prefix *prefix = (struct olsr_ip_prefix *)malloc(sizeof(struct olsr_ip_prefix));

//         struct rt_entry *rt = (struct rt_entry *)malloc(sizeof(struct rt_entry));
//         if (!rt)
//         {
//             return NULL;
//         }

//         memset(rt, 0, sizeof(*rt));
//         memcpy(&dest_ip.v6.u, dest_addr, sizeof(ipv6_addr_t));
//         memcpy(&gate_ip.v6.u, gateway_addr, sizeof(ipv6_addr_t));

//         prefix->prefix = dest_ip;
//         prefix->prefix_len = prefix_len;
//         /* Mark this entry as fresh (see process_routes.c:512) */
//         rt->rt_nexthop.iif_index = -1;
//         rt->rt_nexthop.gateway = gate_ip;
//         rt->rt_ip_create = true;

//         /* set key and backpointer prior to tree insertion */
//         prefix_to_netmask(ipv6_mask.v6.u.Byte, 16, prefix_len);
//         for (int32_t i = 0; i < 8; i++)
//         {
//             prefix->prefix.v6.u.Word[i] = (dest_ip.v6.u.Word[i]) & (ipv6_mask.v6.u.Word[i]);
//         }

//         rt->rt_dst = *prefix;

//         rt->rt_tree_node.key = &rt->rt_dst;
//         avl_insert(&routingtree, &rt->rt_tree_node, AVL_DUP_NO);

//         /* init the originator subtree */
//         // avl_init(&rt->rt_path_tree, &avl_comp_ipv6);
//     }

//     /**
//      * Delete a rt_entry.
//      */
//     void ipv6_delete_rt_entry(ipv6_addr_t *dest_addr, ipv6_addr_t *gateway_addr)
//     {
//         union olsr_ip_addr dest_ip, gate_ip;
//         struct rt_entry *rt;

//         memcpy(&dest_ip.v6.u, dest_addr, sizeof(ipv6_addr_t));
//         memcpy(&gate_ip.v6.u, gateway_addr, sizeof(ipv6_addr_t));

//         OLSR_FOR_ALL_RT_ENTRIES(rt)
//         {
//             struct rt_path *rtp;
//             struct avl_node *rtp_tree_node;

//             if (!memcmp(&rt->rt_dst.prefix, &dest_ip, sizeof(ipv6_addr_t)))
//             {
//                 /* oops, all routes are gone - flush the route head */
//                 avl_delete(&routingtree, &rt->rt_tree_node);
//             }
//         }
//         OLSR_FOR_ALL_RT_ENTRIES_END(rt)

//         return;
//     }

//     // /**
//     //  * Look up a maxplen entry (= /32 or /128) in the routing table.
//     //  *
//     //  * @param dst the address of the entry
//     //  *
//     //  * @return a pointer to a rt_entry struct
//     //  * representing the route entry.
//     //  */
//     // struct rt_entry *
//     // ipv6_lookup_routing_table(const union olsr_ip_addr *dst)
//     // {
//     //   struct avl_node *rt_tree_node;
//     //   struct olsr_ip_prefix prefix;

//     //   prefix.prefix = *dst;
//     //   prefix.prefix_len = olsr_cnf->maxplen;

//     //   rt_tree_node = avl_find(&routingtree, &prefix);

//     //   return rt_tree_node ? rt_tree2rt(rt_tree_node) : NULL;
//     // }
#ifdef __cplusplus
}
#endif // Compatible C++
