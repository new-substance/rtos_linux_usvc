#ifndef ELPRINTF_TEST_H
#define ELPRINTF_TEST_H

#include <stdint.h>
#include <stddef.h>

/* 测试结果类型 */
typedef struct
{
	const char *name;
	int passed;
	const char *message;
} TestResult;

/* 测试入口函数 */
extern void run_elprintf_test(void);
extern void elputc_test(char c);

#endif /* ELPRINTF_TEST_H */
