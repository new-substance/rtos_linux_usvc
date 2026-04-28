#ifndef ELHASH_TEST_H
#define ELHASH_TEST_H

#include "elhash.h"
#include "eldef.h"

/**
 * @brief 运行所有哈希表测试用例
 * @return EL_TRUE(所有测试通过),EL_FALSE(至少一个测试失败)
 */
el_bool_t el_hash_table_test_all(void);

#endif /* ELHASH_TEST_H */