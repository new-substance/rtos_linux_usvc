//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-04 17:07:11
 * File Name: cmd_test.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-04
 * ------------------
 * Description:
 *       - 定义并注册测试命令,包括单参数(test_1p)和8参数(test_8p)命令
 *       - 单参数命令支持size32类型,打印参数及全局变量状态
 *       - 8参数命令支持bool/size8/size16/size32/float/string类型,打印所有参数值
 *       - 包含赋值命令(test_as_u32/u16/u8/f/b),验证参数赋值功能
 *       - 使用el_cmd_reg注册命令,依赖g_el_cmd_hashTable_ptr
 *       - 输出通过LOCAL_PRINTF,需XBSP_PSUart_Init初始化UART
 *       - 适配Zynq-7000 Cortex-A9,确保m_pBuf四字节对齐
 *       - 支持C++兼容,调试日志由DEBUG_LOCAL_LOG_OUTPUT控制
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "cmd_test.h"
#include "elcmd.h"
#include "elio.h"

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

	static el_cmdd_1p_t fg_cmd1p_test;
	static el_para_type_t fg_cmd1p_pType[] = {e_elParaType_size32, 0, 0, 0, 0, 0, 0, 0};
	const char fg_cmd1p_test_help[] = "This is a 1 para call cmd";

	static el_cmdd_1p_t fg_cmdAssign_u32_test;
	static el_para_type_t fg_cmdAssign_u32_pType[] = {e_elParaType_size32, 0, 0, 0, 0, 0, 0, 0};
	const char fg_cmdAssign_u32_test_help[] = "This is an Assign u32 para call cmd";
	static el_cmdd_1p_t fg_cmdAssign_u16_test;
	static el_para_type_t fg_cmdAssign_u16_pType[] = {e_elParaType_size16, 0, 0, 0, 0, 0, 0, 0};
	const char fg_cmdAssign_u16_test_help[] = "This is an Assign u16 para call cmd";
	static el_cmdd_1p_t fg_cmdAssign_u8_test;
	static el_para_type_t fg_cmdAssign_u8_pType[] = {e_elParaType_size8, 0, 0, 0, 0, 0, 0, 0};
	const char fg_cmdAssign_u8_test_help[] = "This is an Assign u8 para call cmd";
	static el_cmdd_1p_t fg_cmdAssign_f_test;
	static el_para_type_t fg_cmdAssign_f_pType[] = {e_elParaType_float, 0, 0, 0, 0, 0, 0, 0};
	const char fg_cmdAssign_f_test_help[] = "This is an Assign f para call cmd";
	static el_cmdd_1p_t fg_cmdAssign_b_test;
	static el_para_type_t fg_cmdAssign_b_pType[] = {e_elParaType_bool, 0, 0, 0, 0, 0, 0, 0};
	const char fg_cmdAssign_b_test_help[] = "This is an Assign b para call cmd";

	// 定义 8 参数测试命令的描述符
	static el_cmdd_8p_t fg_cmd8p_test;
	// 定义 8 参数命令的参数类型数组
	static el_para_type_t fg_cmd8p_pType[] = {
		e_elParaType_bool,	 // 参数 1: 布尔值
		e_elParaType_size8,	 // 参数 2: 8 位整数
		e_elParaType_size16, // 参数 3: 16 位整数
		e_elParaType_size32, // 参数 4: 32 位整数 1
		e_elParaType_size32, // 参数 5: 32 位整数 2
		e_elParaType_float,	 // 参数 6: 单精度浮点
		e_elParaType_string, // 参数 7: 字符串 1
		e_elParaType_string	 // 参数 8: 字符串 2
	};
	// 定义 8 参数命令的帮助字符串
	const char fg_cmd8p_test_help[] = "This is an 8-parameter test command";

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	// 函数测试
	static void cmd1p_test_call(void *f_ptr);
	static void cmd8p_test_call(void *f_ptr);

	// 赋值测试
	static uint32_t cmd_assign_test_u32;
	static uint16_t cmd_assign_test_u16;
	static uint8_t cmd_assign_test_u8;
	static float cmd_assign_test_f = 0.0f;
	static el_bool_t cmd_assign_test_b;

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	static void cmd1p_test_call(void *f_ptr)
	{
		LOCAL_PRINTF("CMD 1P Test! Param = [%d]\n\r", *((uint32_t *)f_ptr));

		LOCAL_PRINTF("cmd_assign_test_u32 = [%d]\n\r", cmd_assign_test_u32);
		LOCAL_PRINTF("cmd_assign_test_u16 = [%d]\n\r", cmd_assign_test_u16);
		LOCAL_PRINTF("cmd_assign_test_u8 = [%d]\n\r", cmd_assign_test_u8);
		elprintf("cmd_assign_test_f = [%f]\n\r", cmd_assign_test_f);
		LOCAL_PRINTF("cmd_assign_test_b = [%d]\n\r", cmd_assign_test_b);
	}

	/**
	 * @brief 处理 8 参数测试命令,打印所有参数值
	 * @param f_ptr 指向参数缓冲区的指针,包含 8 个参数的值
	 * @return None
	 * @note
	 *       - 参数按序存储在 f_ptr 指向的 m_pBuf 中,每个参数占 ELSHELL_CMD_STRING_MAXLEN 字节
	 *       - 使用 LOCAL_PRINTF 打印参数值,需确保与 elprintf 格式说明符一致
	 *       - 嵌入式环境,需注意指针解引用安全
	 */
	static void cmd8p_test_call(void *f_ptr)
	{
		uint8_t *param_buf = (uint8_t *)f_ptr;

		// 提取并打印参数
		int32_t bool_val = *(int32_t *)(param_buf + 0 * ELSHELL_CMD_STRING_MAXLEN);		// 布尔值
		int8_t size8_val = *(int8_t *)(param_buf + 1 * ELSHELL_CMD_STRING_MAXLEN);		// 8 位整数
		int16_t size16_val = *(int16_t *)(param_buf + 2 * ELSHELL_CMD_STRING_MAXLEN);	// 16 位整数
		int32_t size32_1_val = *(int32_t *)(param_buf + 3 * ELSHELL_CMD_STRING_MAXLEN); // 32 位整数 1
		int32_t size32_2_val = *(int32_t *)(param_buf + 4 * ELSHELL_CMD_STRING_MAXLEN); // 32 位整数 2
		float float_val = *(float *)(param_buf + 5 * ELSHELL_CMD_STRING_MAXLEN);		// 浮点数
		char *string1_val = (char *)(param_buf + 6 * ELSHELL_CMD_STRING_MAXLEN);		// 字符串 1
		char *string2_val = (char *)(param_buf + 7 * ELSHELL_CMD_STRING_MAXLEN);		// 字符串 2

		LOCAL_PRINTF("CMD 8P Test! Parameters:\n\r");
		LOCAL_PRINTF("  Bool: %d\n\r", bool_val);
		LOCAL_PRINTF("  Size8: %d\n\r", size8_val);
		LOCAL_PRINTF("  Size16: %d\n\r", size16_val);
		LOCAL_PRINTF("  Size32 1: %d\n\r", size32_1_val);
		LOCAL_PRINTF("  Size32 2: %lld\n\r", size32_2_val);
		elprintf("  Float: %f\n\r", float_val);
		LOCAL_PRINTF("  String 1: %s\n\r", string1_val);
		LOCAL_PRINTF("  String 2: %s\n\r", string2_val);
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	anos_err_t anos_cmd_test_init(void)
	{
		el_err_t r_el = e_el_eok;

		//* 测试指令

		r_el |= el_cmd_reg(&fg_cmd1p_test,
						   "test_1p",
						   e_elCmdType_call,
						   cmd1p_test_call,
						   fg_cmd1p_test_help,
						   1,
						   fg_cmd1p_pType);

		//* 注册 8 参数测试命令
		// l2 /test_8p -b 1 -d8 127 -d16 32767 -d32 123456 -d32 1000000 -f 3.14 -s hello -s 0x12345678 \r
		r_el |= el_cmd_reg(&fg_cmd8p_test,
						   "test_8p",
						   e_elCmdType_call,
						   cmd8p_test_call,
						   fg_cmd8p_test_help,
						   8,
						   fg_cmd8p_pType);

		//*-----------------------------------------------------------

		r_el |= el_cmd_reg(&fg_cmdAssign_u32_test,
						   "test_as_u32",
						   e_elCmdType_assign,
						   &cmd_assign_test_u32,
						   fg_cmdAssign_u32_test_help,
						   1,
						   fg_cmdAssign_u32_pType);
		r_el |= el_cmd_reg(&fg_cmdAssign_u16_test,
						   "test_as_u16",
						   e_elCmdType_assign,
						   &cmd_assign_test_u16,
						   fg_cmdAssign_u16_test_help,
						   1,
						   fg_cmdAssign_u16_pType);
		r_el |= el_cmd_reg(&fg_cmdAssign_u8_test,
						   "test_as_u8",
						   e_elCmdType_assign,
						   &cmd_assign_test_u8,
						   fg_cmdAssign_u8_test_help,
						   1,
						   fg_cmdAssign_u8_pType);
		r_el |= el_cmd_reg(&fg_cmdAssign_f_test,
						   "test_as_f",
						   e_elCmdType_assign,
						   &cmd_assign_test_f,
						   fg_cmdAssign_f_test_help,
						   1,
						   fg_cmdAssign_f_pType);
		r_el |= el_cmd_reg(&fg_cmdAssign_b_test,
						   "test_as_b",
						   e_elCmdType_assign,
						   &cmd_assign_test_b,
						   fg_cmdAssign_b_test_help,
						   1,
						   fg_cmdAssign_b_pType);
		if (r_el != e_el_eok)
		{
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++