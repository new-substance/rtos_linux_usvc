/*
 * @Organization: XDU
 * @Author: zelda
 * @Date: 2024-06-15 11:59:08
 * @LastEditors: Do not edit
 * @LastEditTime: 2024-10-11 15:34:32
 * @FilePath: \Mix_Access\src\core\mac\slot_scheduler\slot_scheduler.c
 * @Tool Versions: VScode
 * @Description: 为节点分配时隙
 */

/*---------------------------*\
			Include
\*---------------------------*/
#include "slot_scheduler.h"
#include "anosibss.h"
#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++
	   /*-------------------------------------------------------*\
							 Static PV
	   \*-------------------------------------------------------*/
	anos_twtim_t *g_slot_ptr = ANOS_NULL;
	NetDev_slot_list_t *gl_slot_table_head;
	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/
	static void Sync_Slots_To_Hardware(uint8_t slot_num);
	/**
	 * @brief 从小到大冒泡排序
	 */
	static void bubble_sort_to_big(NetDev_IP_st *NetDev_IP_set, uint8_t NetDev_num);

	/**
	 * @brief 贪心图着色辅助判断函数,检测所涂的颜色是否有效
	 * @param pre_node 当前节点的序号
	 *        有效参数:
	 *        - \b uint8_t
	 * @param color_kinds 当前尝试的颜色种类（代表时隙编号,从1开始）.
	 *        有效参数:
	 *        - \b uint8_t
	 * @param topology_inf_in 包含网络拓扑信息的结构体指针,其中包含节点信息和已分配的时隙
	 *        有效参数:
	 *        - \b topology_inf*
	 * @param collision_link 冲突矩阵（每一行为一个节点的冲突关系,以位表示是否冲突）
	 *        有效参数:
	 *        - \b uint32_t*
	 * @return 检测结果
	 *        有效参数:
	 *        - \b uint8_t 1 有效
	 *        - \b uint8_t 0 无效
	 */
	static uint8_t Color_Is_Valid(uint8_t pre_node, uint8_t color_kinds, topology_inf *topology_inf_in, uint32_t *collision_link);

	/**
	 * @brief 计算时隙分配的总时隙数,即计算传入的slot 中有多少个位为1
	 * @param slot 时隙分配（掩码的形式）
	 *        有效参数:
	 *        - \b uint32_t
	 */
	static uint8_t Find_Slot_Num(uint32_t slot);

	/**
	 * @brief 根据进行贪心图着色
	 * @param topology_inf_in 拓扑信息
	 *        有效参数:
	 *        - \b topology_inf*
	 * @param collision_link 冲突矩阵
	 *        有效参数:
	 *        - \b uint32_t*
	 */
	static void Color_Allocation(topology_inf *topology_inf_in, uint32_t *collision_link);

	/**
	 * @brief 清除先前的时隙分配结果
	 * @param head 头节点
	 *        有效参数:
	 *        - \b NetDev_slot_list_t*
	 * @return anos_err_t
	 */
	static anos_err_t Slot_list_refresh(NetDev_slot_list_t *head);

	/**
	 * @brief 设备时隙链表尾插
	 * @param NetDev_IP_set 设备信息
	 *        有效参数:
	 *        - \b NetDev_IP_st
	 * @return anos_err_t
	 */
	static anos_err_t Slot_add_tail(NetDev_IP_st *NetDev_IP_set);
	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/
	static void bubble_sort_to_big(NetDev_IP_st *NetDev_IP_set, uint8_t NetDev_num)
	{
		uint8_t i, j;
		NetDev_IP_st temp;
		for (i = 0; i < NetDev_num - 1; i++)
		{
			for (j = 0; j < NetDev_num - 1 - i; j++)
			{
				if (NetDev_IP_set[j].NetDev_ID > NetDev_IP_set[j + 1].NetDev_ID) // 大数右移
				{
					temp = NetDev_IP_set[j];
					NetDev_IP_set[j] = NetDev_IP_set[j + 1];
					NetDev_IP_set[j + 1] = temp;
				}
			}
		}
		for (i = 0; i < NetDev_num; i++)
		{
			NetDev_IP_set[i].NetDev_seriNum = i;
		}
	}

	static uint8_t Color_Is_Valid(uint8_t pre_node, uint8_t color_kinds, topology_inf *topology_inf_in, uint32_t *collision_link)
	{
		uint8_t j;
		for (j = 0; j < topology_inf_in->NetDev_num; j++)
		{
			if (pre_node == j)
				continue;
			// 检测第 j 位是否为1,若为1则说明节点 pre_node 与节点 j 存在冲突关系
			if (1 == ((collision_link[pre_node] >> j) & LOWEST_BIT_MASK))
			{
				// 检测是否分配了同一时隙
				if (((topology_inf_in->NetDev_IP_set[pre_node].slot >> (color_kinds - 1)) & LOWEST_BIT_MASK) == ((topology_inf_in->NetDev_IP_set[j].slot >> (color_kinds - 1)) & LOWEST_BIT_MASK))
				{
					return 0;
				}
			}
		}
		return 1;
	}

	static uint8_t Find_Slot_Num(uint32_t slot)
	{
		uint8_t i;
		uint8_t slot_num = 0;
		for (i = 0; i < 8 * sizeof(slot); i++)
		{
			if (1 == ((slot >> i) & LOWEST_BIT_MASK))
			{
				slot_num++;
			}
		}
		return slot_num;
	}

	static void Color_Allocation(topology_inf *topology_inf_in, uint32_t *collision_link)
	{
		uint8_t color_max = 0; // 总涂色数
		uint8_t i;
		uint32_t color_kinds;		// 颜色种类
		uint8_t collision_flag = 1; // 冲突标志
		while (collision_flag == 1)
		{
			collision_flag = 0;
			for (i = 0; i < topology_inf_in->NetDev_num; i++)
			{
				color_kinds = 0;
				while (Find_Slot_Num(topology_inf_in->NetDev_IP_set[i].slot) < topology_inf_in->NetDev_IP_set[i].available_slot_num)
				{
					color_kinds++;																	  // 取下一种颜色
																									  //					xil_printf("----------------------------------------%d\n\r", color_kinds);
																									  //					if (color_kinds == 20)
																									  //					{
																									  //						xil_printf("----------------------------------------%d\n\r", color_kinds);
																									  //					}
					topology_inf_in->NetDev_IP_set[i].slot |= (LOWEST_BIT_MASK << (color_kinds - 1)); // 涂色
					if (!Color_Is_Valid(i, color_kinds, topology_inf_in, collision_link))
					{
						// 发生冲突,取消涂色
						topology_inf_in->NetDev_IP_set[i].slot &= (~LOWEST_BIT_MASK << (color_kinds - 1));
						collision_flag = 1;
					}
				}
				if (color_max < color_kinds)
				{
					color_max = color_kinds;
				}
			}
		}
		topology_inf_in->slot_num = color_max;
	}

	void Slot_list_init()
	{
		gl_slot_table_head = (NetDev_slot_list_t *)malloc(sizeof(NetDev_slot_list_t));
		anos_list_init(&gl_slot_table_head->slot_node);
	}

	static anos_err_t Slot_list_refresh(NetDev_slot_list_t *head)
	{
		NetDev_slot_list_t *temp_ptr;
		// uint32_t irq_status;
		if (__anos_unlikely(!head))
		{
			return ANOS_ERROR;
		}
		_critical_sec_start();
		if (!anos_list_is_empty(&gl_slot_table_head->slot_node))
		{

			while (!anos_list_is_first_node(&(head->slot_node), (head->slot_node.m_next_ptr)))
			{
				temp_ptr = (NetDev_slot_list_t *)((char *)head->slot_node.m_next_ptr - offsetof(NetDev_slot_list_t, slot_node));
				head->slot_node.m_next_ptr = temp_ptr->slot_node.m_next_ptr;
				free(temp_ptr);
			}
		}
		anos_list_init(&gl_slot_table_head->slot_node);
		_critical_sec_end();
		return ANOS_EOK;
	}

	static anos_err_t Slot_add_tail(NetDev_IP_st *NetDev_IP_set)
	{
		NetDev_slot_list_t *slot_list_node;
		// uint32_t irq_status;
		slot_list_node = (NetDev_slot_list_t *)malloc(sizeof(NetDev_slot_list_t));
		if (!slot_list_node)
		{
			LOCAL_PRINTF("Slot_add_tail: no free space for allocating a slot_list_node.\n\r");
			return ANOS_ENOMEM;
		}
		memset(slot_list_node, 0, sizeof(NetDev_slot_list_t));
		slot_list_node->NetDev_IP_set = *NetDev_IP_set;
		_critical_sec_start();
		anos_list_add_tail(&(gl_slot_table_head->slot_node), &(slot_list_node->slot_node));
		_critical_sec_end();
		return ANOS_EOK;
	}
	/*-------------------------------------------------------*\
				Related referential function body
	\*-------------------------------------------------------*/
	/**
	 * @brief 时隙分配函数
	 * @param topology_inf_in 当前节点的序号
	 *        有效参数:
	 *        - \b topology_inf*
	 * @return anos_err_t
	 */
	anos_err_t slot_scheduler(anos_twtim_t *f_thisTimer_ptr, void *f_usrPara_ptr)
	{
		topology_inf *topology_inf_in;
		uint8_t tc_i = 0;
		anos_err_t err = ANOS_EOK;
		uint8_t NetDev_link_row;
		uint8_t NetDev_link_col;
		uint8_t i, j, k;
		uint32_t *collision_link;
		struct tc_entry *tc;
		anos_ibss_t *ibss_ptr = (anos_ibss_t *)f_usrPara_ptr;

		// olsr_print_tc_table();
		// olsr_print_neighbor_table();

		// _critical_sec_start();
		// anos_bool_t flag = g_routeUpdate_sem;
		// _critical_sec_end();

		_critical_sec_start();
		if ((g_routeUpdate_sem == ANOS_TRUE) && (ibss_ptr->enable_slot == ANOS_TRUE) && (ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr == e_ibssStateAsMbr_noSlot))
		{
			ibss_ptr->enable_slot == ANOS_FALSE;
			olsr_print_tc_table();
			topology_inf_in = (topology_inf *)malloc(sizeof(topology_inf));
			memset(topology_inf_in, 0, sizeof(topology_inf));
			topology_inf_in->NetDev_num_max = DEVICE_NUM_MAX;
			NetDev_slot_list_t *itNetdev_slotd_ptr;
			NetDev_slot_list_t *tmpCNetdev_slotd_ptr;

			OLSR_FOR_ALL_TC_ENTRIES(tc)
			{
				topology_inf_in->NetDev_num++;
			}
			OLSR_FOR_ALL_TC_ENTRIES_END(tc);
			topology_inf_in->NetDev_IP_set = (NetDev_IP_st *)malloc(topology_inf_in->NetDev_num * sizeof(NetDev_IP_st));
			if (topology_inf_in->NetDev_IP_set == NULL)
			{
				LOCAL_PRINTF("slot_scheduler: no free space for allocating a NetDev_IP_set.\n\r");

				g_routeUpdate_sem = ANOS_FALSE;
				_critical_sec_end();
				return ANOS_ENOMEM;
			}
			memset(topology_inf_in->NetDev_IP_set, 0, topology_inf_in->NetDev_num * sizeof(NetDev_IP_st));
			topology_inf_in->NetDev_link = (uint32_t *)malloc(topology_inf_in->NetDev_num_max * sizeof(uint32_t));
			if (topology_inf_in->NetDev_link == NULL)
			{
				g_routeUpdate_sem = ANOS_FALSE;
				_critical_sec_end();
				LOCAL_PRINTF("slot_scheduler: no free space for allocating a NetDev_link.\n\r");
				return ANOS_ENOMEM;
			}
			memset(topology_inf_in->NetDev_link, 0, topology_inf_in->NetDev_num_max * sizeof(uint32_t));
			OLSR_FOR_ALL_TC_ENTRIES(tc)
			{
				topology_inf_in->NetDev_IP_set[tc_i].available_slot_num = 1;
				topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP = tc->addr;
				// topology_inf_in->NetDev_IP_set[tc_i].NetDev_ID = IP_ID_scan_table((uint32_t)tc->addr.v6.u.Word); // 根据IP查找ID
				topology_inf_in->NetDev_IP_set[tc_i].NetDev_ID = IPV6_ID_scan_table(&(tc->addr)); // 根据IP查找ID
				tc_i++;
			}
			OLSR_FOR_ALL_TC_ENTRIES_END(tc);
			// 根据ID排序
			bubble_sort_to_big(topology_inf_in->NetDev_IP_set, topology_inf_in->NetDev_num);

			/***************获得连接矩阵**************/
			OLSR_FOR_ALL_TC_ENTRIES(tc)
			{
				struct tc_edge_entry *tc_edge;
				struct tc_edge_entry *tc_edge_inv;
				struct tc_entry *tc_inv;
				/* 根据当前tc索引获得行数 */
				for (tc_i = 0; tc_i < topology_inf_in->NetDev_num; tc_i++)
				{
					if (olsr_ipv6_addr_is_equal(&topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP, &tc->addr))
					// if(memcmp(topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word,
					// 	tc->addr.v6.u.Word, sizeof(uint16_t) * 8) == 0)
					// if (topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word == tc->addr.v6.u.Word)
					{
						NetDev_link_row = topology_inf_in->NetDev_IP_set[tc_i].NetDev_seriNum;
					}
				}
				OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)
				{
					/* 根据tc的邻居的索引获得列数 */
					tc_edge_inv = tc_edge->edge_inv;
					tc_inv = tc_edge_inv->tc;
					if (tc_inv == NULL)
					{
						LOCAL_PRINTF("ssssssssssssssssssssssssssssssssssssssssssssssssssssssss\n\r");
					}
					for (tc_i = 0; tc_i < topology_inf_in->NetDev_num; tc_i++)
					{
						if (olsr_ipv6_addr_is_equal(&topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP, &tc_inv->addr))
						// if(memcmp(topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word,
						// 	tc_inv->addr.v6.u.Word, sizeof(uint16_t) * 8) == 0)
						// if (topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word == tc_inv->addr.v6.u.Word)
						{
							NetDev_link_col = topology_inf_in->NetDev_IP_set[tc_i].NetDev_seriNum;
						}
					}
					topology_inf_in->NetDev_link[NetDev_link_row] |= (LOWEST_BIT_MASK << NetDev_link_col);
				}
				OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge);
			}
			OLSR_FOR_ALL_TC_ENTRIES_END(tc);

			collision_link = (uint32_t *)malloc(topology_inf_in->NetDev_num_max * sizeof(uint32_t));
			memset(collision_link, 0, topology_inf_in->NetDev_num_max * sizeof(uint32_t));

			for (i = 0; i < topology_inf_in->NetDev_num; i++)
			{
				collision_link[i] = topology_inf_in->NetDev_link[i];
			}

			// 检测两跳关系,即若设备 i 与设备 k 相连,并且 k 与设备 j 相连,则设备 i 和 j 可能冲突（但 i 和 j 不是同一个设备）
			for (i = 0; i < topology_inf_in->NetDev_num; i++)
			{
				for (j = 0; j < topology_inf_in->NetDev_num; j++)
				{
					for (k = 0; k < topology_inf_in->NetDev_num; k++) // 矩阵布尔运算(检测两跳是否可通)
					{
						if ((1 == ((topology_inf_in->NetDev_link[i] >> k) & LOWEST_BIT_MASK)) &&
							(1 == ((topology_inf_in->NetDev_link[k] >> j) & LOWEST_BIT_MASK)))
						{
							if (i != j)
							{
								collision_link[i] |= (LOWEST_BIT_MASK << j);
							}
							break;
						}
					}
				}
			}
			Color_Allocation(topology_inf_in, collision_link);
			free(collision_link);
			collision_link = NULL;

			// Slot_list_init();
			err = Slot_list_refresh(gl_slot_table_head);
			for (tc_i = 0; tc_i < topology_inf_in->NetDev_num; tc_i++)
			{
				err = Slot_add_tail(&topology_inf_in->NetDev_IP_set[tc_i]);
			}

			xil_printf("slot_num = %d\n\r", topology_inf_in->slot_num);

			anos_slot_list_foreach_entry_safe(&(gl_slot_table_head->slot_node), itNetdev_slotd_ptr, tmpCNetdev_slotd_ptr)
			{

				xil_printf("NetDev_IP=0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n\r", itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[0],
						   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[1],
						   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[2],
						   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[3],
						   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[4],
						   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[5],
						   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[6],
						   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[7]);

				xil_printf("NetDev_ID = %d, slot = %X\n\r", itNetdev_slotd_ptr->NetDev_IP_set.NetDev_ID, itNetdev_slotd_ptr->NetDev_IP_set.slot);
			}
			Sync_Slots_To_Hardware(topology_inf_in->slot_num);
			ibss_ptr->m_staRole.mu_ibssState.m_ibssStateAsMbr = e_ibssStateAsMbr_Sloted;

			free(topology_inf_in->NetDev_link);
			free(topology_inf_in->NetDev_IP_set);
			free(topology_inf_in);
			topology_inf_in = NULL;

			g_routeUpdate_sem = ANOS_FALSE;
			_critical_sec_end();
			return err;
		}
		_critical_sec_end();
	}

	anos_err_t test_slot_scheduler(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *f_usrPara_ptr)
	{
		topology_inf *topology_inf_in;
		uint8_t tc_i = 0;
		anos_err_t err = ANOS_EOK;
		uint8_t NetDev_link_row;
		uint8_t NetDev_link_col;
		uint8_t i, j, k;
		uint32_t *collision_link;
		struct tc_entry *tc;

		topology_inf_in = (topology_inf *)malloc(sizeof(topology_inf));
		memset(topology_inf_in, 0, sizeof(topology_inf));
		topology_inf_in->NetDev_num_max = DEVICE_NUM_MAX;
		NetDev_slot_list_t *itNetdev_slotd_ptr;
		NetDev_slot_list_t *tmpCNetdev_slotd_ptr;
		olsr_print_tc_table();
		OLSR_FOR_ALL_TEST_TC_ENTRIES(tc)
		{
			topology_inf_in->NetDev_num++;
		}
		OLSR_FOR_ALL_TEST_TC_ENTRIES_END(tc);
		topology_inf_in->NetDev_IP_set = (NetDev_IP_st *)malloc(topology_inf_in->NetDev_num * sizeof(NetDev_IP_st));
		if (topology_inf_in->NetDev_IP_set == NULL)
		{
			LOCAL_PRINTF("slot_scheduler: no free space for allocating a NetDev_IP_set.\n\r");
			return ANOS_ENOMEM;
		}
		memset(topology_inf_in->NetDev_IP_set, 0, topology_inf_in->NetDev_num * sizeof(NetDev_IP_st));
		topology_inf_in->NetDev_link = (uint32_t *)malloc(topology_inf_in->NetDev_num_max * sizeof(uint32_t));
		if (topology_inf_in->NetDev_link == NULL)
		{
			LOCAL_PRINTF("slot_scheduler: no free space for allocating a NetDev_link.\n\r");
			return ANOS_ENOMEM;
		}
		memset(topology_inf_in->NetDev_link, 0, topology_inf_in->NetDev_num_max * sizeof(uint32_t));
		OLSR_FOR_ALL_TEST_TC_ENTRIES(tc)
		{
			topology_inf_in->NetDev_IP_set[tc_i].available_slot_num = 1;
			topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP = tc->addr;
			// topology_inf_in->NetDev_IP_set[tc_i].NetDev_ID = IP_ID_scan_table((uint32_t)tc->addr.v6.u.Word); // 根据IP查找ID
			topology_inf_in->NetDev_IP_set[tc_i].NetDev_ID = IPV6_ID_scan_table(&(tc->addr)); // 根据IP查找ID
			tc_i++;
		}
		OLSR_FOR_ALL_TEST_TC_ENTRIES_END(tc);
		// 根据ID排序
		bubble_sort_to_big(topology_inf_in->NetDev_IP_set, topology_inf_in->NetDev_num);

		/***************获得连接矩阵**************/
		OLSR_FOR_ALL_TEST_TC_ENTRIES(tc)
		{
			struct tc_edge_entry *tc_edge;
			struct tc_edge_entry *tc_edge_inv;
			struct tc_entry *tc_inv;
			/* 根据当前tc索引获得行数 */
			for (tc_i = 0; tc_i < topology_inf_in->NetDev_num; tc_i++)
			{
				if (olsr_ipv6_addr_is_equal(&topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP, &tc->addr))
				// if(memcmp(topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word,
				// 	tc->addr.v6.u.Word, sizeof(uint16_t) * 8) == 0)
				// if (topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word == tc->addr.v6.u.Word)
				{
					NetDev_link_row = topology_inf_in->NetDev_IP_set[tc_i].NetDev_seriNum;
				}
			}
			OLSR_FOR_ALL_TC_EDGE_ENTRIES(tc, tc_edge)
			{
				/* 根据tc的邻居的索引获得列数 */
				tc_edge_inv = tc_edge->edge_inv;
				tc_inv = tc_edge_inv->tc;
				for (tc_i = 0; tc_i < topology_inf_in->NetDev_num; tc_i++)
				{
					if (olsr_ipv6_addr_is_equal(&topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP, &tc_inv->addr))
					// if(memcmp(topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word,
					// 	tc_inv->addr.v6.u.Word, sizeof(uint16_t) * 8) == 0)
					// if (topology_inf_in->NetDev_IP_set[tc_i].NetDev_IP.v6.u.Word == tc_inv->addr.v6.u.Word)
					{
						NetDev_link_col = topology_inf_in->NetDev_IP_set[tc_i].NetDev_seriNum;
					}
				}
				topology_inf_in->NetDev_link[NetDev_link_row] |= (LOWEST_BIT_MASK << NetDev_link_col);
			}
			OLSR_FOR_ALL_TC_EDGE_ENTRIES_END(tc, tc_edge);
		}
		OLSR_FOR_ALL_TEST_TC_ENTRIES_END(tc);

		collision_link = (uint32_t *)malloc(topology_inf_in->NetDev_num_max * sizeof(uint32_t));
		memset(collision_link, 0, topology_inf_in->NetDev_num_max * sizeof(uint32_t));
		for (i = 0; i < topology_inf_in->NetDev_num; i++)
		{
			collision_link[i] = topology_inf_in->NetDev_link[i];
		}

		// 检测两跳关系,即若设备 i 与设备 k 相连,并且 k 与设备 j 相连,则设备 i 和 j 可能冲突（但 i 和 j 不是同一个设备）
		for (i = 0; i < topology_inf_in->NetDev_num; i++)
		{
			for (j = 0; j < topology_inf_in->NetDev_num; j++)
			{
				for (k = 0; k < topology_inf_in->NetDev_num; k++) // 矩阵布尔运算(检测两跳是否可通)
				{
					if ((1 == ((topology_inf_in->NetDev_link[i] >> k) & LOWEST_BIT_MASK)) &&
						(1 == ((topology_inf_in->NetDev_link[k] >> j) & LOWEST_BIT_MASK)))
					{
						if (i != j)
						{
							collision_link[i] |= (LOWEST_BIT_MASK << j);
						}
						break;
					}
				}
			}
		}
		Color_Allocation(topology_inf_in, collision_link);
		free(collision_link);
		collision_link = NULL;

		// Slot_list_init();
		err = Slot_list_refresh(gl_slot_table_head);
		for (tc_i = 0; tc_i < topology_inf_in->NetDev_num; tc_i++)
		{
			int i = 0;
			if (6 == tc_i)
			{
				i = 2;
			}
			err = Slot_add_tail(&topology_inf_in->NetDev_IP_set[tc_i]);
		}

		printf("slot_num = %d\n", topology_inf_in->slot_num);

		anos_slot_list_foreach_entry_safe(&(gl_slot_table_head->slot_node), itNetdev_slotd_ptr, tmpCNetdev_slotd_ptr)
		{

			printf("NetDev_IP=0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n\r", itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[0],
				   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[1],
				   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[2],
				   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[3],
				   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[4],
				   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[5],
				   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[6],
				   itNetdev_slotd_ptr->NetDev_IP_set.NetDev_IP.v6.u.Word[7]);

			printf("NetDev_ID = %d, slot = %X\n\r", itNetdev_slotd_ptr->NetDev_IP_set.NetDev_ID, itNetdev_slotd_ptr->NetDev_IP_set.slot);
		}
		Sync_Slots_To_Hardware(topology_inf_in->slot_num);
		free(topology_inf_in->NetDev_link);
		free(topology_inf_in->NetDev_IP_set);
		free(topology_inf_in);
		topology_inf_in = NULL;

		return err;
	}

	void Sync_Slots_To_Hardware(uint8_t slot_num)
	{
		uint8_t slot_table_by_id[256];
		NetDev_slot_list_t *itNetdev_ptr, *tmpCNetdev_ptr;
		uint32_t max_slot_used = 0;
		uint8_t current_device_id = 0; // 初始化为0，表示无效或未知
		union olsr_ip_addr default_addr;
		inet_pton(AF_INET6, HYBRID_NET_DEV_DEFAULT_IPV6_ADDR, &default_addr.v6);

		union olsr_ip_addr my_main_ip;

		// 初始化时隙表，将所有时隙都标记为无效/未使用
		memset(slot_table_by_id, ANOS_DEVICE_INVALID_ID, sizeof(slot_table_by_id));

		// 遍历链表，通过IP地址匹配来找到自己的ID
		anos_slot_list_foreach_entry_safe(&(gl_slot_table_head->slot_node), itNetdev_ptr, tmpCNetdev_ptr)
		{
			if (olsr_ipv6_addr_is_equal(&itNetdev_ptr->NetDev_IP_set.NetDev_IP, &default_addr))
			{
				current_device_id = itNetdev_ptr->NetDev_IP_set.NetDev_ID;
				LOCAL_PRINTF("DBG: My own Device ID found: %d\n\r", current_device_id);
				break;
			}
		}

		// 如果遍历完链表还没找到自己的ID，或者获取IP失败，则打印错误并中止操作
		if (current_device_id == 0)
		{
			LOCAL_PRINTF("FATAL ERROR: Could not determine my own device ID. Hardware sync aborted.\n\r");
			return;
		}

		anos_slot_list_foreach_entry_safe(&(gl_slot_table_head->slot_node), itNetdev_ptr, tmpCNetdev_ptr)
		{
			uint8_t device_id = itNetdev_ptr->NetDev_IP_set.NetDev_ID;
			uint32_t slot_mask = itNetdev_ptr->NetDev_IP_set.slot;

			// 解码每个节点的32位时隙位掩码
			for (int slot_index = 0; slot_index < 32; slot_index++)
			{
				// 检查 slot_mask 的第 slot_index 位是否为 1
				if ((slot_mask >> slot_index) & 1)
				{
					// 如果是1，说明该设备拥有这个时隙
					if (slot_index < HASCH_SLOT_MAXNUM)
					{
						slot_table_by_id[slot_index] = device_id;
					}
					else
					{
						LOCAL_PRINTF("Warning: Slot index %d from device ID %d exceeds hardware limit of %d.\n\r",
									 slot_index, device_id, HASCH_SLOT_MAXNUM);
					}
				}
			}
		}

		// // 打印转换后的结果，用于调试
		// LOCAL_PRINTF("--- Syncing Slots to Hardware ---\n\r");
		// LOCAL_PRINTF("My Device ID: %u\n\r", current_device_id);
		// LOCAL_PRINTF("Total slots to configure: %u\n\r", slot_num);
		// for (int i = 0; i < slot_num; i++)
		// {
		// 	if (slot_table_by_id[i] != ANOS_DEVICE_INVALID_ID)
		// 	{
		// 		xil_printf("Slot[%d] = Device_ID %d\n\r", i, slot_table_by_id[i]);
		// 	}
		// }

		// 调用硬件配置函数
		HASCH_Set_Slot_Table_Bit((uint8_t *)slot_table_by_id, current_device_id, ANOS_VSN_DEFAULT);

		uint32_t bitTable_read_test[8];
		HASCH_Get_Slot_Table_Bit(bitTable_read_test);
		// xil_printf("--- Hardware Sync Complete ---\n\r");
	}

	static anos_tw_taskmd_t *fg_slot_tw_taskmd_ptr = ANOS_NULL;

	anos_err_t Slot_Scheduler_Init()
	{
		anos_err_t r;
		Slot_list_init();
		// test_olsr_init_tc();
		// fg_slot_tw_taskmd_ptr = ANOS_Tw_Task_Reg_ItMask("slot_scheduler_task",
		// 												slot_scheduler,
		// 												&g_anos_ibss0,
		// 												(anos_tick_t)anos_absolute_ms_to_tick(2000),
		// 												(anos_tick_t)anos_absolute_ms_to_tick(2000),
		// 												ANOS_NULL,
		// 												ANOS_NULL,
		// 												ANOS_NULL,
		// 												ANOS_NULL);
		// return ANOS_Tw_Task_Add_ItMask(fg_slot_tw_taskmd_ptr);

		g_slot_ptr = anos_twtim_alloc();
		if (g_slot_ptr == ANOS_NULL)
		{
			return ANOS_ERROR;
		}
		r |= anos_twtim_reg(g_slot_ptr,
							anos_time_twtim_set_abs_ms(10000),
							e_twtimCountMode_down,
							e_twtim_ctype_float,
							ANOS_NULL,
							slot_scheduler,
							&g_anos_ibss0);
		r |= anos_twtim_add(g_slot_ptr);
		r |= anos_twtim_it_enable(g_slot_ptr);
		r |= anos_twtim_autoreload_enable(g_slot_ptr);
		r |= anos_twtim_start(g_slot_ptr);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
