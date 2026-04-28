//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-03 16:26:00
 * File Name: anossmm_test.h
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-03
 * ------------------
 * Description:
 * ANOS SMM 测试
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anossmm_test.h"
#include "anossmm.h"

// 测试计数器
static unsigned int tests_passed = 0;
static unsigned int tests_failed = 0;

// 简易断言宏
#define ANOS_SMM_ASSERT(condition)                                \
	do                                                            \
	{                                                             \
		if (!(condition))                                         \
		{                                                         \
			printf("Test failed at %s:%d\n", __FILE__, __LINE__); \
			tests_failed++;                                       \
		}                                                         \
		else                                                      \
		{                                                         \
			tests_passed++;                                       \
		}                                                         \
	} while (0)

// 基本功能测试
void test_malloc_free(void);
void test_calloc_initialization(void);
void test_realloc_simulation(void);
// 错误处理测试
void test_null_free(void);
void test_double_free(void);
void test_use_after_free(void);
void test_uninitialized_use(void);
// 哨兵和毒化测试
void test_sentinel_corruption(void);
void test_poison_after_free(void);
// 边界条件测试
void test_zero_allocation(void);
void test_large_allocation(void);
// 统计信息测试
void test_allocation_stats(void);
// malloc 测试
void test_malloc(void);

// 测试用例容器
static void run_all_tests(void)
{
	// 基本功能测试
	test_malloc_free();
	test_calloc_initialization();
	test_realloc_simulation();

	// 错误处理测试
	test_null_free();
	test_double_free();
	test_use_after_free();
	test_uninitialized_use();

	// 哨兵和毒化测试
	test_sentinel_corruption();
	test_poison_after_free();

	// 边界条件测试
	test_zero_allocation();
	test_large_allocation();

	// 统计信息测试
	test_allocation_stats();

	// malloc 测试
	test_malloc();
}

/*------------------------- 基本功能测试 -------------------------*/
void test_malloc_free(void)
{
	const size_t test_size = 256;
	uint8_t *ptr = anos_calloc(1, test_size);
	ANOS_SMM_ASSERT(anos_smm_get_size(ptr) == test_size);

	// 验证指针有效性
	ANOS_SMM_ASSERT(ptr != NULL);
	ANOS_SMM_ASSERT(anos_smm_validate(ptr) == e_smm_ok);

	// 写测试
	memset(ptr, 0xAA, test_size);
	ANOS_SMM_ASSERT(anos_smm_validate(ptr) == e_smm_ok);

	anos_free(ptr);

	// 验证双重释放检测
	anos_smm_err_t err = anos_smm_validate(ptr);
	ANOS_SMM_ASSERT(err == e_smm_stateErr);
}

void test_calloc_initialization(void)
{
	const size_t test_size = 100;
	uint8_t *ptr = anos_calloc(1, test_size);

	ANOS_SMM_ASSERT(ptr != NULL);
	ANOS_SMM_ASSERT(anos_smm_validate(ptr) == e_smm_ok);

	// 验证初始化清零
	for (size_t i = 0; i < test_size; i++)
	{
		ANOS_SMM_ASSERT(ptr[i] == 0);
	}

	anos_free(ptr);
}

void test_realloc_simulation(void)
{
	// 模拟realloc行为
	const size_t old_size = 100;
	const size_t new_size = 200;

	uint8_t *old_ptr = anos_calloc(1, old_size);
	memset(old_ptr, 0x55, old_size);

	uint8_t *new_ptr = anos_calloc(1, new_size);
	ANOS_SMM_ASSERT(new_ptr != NULL);

	// 复制数据
	memcpy(new_ptr, old_ptr, old_size);
	anos_free(old_ptr);

	// 验证数据完整性
	for (size_t i = 0; i < old_size; i++)
	{
		ANOS_SMM_ASSERT(new_ptr[i] == 0x55);
	}

	anos_free(new_ptr);
}

/*------------------------- 错误处理测试 -------------------------*/
void test_null_free(void)
{
	anos_free(NULL);	// 应该不崩溃
	ANOS_SMM_ASSERT(1); // 仅测试是否能正常处理
}

void test_double_free(void)
{
	uint8_t *ptr = anos_calloc(1, 64);
	anos_free(ptr);

	// 第二次释放应触发错误
	anos_smm_err_t err = anos_smm_validate(ptr);
	ANOS_SMM_ASSERT(err == e_smm_stateErr);
}

