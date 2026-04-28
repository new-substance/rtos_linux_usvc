/*---------------------------*\
		   Include
\*---------------------------*/
#include "elhash_test.h"
#include "elhash.h"
#include "eldef.h"
#include "elcmd.h"
#include "xil_printf.h"

/*---------------------------*\
		   Define
\*---------------------------*/
#define MAX_NODES 32 // 静态节点池大小
#define TEST_ASSERT(cond, msg)                               \
	do                                                       \
	{                                                        \
		if (!(cond))                                         \
		{                                                    \
			xil_printf("[FAIL] %s: %s\n\r", test_name, msg); \
			test_passed = EL_FALSE;                          \
			return EL_FALSE;                                 \
		}                                                    \
	} while (0)

/*---------------------------*\
		 Static Variables
\*---------------------------*/
static el_hash_node_t nodes[MAX_NODES]; // 静态节点池
static uint32_t node_idx = 0;			// 当前可用节点索引
static el_cmdd_0p_t cmd1 = {.m_cmdIx = "cmd1"};
static el_cmdd_0p_t cmd2 = {.m_cmdIx = "cmd2"};

/*---------------------------*\
		 Static Functions
\*---------------------------*/

/**
 * @brief 获取可用静态节点
 * @return 节点指针(成功),EL_NULL(无可用节点)
 */
static el_hash_node_t *get_free_node(void)
{
	if (node_idx < MAX_NODES)
	{
		el_hash_node_t *node = &nodes[node_idx++];
		node->m_key_ptr = EL_NULL;
		node->m_val_ptr = EL_NULL;
		node->m_hashNodeNext_ptr = EL_NULL;
		return node;
	}
	return EL_NULL;
}

/**
 * @brief 重置节点池
 */
static void reset_node_pool(void)
{
	node_idx = 0;
	for (uint32_t i = 0; i < MAX_NODES; i++)
	{
		nodes[i].m_key_ptr = EL_NULL;
		nodes[i].m_val_ptr = EL_NULL;
		nodes[i].m_hashNodeNext_ptr = EL_NULL;
	}
}

/**
 * @brief 测试 el_hash_table_create
 * @param test_name 测试名称
 * @return EL_TRUE(通过),EL_FALSE(失败)
 */
static el_bool_t test_create(const char *test_name)
{
	el_bool_t test_passed = EL_TRUE;

	// 测试 1: 正常创建,容量 16
	el_hash_table_t *table = el_hash_table_create(16, EL_NULL, EL_NULL);
	TEST_ASSERT(table != EL_NULL, "Failed to create table");
	TEST_ASSERT(table->m_cap == 16, "Incorrect capacity");
	TEST_ASSERT(table->m_buckets_pp != EL_NULL, "Buckets not allocated");
	TEST_ASSERT(table->m_hash_func_ptr != EL_NULL, "Hash function not set");
	TEST_ASSERT(table->m_keycmp_func_ptr != EL_NULL, "Keycmp function not set");
	for (uint32_t i = 0; i < table->m_cap; i++)
	{
		TEST_ASSERT(table->m_buckets_pp[i] == EL_NULL, "Buckets not initialized");
	}
	el_hash_table_destroy(table);

	// 测试 2: 小于最小容量(应调整为 8)
	table = el_hash_table_create(4, EL_NULL, EL_NULL);
	TEST_ASSERT(table != EL_NULL, "Failed to create table with small cap");
	TEST_ASSERT(table->m_cap == 8, "Capacity not adjusted to min");
	el_hash_table_destroy(table);

	xil_printf("[PASS] %s\n\r", test_name);
	return test_passed;
}

/**
 * @brief 测试 el_hash_table_destroy
 * @param test_name 测试名称
 * @return EL_TRUE(通过),EL_FALSE(失败)
 */
static el_bool_t test_destroy(const char *test_name)
{
	el_bool_t test_passed = EL_TRUE;

	// 测试 1: 正常销毁
	el_hash_table_t *table = el_hash_table_create(8, EL_NULL, EL_NULL);
	TEST_ASSERT(table != EL_NULL, "Failed to create table");
	el_err_t ret = el_hash_table_destroy(table);
	TEST_ASSERT(ret == e_el_eok, "Failed to destroy table");

	// 测试 2: 销毁空指针
	ret = el_hash_table_destroy(EL_NULL);
	TEST_ASSERT(ret == e_el_error, "Destroy null table should fail");

	xil_printf("[PASS] %s\n\r", test_name);
	return test_passed;
}

