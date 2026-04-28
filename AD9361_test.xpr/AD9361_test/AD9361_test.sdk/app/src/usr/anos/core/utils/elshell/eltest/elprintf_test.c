#include "elprintf_test.h"
#include "elio.h"
#include "elcrtsec.h"
#include <assert.h>
#include <limits.h>
#include <float.h>
#include <math.h>
#include <string.h>

/* 测试输出缓冲区 */
static char test_output_buffer[1024];
static size_t test_output_index = 0;

/* 测试结果存储 */
#define MAX_TEST_CASES 20
static TestResult test_results[MAX_TEST_CASES];
static size_t test_count = 0;

/* 模拟硬件输出函数 */
void elputc_test(char c)
{
	if (test_output_index < sizeof(test_output_buffer) - 1)
	{
		test_output_buffer[test_output_index++] = c;
		test_output_buffer[test_output_index] = '\0';
	}
}

/* 测试辅助函数 */
static void reset_test(const char *name)
{
	test_output_index = 0;
	test_output_buffer[0] = '\0';
	if (test_count < MAX_TEST_CASES)
	{
		test_results[test_count].name = name;
		test_results[test_count].passed = 1;
		test_results[test_count].message = "OK";
	}
}

static void verify_output(const char *expected, const char *failure_msg)
{
	if (strcmp(test_output_buffer, expected) != 0)
	{
		if (test_count < MAX_TEST_CASES)
		{
			test_results[test_count].passed = 0;
			test_results[test_count].message = failure_msg;
		}
	}
}

static void verify_contains(const char *substr, const char *failure_msg)
{
	if (strstr(test_output_buffer, substr) == NULL)
	{
		if (test_count < MAX_TEST_CASES)
		{
			test_results[test_count].passed = 0;
			test_results[test_count].message = failure_msg;
		}
	}
}

/*===== 测试用例实现 =====*/

static void test_integer_extremes(void)
{
	reset_test("INT32_MIN");
	elprintf("%d", INT32_MIN);
	verify_output("-2147483648", "INT32_MIN not formatted correctly");
	test_count++;

	reset_test("INT32_MAX");
	elprintf("%d", INT32_MAX);
	verify_output("2147483647", "INT32_MAX not formatted correctly");
	test_count++;
}

// static void test_float_special_values(void)
// {
// 	reset_test("NaN");
// 	elprintf("%f", NAN);
// 	verify_contains("nan", "NaN not detected");
// 	test_count++;

// 	reset_test("Inf");
// 	elprintf("%f", INFINITY);
// 	verify_contains("inf", "Inf not detected");
// 	test_count++;
// }

static void test_invalid_formats(void)
{
	reset_test("Lone %");
	elprintf("\%");
	verify_output("%", "Lone % not handled correctly");
	test_count++;

	reset_test("Invalid % ");
	elprintf("% ");
	verify_output("% ", "Space after % not preserved");
	test_count++;

	reset_test("Invalid %q");
	elprintf("%q");
	verify_output("%q", "Invalid specifier not preserved");
	test_count++;
}

static void test_escape_sequences(void)
{
	reset_test("Newline \\n");
	elprintf("\\n");
	verify_output("\n", "Newline not converted");
	test_count++;

	reset_test("Unknown \\x");
	elprintf("\\x");
	verify_output("\\x", "Unknown escape not preserved");
	test_count++;

	reset_test("Lone backslash");
	elprintf("\\");
	verify_output("\\", "Lone backslash not preserved");
	test_count++;
}

static void test_null_inputs(void)
{
	reset_test("NULL format");
	int ret = elprintf(NULL);
	if (ret != 0)
	{
		test_results[test_count].passed = 0;
		test_results[test_count].message = "NULL format should return 0";
	}
	test_count++;

	reset_test("NULL string arg");
	elprintf("%s", NULL);
	verify_output("(null)", "NULL string not handled");
	test_count++;
}

/* 主测试入口 */
static void run_all_elprintf_tests(void)
{
	test_count = 0; // 重置计数器

	test_integer_extremes();
	// test_float_special_values();
	test_invalid_formats();
	test_escape_sequences();
	test_null_inputs();
}

/* 获取测试结果 */
static const TestResult *get_elprintf_test_results(void)
{
	return test_results;
}

static size_t get_elprintf_test_count(void)
{
	return test_count;
}

void run_elprintf_test(void)
{
#if (ELSHELL_TEST_ENABLE == 1)
	eladp_elcrtsec_start();
	run_all_elprintf_tests();
	const TestResult *results = get_elprintf_test_results();
	size_t count = get_elprintf_test_count();
	printf("\n\r=== elprintf Test Results ===\n\r");
	for (size_t i = 0; i < count; i++)
	{
		printf("%s %-15s - %s\n\r",
			   results[i].passed ? "PAS:" : "ERR:",
			   results[i].name,
			   results[i].message);
	}
	eladp_elcrtsec_end();
#endif
}