void test_use_after_free(void)
{
	uint8_t *ptr = anos_calloc(1, 64);
	anos_free(ptr);

	// 尝试使用已释放内存
	ptr[0] = 0xFF;
	anos_smm_err_t err = anos_smm_validate(ptr);
	ANOS_SMM_ASSERT(err == e_smm_stateErr);
}

void test_uninitialized_use(void)
{
	// 直接访问未初始化的内存头
	anos_smm_hdr_t *hdr = (anos_smm_hdr_t *)malloc(sizeof(anos_smm_hdr_t));
	hdr->m_state = ANOS_SMM_MEM_STATE_UNINIT;

	void *fake_ptr = (void *)(hdr + 1);
	anos_smm_err_t err = anos_smm_validate(fake_ptr);
	ANOS_SMM_ASSERT(err == e_smm_stateErr);

	free(hdr);
}

/*------------------------- 哨兵和毒化测试 -------------------------*/
void test_sentinel_corruption(void)
{
#if ANOS_SMM_ENABLE_SENTINEL
	uint8_t *ptr = anos_calloc(1, 64);

	// 故意破坏头部哨兵
	anos_smm_hdr_t *hdr = (anos_smm_hdr_t *)(ptr - sizeof(anos_smm_hdr_t));
	hdr->m_headSent1 = 0xDEADBEEE; // 错误值

	anos_smm_err_t err = anos_smm_validate(ptr);
	ANOS_SMM_ASSERT(err == e_smm_sentHead);

	// 恢复以避免后续问题
	hdr->m_headSent1 = ANOS_SMM_SENT_VALUE1;
	anos_free(ptr);
#endif
}

void test_poison_after_free(void)
{
#if ANOS_SMM_ENABLE_POISON
	uint8_t *ptr = anos_calloc(1, 32);
	anos_free(ptr);

	// 检查毒化值
	uint8_t *raw_ptr = (uint8_t *)ptr - sizeof(anos_smm_hdr_t);
	for (size_t i = 0; i < sizeof(anos_smm_hdr_t) + 32 + sizeof(anos_smm_ftr_t); i++)
	{
		ANOS_SMM_ASSERT(raw_ptr[i] == ANOS_SMM_POISON_FREE);
	}
#endif
}

/*------------------------- 边界条件测试 -------------------------*/
void test_zero_allocation(void)
{
	uint8_t *ptr = anos_calloc(1, 0);
	ANOS_SMM_ASSERT(ptr == NULL);
}

void test_large_allocation(void)
{
	const size_t large_size = 1024 * 1024 * 16; // 16MB
	uint8_t *ptr = anos_calloc(1, large_size);

	ANOS_SMM_ASSERT(ptr != NULL);
	ANOS_SMM_ASSERT(anos_smm_get_size(ptr) >= large_size);

	// 写入测试
	memset(ptr, 0xCC, large_size);
	ANOS_SMM_ASSERT(anos_smm_validate(ptr) == e_smm_ok);

	anos_free(ptr);
}

/*------------------------- 统计信息测试 -------------------------*/
void test_allocation_stats(void)
{
	const unsigned int num_allocs = 10;
	void *ptrs[num_allocs];

	// 初始统计
	uint32_t initial_blocks = fg_allocBlockNum;

	// 批量分配
	for (int i = 0; i < num_allocs; i++)
	{
		ptrs[i] = anos_calloc(1, 128);
		ANOS_SMM_ASSERT(ptrs[i] != NULL);
	}
	ANOS_SMM_ASSERT(fg_allocBlockNum == initial_blocks + num_allocs);

	// 批量释放
	for (int i = 0; i < num_allocs; i++)
	{
		anos_free(ptrs[i]);
	}
	ANOS_SMM_ASSERT(fg_allocBlockNum == initial_blocks);
}

/*------------------------- 测试malloc -------------------------*/
void test_malloc(void)
{
	uint8_t *ptr = anos_malloc(100);
	anos_smm_set_used(ptr);
	anos_free(ptr);
	ANOS_SMM_ASSERT(anos_smm_validate(ptr) == e_smm_stateErr);
}

/*------------------------- 测试主程序 -------------------------*/
anos_err_t ANOS_SMM_Test(void)
{
	run_all_tests();

	printf("\nTest Results:\n");
	printf("Passed: %u\n", tests_passed);
	printf("Failed: %u\n", tests_failed);

	return tests_passed ? ANOS_EOK : ANOS_ERROR;
}