/**
 * @brief 测试 el_hash_table_add
 * @param test_name 测试名称
 * @return EL_TRUE(通过),EL_FALSE(失败)
 */
static el_bool_t test_add(const char *test_name)
{
	el_bool_t test_passed = EL_TRUE;
	reset_node_pool();

	el_hash_table_t *table = el_hash_table_create(8, EL_NULL, EL_NULL);
	TEST_ASSERT(table != EL_NULL, "Failed to create table");

	// 测试 1: 正常添加
	el_hash_node_t *node1 = get_free_node();
	el_err_t ret = el_hash_table_add(table, node1, cmd1.m_cmdIx, &cmd1);
	TEST_ASSERT(ret == e_el_eok, "Failed to add cmd1");
	TEST_ASSERT(node1->m_key_ptr == cmd1.m_cmdIx, "Incorrect key");
	TEST_ASSERT(node1->m_val_ptr == &cmd1, "Incorrect value");

	// 测试 2: 添加重复键
	el_hash_node_t *node2 = get_free_node();
	ret = el_hash_table_add(table, node2, cmd1.m_cmdIx, &cmd1);
	TEST_ASSERT(ret == e_el_error, "Adding duplicate key should fail");

	// 测试 3: 非法输入
	ret = el_hash_table_add(table, EL_NULL, cmd2.m_cmdIx, &cmd2);
	TEST_ASSERT(ret == e_el_error, "Adding with null node should fail");
	ret = el_hash_table_add(EL_NULL, node2, cmd2.m_cmdIx, &cmd2);
	TEST_ASSERT(ret == e_el_error, "Adding to null table should fail");
	ret = el_hash_table_add(table, node2, EL_NULL, &cmd2);
	TEST_ASSERT(ret == e_el_error, "Adding with null key should fail");
	ret = el_hash_table_add(table, node2, cmd2.m_cmdIx, EL_NULL);
	TEST_ASSERT(ret == e_el_error, "Adding with null value should fail");

	el_hash_table_destroy(table);
	xil_printf("[PASS] %s\n\r", test_name);
	return test_passed;
}

/**
 * @brief 测试 el_hash_table_find
 * @param test_name 测试名称
 * @return EL_TRUE(通过),EL_FALSE(失败)
 */
static el_bool_t test_find(const char *test_name)
{
	el_bool_t test_passed = EL_TRUE;
	reset_node_pool();

	el_hash_table_t *table = el_hash_table_create(8, EL_NULL, EL_NULL);
	TEST_ASSERT(table != EL_NULL, "Failed to create table");

	// 添加测试数据
	el_hash_node_t *node1 = get_free_node();
	el_hash_node_t *node2 = get_free_node();
	el_hash_table_add(table, node1, cmd1.m_cmdIx, &cmd1);
	el_hash_table_add(table, node2, cmd2.m_cmdIx, &cmd2);

	// 测试 1: 查找现有键
	void *val = el_hash_table_find(table, cmd1.m_cmdIx);
	TEST_ASSERT(val == &cmd1, "Failed to find cmd1");
	val = el_hash_table_find(table, cmd2.m_cmdIx);
	TEST_ASSERT(val == &cmd2, "Failed to find cmd2");

	// 测试 2: 查找不存在的键
	val = el_hash_table_find(table, "cmd3");
	TEST_ASSERT(val == EL_NULL, "Found non-existent key");

	// 测试 3: 非法输入
	val = el_hash_table_find(EL_NULL, cmd1.m_cmdIx);
	TEST_ASSERT(val == EL_NULL, "Find with null table should fail");
	val = el_hash_table_find(table, EL_NULL);
	TEST_ASSERT(val == EL_NULL, "Find with null key should fail");

	el_hash_table_destroy(table);
	xil_printf("[PASS] %s\n\r", test_name);
	return test_passed;
}

/**
 * @brief 测试 el_hash_table_del
 * @param test_name 测试名称
 * @return EL_TRUE(通过),EL_FALSE(失败)
 */
