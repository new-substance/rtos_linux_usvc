//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-29 16:42:17
 * File Name: elcmd.h
 * Module Name: EL Shell API
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-29
 * ------------------
 * Description:
 * 	eg:
 * 		1. static test_cmdd;
 * 		2. el_cmd_reg;
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ELCMD_H_PROTECT
#define __ELCMD_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "eldef.h"
#include "elhash.h"
#include "eladp.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	// 定义不同参数数量的函数指针类型
	typedef void *(*el_fun_argnum_0)(void);											  // 无参数
	typedef void *(*el_fun_argnum_1)(void *arg1);									  // 1个参数
	typedef void *(*el_fun_argnum_2)(void *arg1, void *arg2);						  // 2个参数
	typedef void *(*el_fun_argnum_3)(void *arg1, void *arg2, void *arg3);			  // 3个参数
	typedef void *(*el_fun_argnum_4)(void *arg1, void *arg2, void *arg3, void *arg4); // 4个参数
	typedef void *(*el_fun_argnum_5)(void *arg1, void *arg2, void *arg3, void *arg4,
									 void *arg5); // 5个参数
	typedef void *(*el_fun_argnum_6)(void *arg1, void *arg2, void *arg3, void *arg4,
									 void *arg5, void *arg6); // 6个参数
	typedef void *(*el_fun_argnum_7)(void *arg1, void *arg2, void *arg3, void *arg4,
									 void *arg5, void *arg6, void *arg7); // 7个参数
	typedef void *(*el_fun_argnum_8)(void *arg1, void *arg2, void *arg3, void *arg4,
									 void *arg5, void *arg6, void *arg7, void *arg8); // 8个参数
	/**
	 * @brief ELShell 参数类型枚举
	 * @param e_elParaType_none 无参数类型,用于占位或无效参数
	 * @param e_elParaType_bool 布尔类型参数(true/false)
	 * @param e_elParaType_size8 8位整数参数(int8_t 或 uint8_t)
	 * @param e_elParaType_size16 16位整数参数(int16_t 或 uint16_t)
	 * @param e_elParaType_size32 32位整数参数(int32_t 或 uint32_t)
	 * @param e_elParaType_float 单精度浮点参数(float)
	 * @param e_elParaType_string 字符串参数(const char *)
	 * @param e_elParaType_cmdix 
	 * @note - 用于定义 shell 命令的参数类型,与 elprintf 格式说明符(如 %8b %f %s)对应.
	 *       - e_elParaType_last 标记枚举边界,确保不超过 255(uint8_t 范围).
	 *       - 短整型(8/16 位)在 va_arg 中提升为 int,需注意类型提取.
	 */
	typedef enum
	{
		e_elParaType_none = 0,
		e_elParaType_bool,
		e_elParaType_size8,
		e_elParaType_size16,
		e_elParaType_size32,
		e_elParaType_float,
		e_elParaType_string,
		//...
		e_elParaType_cmdix = 255
	} el_para_type_t;

	/**
	 * @brief ELShell 命令类型枚举
	 * @param e_elCmdType_none 无类型命令,用于测试或占位
	 * @param e_elCmdType_call 函数调用类型命令,执行指定函数
	 * @param e_elCmdType_assign 参数赋值类型命令,修改变量值
	 * @note - 定义 shell 命令的执行方式,影响 el_cmdd_0p_t 中联合体的使用.
	 *       - e_elCmdType_last 标记枚举边界,确保不超过 255(uint8_t 范围).
	 *       - 扩展时可添加新命令类型(如查询 配置).
	 */
	typedef enum
	{
		e_elCmdType_none = 0,
		e_elCmdType_call,
		e_elCmdType_assign,
		//...
		e_elCmdType_last = 255,
	} el_cmd_type_t;

	typedef enum
	{
		e_elCmdStatus_none = 0,
		e_elCmdStatus_idle,
		e_elCmdStatus_needToExecute,
		e_elCmdStatus_executing,
		//...
		e_elCmdStatus_last = 255,
	} el_cmd_status_t;

	/**
	 * @brief 命令类型生成器
	 * @param f_parNum 命令支持的参数数量,决定生成的结构体类型和数组大小
	 *        有效参数:
	 *        - \b f_parNum:正整数(大于 0),表示命令的参数数量
	 * @return None(定义一个新的结构体类型 el_cmdd_Xp_t,其中 X 为 f_parNum)
	 * @note
	 *       - 生成的结构体用于描述 ELShell 命令的元数据,配合 EL_REG_CMD_CALL 注册命令
	 *       - m_cmdIx 存储命令索引字符串,最大长度为 ELSHELL_CMD_IX_MAXLEN
	 *       - ms_flags 包含命令类型(m_cmdType @el_cmd_type_t,3 位)和状态(m_cmdStatus @el_cmd_status_t,2 位)
	 *       - m_cmdHelp_ptr 指向帮助信息,需与 EL_REG_CMD_CALL 的 f_cmdHelp_ptr 一致
	 *       - m_funArgNumx_ptr 为命令处理函数指针,类型根据 f_parNum 确定
	 *       - m_pNum 参数个数
	 *       - m_pTypeBuf 存储参数类型(如 ES_PF_B8, ES_PF_F),长度为 f_parNum
	 *       - m_pBuf 存储命令私有参数,总长度为 f_parNum * ELSHELL_CMD_PRV_VAR_BUF_PERSIZE
	 *       - 使用 __eladp_align(4) 确保缓冲区四字节对齐,否则float会出现问题
	 *       - 调用者需确保 ELSHELL_CMD_IX_MAXLEN 和 ELSHELL_CMD_PRV_VAR_BUF_PERSIZE 合理
	 */
