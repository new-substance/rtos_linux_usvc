//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-29 16:38:18
 * File Name: anosshell.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-29
 * ------------------
 * Description:
 * ANOS & ELShell API
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anosshell.h"
#include "elcmd.h"
#include "elio.h"

// ANOS CMD
#include "cmd_test.h"
#include "anosnet_staticRouting.h"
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

	static el_cmdd_0p_t fg_anos_help_cmd;
	const char fg_anos_help_cmd_help[] = "ANOS Help CMD";

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static void anos_help_cmd_call(void);

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	static void anos_help_cmd_call(void)
	{
		el_hash_node_t *itNode_ptr = ANOS_NULL;
		el_hash_node_t *tmpNode_ptr = ANOS_NULL;
		uint32_t ix = 0;

		LOCAL_PRINTF("*-*-*-*-*-*- ANOS_ELHLP -*-*-*-*-*\n\r");
		el_hash_table_foreach_safe(g_el_cmd_hashTable_ptr, itNode_ptr, tmpNode_ptr)
		{
			el_cmdd_8p_t *cmd = itNode_ptr->m_key_ptr;
			uint8_t pnum = (cmd->m_pTypeBuf == ANOS_NULL) ? 0 : cmd->m_pNum;

			LOCAL_PRINTF("CMD[%u] %s ~ ", ix, cmd->m_cmdIx);
			LOCAL_PRINTF("P:%u ~ ", pnum);
			LOCAL_PRINTF("PT:");
			if (pnum == 0)
			{
				LOCAL_PRINTF("none");
			}
			else
			{
				for (uint8_t i = 0; i < pnum; i++)
				{
					const char *t;
					switch (cmd->m_pTypeBuf[i])
					{
					case e_elParaType_none:
						t = "none";
						break;
					case e_elParaType_bool:
						t = "bool";
						break;
					case e_elParaType_size8:
						t = "sz8";
						break;
					case e_elParaType_size16:
						t = "sz16";
						break;
					case e_elParaType_size32:
						t = "sz32";
						break;
					case e_elParaType_float:
						t = "f";
						break;
					case e_elParaType_string:
						t = "str";
						break;
					default:
						t = "unk";
						break;
					}
					LOCAL_PRINTF("%s%s", t, (i < pnum - 1) ? "," : "");
				}
			}
			LOCAL_PRINTF("\n\r");
			LOCAL_PRINTF("    D:%s\n\r", (cmd->m_cmdHelp_ptr == ANOS_NULL) ? "No desc" : cmd->m_cmdHelp_ptr);
			ix++;
		}
		LOCAL_PRINTF("*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\n\r");

		return;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化 ANOS Shell 命令,包括注册测试命令
	 * @return anos_err_t 初始化结果
	 *         - \b ANOS_EOK: 初始化成功
	 *         - \b ANOS_ERROR: 命令注册失败
	 * @note
	 *       - 需确保 g_el_cmd_hashTable_ptr 已通过 _el_cmd_init 初始化
	 *       - 打印已注册命令的索引进行调试
	 */
	anos_err_t ANOS_Shell_CMD_Init(void)
	{
		el_err_t r_el = e_el_eok;
		anos_err_t r_anos = ANOS_EOK;

		// ANOS Help CMD Init
		r_el |= el_cmd_reg(&fg_anos_help_cmd,
						   "ahelp",
						   e_elCmdType_call,
						   anos_help_cmd_call,
						   fg_anos_help_cmd_help,
						   0,
						   ANOS_NULL);

		// ANOS Test CMD Init
		r_anos |= anos_cmd_test_init();
		// ANOS Resource Monitor CMD Init
		r_anos |= anos_cmd_rm_init();

		// ANOS Static Routing CMD Init
		r_anos |= anos_cmd_staticRouting_init();

		// Assert
		if (r_el != e_el_eok)
		{
			return ANOS_ERROR;
		}
		if (r_anos != ANOS_EOK)
		{
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