static el_bool_t test_del(const char *test_name)
{
	el_bool_t test_passed = EL_TRUE;
	reset_node_pool();

	el_hash_table_t *table = el_hash_table_create(8, EL_NULL, EL_NULL);
	TEST_ASSERT(table != EL_NULL, "Failed to create table");

	// 添加测试数据
	el_hash_node_t *node1 = get_free_node();
	el_hash_node_t *node2 = get_free_node();
	el_hash_table_add(table, node1, cmd1.m_cmdIx, &cmd1);
	el_hash_table_add(table, node2, cmd2.m_cmdIx, &cmd2);

	// 测试 1: 删除现有键
	el_err_t ret = el_hash_table_del(table, cmd1.m_cmdIx);
	TEST_ASSERT(ret == e_el_eok, "Failed to delete cmd1");
	void *val = el_hash_table_find(table, cmd1.m_cmdIx);
	TEST_ASSERT(val == EL_NULL, "cmd1 still exists after delete");

	// 测试 2: 删除不存在的键
	ret = el_hash_table_del(table, "cmd3");
	TEST_ASSERT(ret == e_el_error, "Deleting non-existent key should fail");

	// 测试 3: 非法输入
	ret = el_hash_table_del(EL_NULL, cmd2.m_cmdIx);
	TEST_ASSERT(ret == e_el_error, "Delete with null table should fail");
	ret = el_hash_table_del(table, EL_NULL);
	TEST_ASSERT(ret == e_el_error, "Delete with null key should fail");
	ret = el_hash_table_del(table, cmd2.m_cmdIx);
	ret = el_hash_table_del(table, cmd2.m_cmdIx);
	TEST_ASSERT(ret == e_el_error, "Delete with null output ptr should fail");

	el_hash_table_destroy(table);
	xil_printf("[PASS] %s\n\r", test_name);
	return test_passed;
}

/**
 * @brief 测试 el_hash_table_foreach_safe
 * @param test_name 测试名称
 * @return EL_TRUE(通过),EL_FALSE(失败)
 */
static el_bool_t test_foreach_safe(const char *test_name)
{
	el_bool_t test_passed = EL_TRUE;
	reset_node_pool();

	el_hash_table_t *table = el_hash_table_create(8, EL_NULL, EL_NULL);
	TEST_ASSERT(table != EL_NULL, "Failed to create table");

	// 添加测试数据
	el_hash_node_t *node1 = get_free_node();
	el_hash_node_t *node2 = get_free_node();
	el_hash_table_add(table, node1, cmd1.m_cmdIx, &cmd1);
	el_hash_table_add(table, node2, cmd2.m_cmdIx, &cmd2);

	// 测试 1: 遍历并计数
	uint32_t count = 0;
	el_hash_node_t *it, *tmp;
	el_hash_table_foreach_safe(table, it, tmp)
	{
		count++;
	}
	TEST_ASSERT(count == 2, "Incorrect node count in foreach");

	// 测试 2: 遍历并删除
	count = 0;
	el_hash_node_t *deleted;
	el_hash_table_foreach_safe(table, it, tmp)
	{
		el_hash_table_del(table, it->m_key_ptr);
		count++;
	}
	TEST_ASSERT(count == 2, "Incorrect node count in foreach with delete");
	void *val = el_hash_table_find(table, cmd1.m_cmdIx);
	TEST_ASSERT(val == EL_NULL, "cmd1 still exists after foreach delete");
	val = el_hash_table_find(table, cmd2.m_cmdIx);
	TEST_ASSERT(val == EL_NULL, "cmd2 still exists after foreach delete");

	el_hash_table_destroy(table);
	xil_printf("[PASS] %s\n\r", test_name);
	return test_passed;
}

/*---------------------------*\
		 Public Function
\*---------------------------*/

/**
 * @brief 运行所有哈希表测试用例
 * @return EL_TRUE(所有测试通过),EL_FALSE(至少一个测试失败)
 */
el_bool_t el_hash_table_test_all(void)
{
	el_bool_t all_passed = EL_TRUE;

	xil_printf("=== Starting Hash Table Tests ===\n\r");

	all_passed &= test_create("test_create");
	all_passed &= test_destroy("test_destroy");
	all_passed &= test_add("test_add");
	all_passed &= test_find("test_find");
	all_passed &= test_del("test_del");
	all_passed &= test_foreach_safe("test_foreach_safe");

	xil_printf("=== Hash Table Tests %s ===\n\r", all_passed ? "PASSED" : "FAILED");
	return all_passed;
}