#define EL_CREAT_COMMAND_TYPE(f_parNum)                               \
	typedef struct                                                    \
	{                                                                 \
		char m_cmdIx[ELSHELL_CMD_IX_MAXLEN];                          \
		el_hash_node_t m_hashNode;                                    \
		struct                                                        \
		{                                                             \
			uint8_t m_cmdType : 3;                                    \
			uint8_t m_cmdStatus : 2;                                  \
		} ms_flags;                                                   \
		uint8_t m_pNum;                                               \
		char *m_cmdHelp_ptr;                                          \
		void *m_funArgNumx_ptr;                                       \
		uint8_t m_pTypeBuf[(f_parNum)];                               \
		uint8_t m_pBuf[(f_parNum) * ELSHELL_CMD_PRV_VAR_BUF_PERSIZE]; \
	} __eladp_align(4) el_cmdd_##f_parNum##p_t

	EL_CREAT_COMMAND_TYPE(0); // 支持0个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(1); // 支持1个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(2); // 支持2个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(3); // 支持3个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(4); // 支持4个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(5); // 支持5个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(6); // 支持6个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(7); // 支持7个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释
	EL_CREAT_COMMAND_TYPE(8); // 支持8个参数的命令描述符结构体 具体参数含义参考 EL_CREAT_COMMAND_TYPE 注释

	typedef el_cmdd_0p_t el_cmdd_0p_t;
	typedef el_cmdd_1p_t el_cmdd_1p_t;
	typedef el_cmdd_2p_t el_cmdd_2p_t;
	typedef el_cmdd_3p_t el_cmdd_3p_t;
	typedef el_cmdd_4p_t el_cmdd_4p_t;
	typedef el_cmdd_5p_t el_cmdd_5p_t;
	typedef el_cmdd_6p_t el_cmdd_6p_t;
	typedef el_cmdd_7p_t el_cmdd_7p_t;
	typedef el_cmdd_8p_t el_cmdd_8p_t;

	/*-------------------------------------------------------*\
			Referential function definition
	\*-------------------------------------------------------*/

	extern el_hash_table_t *g_el_cmd_hashTable_ptr;

	extern el_err_t _el_cmd_init(void);

#define EL_CMD_INST_CREAT(f_varName, f_varPtrName, f_pNum) \
	el_cmdd_##f_pNum##p_t f_varName;                       \
	el_cmdd_##f_pNum##p_t *f_varPtrName;

	extern el_err_t el_cmd_reg(void *f_cmdd_ptr,
							   char *f_cmdIx,
							   el_cmd_type_t f_cmdType,
							   void *f_funOrVar_ptr,
							   char *f_cmdHelp_ptr,
							   uint8_t f_pNum,
							   el_para_type_t f_pType[ELSHELL_CMD_PARAMETER_MAXNUM]);
	extern el_err_t el_cmd_get_para(void *f_cmdBuf_ptr,
									uint32_t f_cmdLen,
									el_cmdd_8p_t **fr_cmdMatched_pp);
	extern el_err_t el_cmd_exe(const void *f_cmdd_ptr, void **fr_exeReturn_pp);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ELCMD_H_PROTECT

/*-------------------------------------------------------*\
					Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/