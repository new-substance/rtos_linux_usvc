/*---------------------------*\
			Include
\*---------------------------*/
#include "elshell.h"
#include "elq.h"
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
#define LOCAL_PRINTF elprintf
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/**
	 * @brief 命令流接收缓冲区
	 * @note 此缓冲区依靠中断或轮询接收用户字符命令,两端需要临界区保护
	 */
	static elq_elrecv_t fg_elrecvq;
	static elq_elrecv_t *fg_elrecvq_ptr = &fg_elrecvq;

	/**
	 * @brief EL Shell状态
	 * @param fg_curStatus
	 *        有效参数:
	 *        - \b e_elshellStatus_err
	 *        - \b e_elshellStatus_idle
	 *        - \b e_elshellStatus_getting
	 *        - \b e_elshellStatus_got
	 * @note
	 */
	static el_shell_status_t fg_curStatus = e_elshellStatus_idle;

	/**
	 * @brief 命令是否正在处理
	 * @note 由于每份命令参数缓冲区仅一份,因此同一命令不可重入
	 */
	static anos_bool_t fg_isCmdProcBusy = EL_FALSE;

	/**
	 * @brief 待处理命令队列
	 * @note 已经断言完毕的命令会进入此队列等待处理
	 */
	static elq_elproc_t fg_elCmdWaitProcQ;
	static elq_elproc_t *fg_elCmdWaitProcQ_ptr = &fg_elCmdWaitProcQ;

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 初始化ELShell
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note
	 */
	el_err_t ELShell_Init(void)
	{

		el_err_t r = e_el_eok;
		// 初始化字符接收队列
		eladp_elcrtsec_start();
		elq_init(fg_elrecvq_ptr, ELSHELL_RX_QUEUE_SIZE);
		if (fg_elrecvq_ptr->m_q_errCode != EL_QEOK)
		{
			eladp_elcrtsec_end();
			return e_el_error;
		}

		// 初始化命令待执行队列
		elq_init(fg_elCmdWaitProcQ_ptr, ELSHELL_CMD_WAIT_PROC_QUEUE_SIZE);
		if (fg_elCmdWaitProcQ_ptr->m_q_errCode != EL_QEOK)
		{
			eladp_elcrtsec_end();
			return e_el_error;
		}

		// 初始化接收和执行状态机状态
		fg_curStatus = e_elshellStatus_idle;
		fg_isCmdProcBusy = EL_FALSE;

		// 初始化命令哈希表
		r = _el_cmd_init();
		if (r != e_el_eok)
		{
			eladp_elcrtsec_end();
			return e_el_error;
		}
		eladp_elcrtsec_end();

		return e_el_eok;
	}

	/**
	 * @brief 将接收到的字符流入队 fg_elrecvq_ptr 并处理命令状态机
	 * @param f_c 接收到的单个字符
	 *        有效参数:
	 *        - \b f_c: 任意字符,通常为串口接收的字节,支持 ES_C_SOC ('/') ES_C_EOC ('\r') 等控制字符
	 * @return el_err_t 操作结果
	 *         - \b e_el_eok: 字符入队或处理成功
	 *         - \b e_el_evalid: 命令格式错误(如缺少 ES_C_LBOOC)
	 *         - \b e_el_error: 队列操作失败或命令无效
	 *         - \b e_el_e::命令缓冲区满(上一命令未处理完成)
	 * @note
	 *       - 该函数在中断上下文中执行,应尽量减少处理时间
	 *       - 不建议输出调试信息(仅建议保留错误输出)
	 *       - 依赖 fg_elrecvq_ptr(接收队列)和 fg_elCmdWaitProcQ_ptr(待执行命令队列)
	 *       - 状态机支持以下状态:
	 *         - \b e_elshellStatus_idle: 空闲,等待命令起始字符 ES_C_SOC
	 *         - \b e_elshellStatus_getting: 正在收集命令字符
	 *         - \b e_elshellStatus_got: 命令完整接收,准备处理
	 *         - \b e_elshellStatus_err: 错误状态,需重置
	 *       - 命令格式:`[SOC][CMD][SBP][SOP][PF][SBP][P0]...[SBP][SOP][PF][SBP][Pn][LBOOC][EOC]`,[LBOOC]可能不存在
	 *       - 若上一命令未执行完,同一命令会触发错误(无额外缓冲区)
	 *       - 使用 eladp_elcrtsec_start/end 进行临界区保护,确保线程安全
	 *       - 错误处理后清空接收队列并重置状态为 idle
	 */
	el_err_t ELShell_Recv_Enq(char f_c)
	{
		eladp_elcrtsec_start(recv);

		if (fg_curStatus == e_elshellStatus_err)
		{
			// 出现错误清除相关缓冲区,清除队列错误,重置状态机
			fg_elrecvq_ptr->m_q_errCode = EL_QEOK;
			elq_clean(fg_elrecvq_ptr);
			if (fg_elrecvq_ptr->m_q_errCode != EL_QEOK)
			{
				eladp_elcrtsec_end(recv);
				LOCAL_PRINTF("ERR: EL Recv Q Clr\n\r");
				return e_el_error;
			}
			// 回到idle状态
			fg_curStatus = e_elshellStatus_idle;
			// idle 紧接着就会执行所以不用担心丢数据
		}

		if (fg_curStatus == e_elshellStatus_idle)
		{
			// 这里就算正在执行命令也允许获取下一个命令,相当于有一个命令缓冲区
			if (f_c == ES_C_SOC)
			{
				fg_curStatus = e_elshellStatus_getting;
				// getting 紧接着就会执行所以不用在这里入队
			}
			else
			{
				fg_curStatus = e_elshellStatus_idle;
				eladp_elcrtsec_end(recv);
				// LOCAL_PRINTF("DBG: EL Drop Char\n\r");
				return e_el_eok;
			}
		}

		// ES_C_SOC 和 ES_C_EOC 也读取
		if (fg_curStatus == e_elshellStatus_getting)
		{
			char lastChar = '\0';

			if (f_c == ES_C_EOC)
			{
				lastChar = elq_peek_rear(fg_elrecvq_ptr); // 空队出队为0
				if (ES_C_LBOOC != '\0')
				{
					if (lastChar != ES_C_LBOOC)
					{
						fg_curStatus = e_elshellStatus_err;
						eladp_elcrtsec_end(recv);
						return e_el_evalid;
					}
				}
				elq_enq(fg_elrecvq_ptr, f_c);
				if (fg_elrecvq_ptr->m_q_errCode != EL_QEOK)
				{
					fg_curStatus = e_elshellStatus_err;
					eladp_elcrtsec_end(recv);
					return e_el_error;
				}
				fg_curStatus = e_elshellStatus_got;
			}
			else
			{
				elq_enq(fg_elrecvq_ptr, f_c);
				if (fg_elrecvq_ptr->m_q_errCode != EL_QEOK)
				{
					fg_curStatus = e_elshellStatus_err;
					eladp_elcrtsec_end(recv);
					return e_el_error;
				}
			}
		}

		if (fg_curStatus == e_elshellStatus_got)
		{
			if (fg_isCmdProcBusy == EL_TRUE)
			{
				// 如果上一条命令还未执行完毕又来了一条新的命令(为了剩内存没搞缓冲区)则报错
				fg_curStatus = e_elshellStatus_err;
				eladp_elcrtsec_end(recv);
				return e_el_efull;
			}
			else
			{
				// 定位并校验命令
				char *cmdStartInBuf_ptr = EL_NULL;
				uint32_t cmdLen = 0;
				cmdLen = elbufgets_cmd(fg_elrecvq_ptr->m_elemArr_ptr, fg_elrecvq_ptr->m_cap, &cmdStartInBuf_ptr);
				if (cmdStartInBuf_ptr == EL_NULL)
				{
					fg_curStatus = e_elshellStatus_err;
					eladp_elcrtsec_end(recv);
					LOCAL_PRINTF("ERR: EL CMD Gets\n\r");
					return e_el_error;
				}
				// 解析并将命令送入待执行队列
				el_cmdd_8p_t *tarCmdd_ptr;
				el_cmd_get_para(cmdStartInBuf_ptr, cmdLen, &tarCmdd_ptr);
				if (tarCmdd_ptr == EL_NULL)
				{
					fg_curStatus = e_elshellStatus_err;
					eladp_elcrtsec_end(recv);
					LOCAL_PRINTF("ERR: EL CMD Unknow\n\r");
					return e_el_error;
				}
				tarCmdd_ptr->ms_flags.m_cmdStatus = e_elCmdStatus_needToExecute;
				elq_enq(fg_elCmdWaitProcQ_ptr, tarCmdd_ptr);
				if (fg_elCmdWaitProcQ_ptr->m_q_errCode != EL_QEOK)
				{
					fg_curStatus = e_elshellStatus_err;
					eladp_elcrtsec_end(recv);
					LOCAL_PRINTF("ERR: EL CMD En WaitProcQ\n\r");
					return e_el_error;
				}

				// 状态归位idle
				// LOCAL_PRINTF("DBG: EL CMD Got\n\r");
				elq_clean(fg_elrecvq_ptr);
				if (fg_elrecvq_ptr->m_q_errCode != EL_QEOK)
				{
					eladp_elcrtsec_end(recv);
					LOCAL_PRINTF("ERR: EL Reset\n\r");
					return e_el_error;
				}
				fg_curStatus = e_elshellStatus_idle;
			}
		}

		// 错误状态归位
		if (fg_curStatus != e_elshellStatus_err &&
			fg_curStatus != e_elshellStatus_idle &&
			fg_curStatus != e_elshellStatus_getting &&
			fg_curStatus != e_elshellStatus_got)
		{
			fg_curStatus = e_elshellStatus_err;
		}

		eladp_elcrtsec_end(recv);
		return e_el_eok;
	}

	/**
	 * @brief 执行待执行命令队列中的命令
	 * @param None
	 * @return el_err_t 执行结果
	 *         - \b e_el_eok: 命令执行成功或队列为空
	 *         - \b e_el_error: 命令出队失败或命令执行失败
	 * @note
	 *       - 需要确保 fg_elCmdWaitProcQ_ptr 已初始化完成
	 *       - 本函数可由主函数或主线程任务调用,不建议由时间轮任务调用,以避免中断阻塞
	 *       - 使用临界区保护(eladp_elcrtsec_start/end)确保队列操作的线程安全
	 *       - 依赖 el_cmd_exe 函数执行具体命令,执行结果存储在 cmdRetrun_ptr
	 *       - 每次调用仅处理待执行队列中的一个命令(尽可能防止拥塞)
	 *       - 若队列为空,直接返回成功
	 *       - 嵌入式环境,需确保 fg_elCmdWaitProcQ_ptr 的内存有效性
	 */
	el_err_t ELShell_Dispatch(void)
	{
		el_err_t r = e_el_eok;
		uint32_t qUsedCnt = 0;
		el_cmdd_8p_t *tmpCmdd_ptr = EL_NULL;
		void *cmdRetrun_ptr = NULL;

		eladp_elcrtsec_start(deq);
		qUsedCnt = elq_get_used(fg_elCmdWaitProcQ_ptr);
		if (qUsedCnt == 0)
		{
			eladp_elcrtsec_end(deq);
			return e_el_eok;
		}
		tmpCmdd_ptr = elq_deq(fg_elCmdWaitProcQ_ptr);
		if (tmpCmdd_ptr == EL_NULL)
		{
			eladp_elcrtsec_end(deq);
			return e_el_error;
		}
		eladp_elcrtsec_end(deq);

		r = el_cmd_exe(tmpCmdd_ptr, &cmdRetrun_ptr);
		if (r != e_el_eok)
		{
			return e_el_error;
		}

		return e_el_eok;
	}

#ifdef __cplusplus
}
#endif // Compatible C++
