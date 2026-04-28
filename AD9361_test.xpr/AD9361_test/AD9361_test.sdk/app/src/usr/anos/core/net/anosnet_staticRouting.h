#ifndef __ANOSNET_STATICROUTING_H_PROTECT
#define __ANOSNET_STATICROUTING_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
// #include ".h"
#include "routing_table.h"
#include "ipv6.h"
#include "ipv4.h"
#include "anosdef.h"
#include "elcmd.h"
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
                        Define
\*-------------------------------------------------------*/

//* list ctr for staticRoutingMd
#define anos_staticRoutingMd_list_entry(f_newNode_ptr) anos_list_entry((f_newNode_ptr), rt_staticRoutingMd_t, m_rt_staticRoutingNode)
#define anos_staticRoutingMd_list_foreach_entry_safe(l_head_ptr, c_iterator_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_head_ptr), rt_staticRoutingMd_t, m_rt_staticRoutingNode, (c_iterator_ptr), (tmpC_ptr))
#define anos_staticRoutingMd_list_foreach_entry(l_head_ptr, c_iterator_ptr) anos_list_foreach_entry((l_head_ptr), rt_staticRoutingMd_t, m_rt_staticRoutingNode, (c_iterator_ptr))
#define anos_staticRoutingMd_list_add_tail(f_l_head_ptr, f_newNode_ptr) anos_list_add_tail((f_l_head_ptr), (f_newNode_ptr))
#define anos_staticRoutingMd_list_del_all(f_l_head_ptr) anos_list_clear((f_l_head_ptr))
#define anos_staticRoutingMd_list_del(f_l_head_ptr, f_delNode_ptr) anos_list_del((f_l_head_ptr), (f_delNode_ptr))
#define anos_staticRoutingMd_list_is_empty(f_l_head_ptr) anos_list_is_empty((f_l_head_ptr))
    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/
    typedef struct
    {
        anos_list_node_t m_rt_staticRoutingNode;
        ipv6_addr_t m_nextHopAddress; // 下一跳地址
        ipv6_addr_t m_addedAddr;      // 添加的静态路由地址
        uint8_t m_prefix_len;         // 前缀长度
        // struct olsr_ip_prefix prefix;  //根据prefix来找rt_ptr
        // struct rt_entry *rt_ptr;
    } rt_staticRoutingMd_t;
    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/
    void anosnet_staticRouting_init(void);
    anos_err_t anos_cmd_staticRouting_init(void);
    ipv6_addr_t *anosnet_lookup_staticRouting_table(union olsr_ip_addr *dst);
#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif ___H_PROTECT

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