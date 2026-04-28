//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-02-27 13:07:31
 * File Name: anoshash_test.c
 * Module Name: hash test
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-02-27
 * ------------------
 * Description:
 * 哈希表测试
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "anoshash_test.h"
#include "anoshash.h"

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
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	// 测试函数声明

	static void test_hash_table_create_destroy();
	static void test_hash_table_add();
	static void test_hash_table_del();
	static void test_hash_table_find();
	static void test_hash_table_edge_cases();

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	// 测试创建和销毁
	static void test_hash_table_create_destroy()
	{
		LOCAL_PRINTF("=== Test: Hash Table Create and Destroy ===\n\r");

		// 测试正常创建
		anos_hash_table_t *ht = anos_hash_table_create(10, ANOS_NULL, ANOS_NULL, ANOS_NULL, ANOS_NULL);
		if (ht != ANOS_NULL)
		{
			LOCAL_PRINTF("PASS: Hash table created successfully.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Hash table creation failed.\n\r");
			return;
		}

		// 测试销毁
		anos_err_t ret = anos_hash_table_destroy(ht);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("PASS: Hash table destroyed successfully.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Hash table destruction failed.\n\r");
		}

		// 测试空指针销毁
		ret = anos_hash_table_destroy(ANOS_NULL);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("PASS: Destroying ANOS_NULL hash table returns error.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Destroying ANOS_NULL hash table should return error.\n\r");
		}
	}

	// 测试添加键值对
	static void test_hash_table_add()
	{
		LOCAL_PRINTF("\n\r=== Test: Hash Table Add ===\n\r");

		anos_hash_table_t *ht = anos_hash_table_create(4, ANOS_NULL, ANOS_NULL, ANOS_NULL, ANOS_NULL);
		if (ht == ANOS_NULL)
		{
			LOCAL_PRINTF("FAIL: Hash table creation failed.\n\r");
			return;
		}

		// 添加键值对
		uint32_t key1 = 1, val1 = 100;
		uint32_t key2 = 2, val2 = 200;
		anos_err_t ret;

		ret = anos_hash_table_add(ht, &key1, &val1);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("PASS: Added key1=1, val1=100 successfully.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Failed to add key1=1.\n\r");
		}

		ret = anos_hash_table_add(ht, &key2, &val2);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("PASS: Added key2=2, val2=200 successfully.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Failed to add key2=2.\n\r");
		}

		// 测试重复键
		uint32_t new_val1 = 150;
		ret = anos_hash_table_add(ht, &key1, &new_val1);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("PASS: Updated key1=1 with new value 150.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Failed to update key1=1.\n\r");
		}

		// 销毁哈希表
		anos_hash_table_destroy(ht);
	}

	// 测试删除键值对
	static void test_hash_table_del()
	{
		LOCAL_PRINTF("\n\r=== Test: Hash Table Delete ===\n\r");

		anos_hash_table_t *ht = anos_hash_table_create(4, ANOS_NULL, ANOS_NULL, ANOS_NULL, ANOS_NULL);
		if (ht == ANOS_NULL)
		{
			LOCAL_PRINTF("FAIL: Hash table creation failed.\n\r");
			return;
		}

		// 添加键值对
		uint32_t key1 = 1, val1 = 100;
		uint32_t key2 = 2, val2 = 200;
		anos_hash_table_add(ht, &key1, &val1);
		anos_hash_table_add(ht, &key2, &val2);

		// 删除存在的键
		anos_err_t ret = anos_hash_table_del(ht, &key1);
		if (ret == ANOS_EOK)
		{
			LOCAL_PRINTF("PASS: Deleted key1=1 successfully.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Failed to delete key1=1.\n\r");
		}

		// 删除不存在的键
		uint32_t key3 = 3;
		ret = anos_hash_table_del(ht, &key3);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("PASS: Deleting non-existent key3=3 returns error.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Deleting non-existent key3=3 should return error.\n\r");
		}

		// 销毁哈希表
		anos_hash_table_destroy(ht);
	}

	// 测试查找键值对
	static void test_hash_table_find()
	{
		LOCAL_PRINTF("\n\r=== Test: Hash Table Find ===\n\r");

		anos_hash_table_t *ht = anos_hash_table_create(4, ANOS_NULL, ANOS_NULL, ANOS_NULL, ANOS_NULL);
		if (ht == ANOS_NULL)
		{
			LOCAL_PRINTF("FAIL: Hash table creation failed.\n\r");
			return;
		}

		// 添加键值对
		uint32_t key1 = 1, val1 = 100;
		uint32_t key2 = 2, val2 = 200;
		anos_hash_table_add(ht, &key1, &val1);
		anos_hash_table_add(ht, &key2, &val2);

		// 查找存在的键
		void *val = anos_hash_table_find(ht, &key1);
		if (val == &val1)
		{
			LOCAL_PRINTF("PASS: Found key1=1, value=%u.\n\r", *(uint32_t *)val);
		}
		else
		{
			LOCAL_PRINTF("FAIL: Failed to find key1=1 or incorrect value.\n\r");
		}

		// 查找不存在的键
		uint32_t key3 = 3;
		val = anos_hash_table_find(ht, &key3);
		if (val == ANOS_NULL)
		{
			LOCAL_PRINTF("PASS: Finding non-existent key3=3 returns ANOS_NULL.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Finding non-existent key3=3 should return ANOS_NULL.\n\r");
		}

		// 销毁哈希表
		anos_hash_table_destroy(ht);
	}

	// 测试边缘情况
	static void test_hash_table_edge_cases()
	{
		LOCAL_PRINTF("\n\r=== Test: Hash Table Edge Cases ===\n\r");

		// 测试容量为 0
		anos_hash_table_t *ht = anos_hash_table_create(0, ANOS_NULL, ANOS_NULL, ANOS_NULL, ANOS_NULL);
		if (ht != ANOS_NULL)
		{
			LOCAL_PRINTF("PASS: Created hash table with capacity 0 (likely adjusted to power of 2).\n\r");
			anos_hash_table_destroy(ht);
		}
		else
		{
			LOCAL_PRINTF("FAIL: Failed to create hash table with capacity 0.\n\r");
		}

		// 测试空指针操作
		ht = anos_hash_table_create(4, ANOS_NULL, ANOS_NULL, ANOS_NULL, ANOS_NULL);
		if (ht == ANOS_NULL)
		{
			LOCAL_PRINTF("FAIL: Hash table creation failed.\n\r");
			return;
		}

		anos_err_t ret = anos_hash_table_add(ht, ANOS_NULL, &ht);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("PASS: Adding with ANOS_NULL key returns error.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Adding with ANOS_NULL key should return error.\n\r");
		}

		ret = anos_hash_table_add(ht, &ht, ANOS_NULL);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("PASS: Adding with ANOS_NULL value returns error.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Adding with ANOS_NULL value should return error.\n\r");
		}

		ret = anos_hash_table_add(ANOS_NULL, &ht, &ht);
		if (ret == ANOS_ERROR)
		{
			LOCAL_PRINTF("PASS: Adding to ANOS_NULL hash table returns error.\n\r");
		}
		else
		{
			LOCAL_PRINTF("FAIL: Adding to ANOS_NULL hash table should return error.\n\r");
		}

		// 销毁哈希表
		anos_hash_table_destroy(ht);
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	// 主函数

	int ANSO_Hash_Test(void)
	{
		LOCAL_PRINTF("Starting anoshash.c test suite...\n\r");

		test_hash_table_create_destroy();
		test_hash_table_add();
		test_hash_table_del();
		test_hash_table_find();
		test_hash_table_edge_cases();

		LOCAL_PRINTF("INF: All hash tests completed.\n\r");
		return 0;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
