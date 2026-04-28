/**
 * @brief el_cmd_get_para API 的测试套件
 * @note
 *       - 测试覆盖有效和无效的命令格式 参数类型及边界情况
 *       - 具有自检测功能,记录通过和失败计数
 *       - 依赖 eldef.h elhash_table.h 和 elcmd.h 提供类型和宏定义
 *       - 嵌入式环境,无标准库
 *       - main 函数调用单一接口 el_cmd_get_para_testall() 完成所有测试
 */

#include "eldef.h"
#include "elhash.h"
#include "elcmd.h"
#include "elstr.h"

// 模拟哈希表和命令描述符
static el_cmdd_8p_t test_cmd_desc;
static el_cmdd_8p_t *test_cmd_desc_ptr = &test_cmd_desc;
static el_hash_table_t *test_cmd_ht_ptr;
static el_cmdd_8p_t test_tmpCmd;
static el_cmdd_8p_t *test_tmpCmd_ptr = &test_tmpCmd;

// 测试计数器
static uint32_t test_passed = 0;
static uint32_t test_failed = 0;

// 初始化命令描述符
static void init_cmd_desc(uint8_t param_count, el_para_type_t *types)
{
	for (uint32_t i = 0; i < ELSHELL_CMD_PARAMETER_MAXNUM; i++)
	{
		test_cmd_desc.m_pTypeBuf[i] = (i < param_count) ? types[i] : e_elParaType_none;
		for (uint32_t j = 0; j < ELSHELL_CMD_STRING_MAXLEN; j++)
		{
			test_cmd_desc.m_pBuf[i * ELSHELL_CMD_STRING_MAXLEN + j] = 0;
		}
	}
	test_cmd_desc.ms_flags.m_cmdStatus = e_elCmdStatus_idle;
	test_cmd_desc.m_pNum = param_count;
	elstrncpy(test_cmd_desc.m_cmdIx, "test", ELSHELL_CMD_IX_MAXLEN);
	el_hash_table_add(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode), test_cmd_desc.m_cmdIx, test_cmd_desc_ptr);
}

// 检查缓冲区值
static uint8_t check_buf_value(uint8_t param_idx, void *expected, el_para_type_t type)
{
	uint8_t *buf = test_cmd_desc.m_pBuf + param_idx * ELSHELL_CMD_STRING_MAXLEN;
	switch (type)
	{
	case e_elParaType_bool:
		return *(el_bool_t *)buf == *(el_bool_t *)expected;
	case e_elParaType_size8:
		return *(int8_t *)buf == *(int8_t *)expected;
	case e_elParaType_size16:
		return *(int16_t *)buf == *(int16_t *)expected;
	case e_elParaType_size32:
		return *(int32_t *)buf == *(int32_t *)expected;
	case e_elParaType_float:
	{
		float diff = *(float *)buf - *(float *)expected;
		if (diff < 0)
		{
			diff = -diff;
		}
		return diff < 1e-6f;
	}
	case e_elParaType_string:
		return elstrcmp((uint8_t *)buf, (uint8_t *)expected) == 0;
	default:
		return 0;
	}
}

// 测试用例
void el_cmd_get_para_testall(void)
{
	_el_cmd_init();
	test_cmd_ht_ptr = g_el_cmd_hashTable_ptr;
	// 测试用例 1: 无效输入(空指针)
	{
		el_err_t ret = el_cmd_get_para(EL_NULL, 10, &test_tmpCmd_ptr);
		if (ret == e_el_evalid)
			test_passed++;
		else
			test_failed++;
	}

	// 测试用例 2: 无效输入(长度不足)
	{
		uint8_t cmd[] = "/";
		el_err_t ret = el_cmd_get_para(cmd, 1, &test_tmpCmd_ptr);
		if (ret == e_el_evalid)
			test_passed++;
		else
			test_failed++;
	}

	// 测试用例 3: 无效起始符
	{
		uint8_t cmd[] = "test \r";
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd), &test_tmpCmd_ptr);
		if (ret == e_el_evalid)
			test_passed++;
		else
			test_failed++;
	}

	// 测试用例 4: 无效结束符
	{

#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test \n";
#else
		uint8_t cmd[] = "/test \n";
#endif
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd), &test_tmpCmd_ptr);
		if (ret == e_el_evalid)
			test_passed++;
		else
			test_failed++;
	}

	// 测试用例 5: 无效命令索引
	{

#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/unknown -b 1 \r";
#else
		uint8_t cmd[] = "/unknown -b 1 \n\r";
#endif

		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd), &test_tmpCmd_ptr);
		if (ret == e_el_evalid)
			test_passed++;
		else
			test_failed++;
	}

	// 测试用例 6: 无参数命令
	{
		init_cmd_desc(0, NULL);

#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test\r";
#else
		uint8_t cmd[] = "/test\n\r";
#endif

		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok)
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 7: 布尔参数
	{
		el_para_type_t types[] = {e_elParaType_bool};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -b 1 \r";
#else
		uint8_t cmd[] = "/test -b 1 \n\r";
#endif
		int32_t expected = 1;
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok && check_buf_value(0, &expected, e_elParaType_bool))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 8: 无效布尔值
	{
		el_para_type_t types[] = {e_elParaType_bool};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -b 2 \r";
#else
		uint8_t cmd[] = "/test -b 2 \n\r";
#endif
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_error)
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 9: 8位整数(二进制)
	{
		el_para_type_t types[] = {e_elParaType_size8};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -b8 00101100 \r";
#else
		uint8_t cmd[] = "/test -b8 00101100 \n\r";
#endif
		int8_t expected = 44;
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok && check_buf_value(0, &expected, e_elParaType_size8))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 10: 8位整数超出范围
	{
		el_para_type_t types[] = {e_elParaType_size8};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -d8 256 \r";
#else
		uint8_t cmd[] = "/test -d8 256 \n\r";
#endif
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_error)
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 11: 16位整数(十六进制)
	{
		el_para_type_t types[] = {e_elParaType_size16};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -x16 FFFF \r";
#else
		uint8_t cmd[] = "/test -x16 FFFF \n\r";
#endif
		int16_t expected = -1;
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok && check_buf_value(0, &expected, e_elParaType_size16))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 12: 32位整数(十进制)
	{
		el_para_type_t types[] = {e_elParaType_size32};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -d32 123456 \r";
#else
		uint8_t cmd[] = "/test -d32 123456 \n\r";
#endif
		int32_t expected = 123456;
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok && check_buf_value(0, &expected, e_elParaType_size32))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 13: 32位整数错误(二进制)
	{
		el_para_type_t types[] = {e_elParaType_size32};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -b32 00010010001101000101011001111000 \r";
#else
		uint8_t cmd[] = "/test -b32 00010010001101000101011001111000 \n\r";
#endif
		int64_t expected = 0x12345678;
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok && check_buf_value(0, &expected, e_elParaType_size32))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 14: 浮点数
	{
		el_para_type_t types[] = {e_elParaType_float};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -f 3.14 \r";
#else
		uint8_t cmd[] = "/test -f 3.14 \n\r";
#endif
		float expected_float = 0.0;
		expected_float = 3.14f;
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok && check_buf_value(0, &expected_float, e_elParaType_float))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 15: 字符串
	{
		el_para_type_t types[] = {e_elParaType_string};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -s hello \r";
#else
		uint8_t cmd[] = "/test -s hello \n\r";
#endif
		uint8_t expected[] = "hello";
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok && check_buf_value(0, expected, e_elParaType_string))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 16: 多参数混合
	{
		el_para_type_t types[] = {e_elParaType_bool, e_elParaType_size8, e_elParaType_string};
		init_cmd_desc(3, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -b 1 -b8 00101100 -s 12345 \r";
#else
		uint8_t cmd[] = "/test -b 1 -b8 00101100 -s 12345 \n\r";
#endif
		int32_t bool_val = 1;
		int8_t size8_val = 44;
		uint8_t str_val[] = "12345";
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_eok &&
			check_buf_value(0, &bool_val, e_elParaType_bool) &&
			check_buf_value(1, &size8_val, e_elParaType_size8) &&
			check_buf_value(2, str_val, e_elParaType_string))
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 17: 参数数量不匹配
	{
		el_para_type_t types[] = {e_elParaType_bool, e_elParaType_size8};
		init_cmd_desc(2, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -b 1 \r";
#else
		uint8_t cmd[] = "/test -b 1 \n\r";
#endif
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_evalid)
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 18: 无效参数类型标志
	{
		el_para_type_t types[] = {e_elParaType_bool};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -f 1 \r";
#else
		uint8_t cmd[] = "/test -f 1 \n\r";
#endif
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_error)
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 19: 字符串超长
	{
		el_para_type_t types[] = {e_elParaType_string};
		init_cmd_desc(1, types);
		uint8_t cmd[ELSHELL_CMD_STRING_MAXLEN + 20] = "/test -s ";
		for (uint32_t i = 9; i < ELSHELL_CMD_STRING_MAXLEN + 11; i++)
			cmd[i] = 'a';

#if (ES_C_LBOOC == '\0')
		cmd[ELSHELL_CMD_STRING_MAXLEN + 11] = '\r';
		el_err_t ret = el_cmd_get_para(cmd, ELSHELL_CMD_STRING_MAXLEN + 12, &test_tmpCmd_ptr);
#else
		cmd[ELSHELL_CMD_STRING_MAXLEN + 11] = '\n';
		cmd[ELSHELL_CMD_STRING_MAXLEN + 12] = '\r';
		el_err_t ret = el_cmd_get_para(cmd, ELSHELL_CMD_STRING_MAXLEN + 13, &test_tmpCmd_ptr);
#endif

		if (ret == e_el_eok)
		{
			uint8_t expected[ELSHELL_CMD_STRING_MAXLEN] = {0};
			for (uint32_t i = 0; i < ELSHELL_CMD_STRING_MAXLEN - 1; i++)
				expected[i] = 'a';
			if (check_buf_value(0, expected, e_elParaType_string))
				test_passed++;
			else
				test_failed++;
		}
		else
		{
			test_failed++;
		}

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 测试用例 20: 无效参数格式
	{
		el_para_type_t types[] = {e_elParaType_size8};
		init_cmd_desc(1, types);
#if (ES_C_LBOOC == '\0')
		uint8_t cmd[] = "/test -b8 invalid \r";
#else
		uint8_t cmd[] = "/test -b8 invalid \n\r";
#endif
		el_err_t ret = el_cmd_get_para(cmd, sizeof(cmd) - 1, &test_tmpCmd_ptr);
		if (ret == e_el_error)
			test_passed++;
		else
			test_failed++;

		el_hash_table_del(test_cmd_ht_ptr, &(test_cmd_desc.m_hashNode));
	}

	// 打印测试结果
	elprintf("el cmd get para finish, pass %d,failed %d\n\r", test_passed, test_failed);
}
