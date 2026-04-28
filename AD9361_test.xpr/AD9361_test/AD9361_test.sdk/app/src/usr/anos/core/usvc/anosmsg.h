//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-10 16:41:48
 * File Name: anosmsg.h
 * Module Name: ANOS 集中式轻量化消息队列
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-10
 * ------------------
 * Description:
 * 支持3级组播(Multicast)和广播
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSMSG_H_PROTECT
#define __ANOSMSG_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"
#include "anosmsg.h"
#include "anostime.h"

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
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/*-------------------------------------------------------*\
							Define
	\*-------------------------------------------------------*/

	/**
	 * @brief 消息(服务)组ID掩码
	 */

#define ANOS_MSG_GID0_MASK (0xf)
#define ANOS_MSG_GID1_MASK (0xfff)
#define ANOS_MSG_GID2_MASK (0xffff)

/**
 * @brief 消息帧最大长度
 * @note 限制 @ anos_msg_frame_t.m_msgLen
 */
#define ANOS_MSG_MAXLEN (ANOS_SVCMSG_PER_SIZE - sizeof(anos_msg_frame_t))

	/**
	 * @brief 获取32位GID,考虑大小端优化
	 * @param f_gid0 对应 m_groupMask0_4b (0~15)
	 * @param f_gid1 对应 m_groupMask1_12b (0~4095)
	 * @param f_gid2 对应 m_groupMask2_16b (0~65535)
	 * @return uint32_t r_gid
	 * @note 输出GID以大端字节序(网络字节序)为标准,确保跨平台一致性
	 */
	ANOS_INLINE uint32_t anos_msg_gid_to_32b(uint32_t f_gid0, uint32_t f_gid1, uint32_t f_gid2)
	{
		// 掩码保护,确保输入不超出位宽
		f_gid0 &= ANOS_MSG_GID0_MASK; // 4 位
		f_gid1 &= ANOS_MSG_GID1_MASK; // 12 位
		f_gid2 &= ANOS_MSG_GID2_MASK; // 16 位
		// 组合GID,以大端字节序为准
		uint32_t r_gid = 0;
		r_gid = (f_gid0 << 28) | (f_gid1 << 16) | f_gid2;
		// 若当前平台是小端,转换为大端(网络字节序)
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
		r_gid = ((r_gid >> 24) & 0xFF) | ((r_gid >> 8) & 0xFF00) |
				((r_gid << 8) & 0xFF0000) | ((r_gid << 24) & 0xFF000000);
#endif
		return r_gid;
	}

#define ANOS_MSG_MULTICAST_SVCID (0xffff)	// 多播服务ID
#define ANOS_MSG_BROADCAST_GID (0xffffffff) // 广播组ID

/**
 * @brief 消息处理任务名
 */
#define ANOS_MSG_TASK_NAME "msg#_msg_proc"

	/**
	 * @brief 消息帧状态
	 * @param anos_msg_status_t 帧状态指示消息的处理状态
	 *	- \b e_msgStatus_none    	: 无状态
	 *	- \b e_msgStatus_free   	: 空闲
	 *	- \b e_msgStatus_using 		: 使用中
	 *	- \b e_msgStatus_pending 	: 待处理
	 *	- \b e_msgStatus_finish  	: 处理完成
	 * @note @ anos_msg_frame_t.m_msgStatus
	 */
	typedef enum
	{
		e_msgStatus_none = 0, // 无状态
		e_msgStatus_free,	  // 空闲
		e_msgStatus_using,	  // 使用中
		e_msgStatus_pending,  // 待处理
		e_msgStatus_finish,	  // 处理完成
	} anos_msg_status_t;

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief 消息控制描述符信息
	 * @param m_msgErrNum 消息错误数
	 * @note
	 */
	typedef struct
	{
		uint64_t m_msgErrNum;
		uint64_t m_msgSendNum;
		uint64_t m_msgRecvNum;
		// ...
	} anos_msg_ctrld_info_t;

	/**
	 * @brief 消息处理函数类型
	 * @details 定义消息处理函数的函数指针类型,用于处理接收到的消息帧.
	 *          该函数由微服务实例(anos_usvcd_t)提供,用于自定义消息处理逻辑.
	 *
	 * @param f_usrPara 用户参数指针,指向消息处理函数所需的上下文数据
	 *                  - \b 非 NULL: 有效的用户参数
	 *                  - \b NULL: 无用户参数
	 *
	 * @return anos_err_t
	 *         - \b ANOS_EOK: 消息处理成功
	 *         - \b ANOS_ERROR: 消息处理失败
	 *
	 * @note - 消息处理函数应避免长时间阻塞,以免影响消息处理任务的实时性.
	 *
	 * @see anos_svc_msg_ctrld_t
	 */
	typedef anos_err_t (*anos_msg_proc_fun_ptr)(void *f_usrPara);

#define ANOS_MSG_TYPE_NORMAL (0) // 普通消息类型
#define ANOS_MSG_TYPE_ERR (1)	 // 错误消息类型

	// #define ANOS_MSG_TYPE_USR (2-255) // 用户拓展类型

#define ANOS_MSG_ERR_CODE_OK (0)					 // 无错误
#define ANOS_MSG_ERR_CODE_NO_DEST (-1)				 // 无目标服务
#define ANOS_MSG_ERR_CODE_DEST_STOPED (-2)			 // 目标服务已停止
#define ANOS_MSG_ERR_CODE_GROUP_NO_DEST (-3)		 // 组播无目标服务
#define ANOS_MSG_ERR_CODE_GROUP_DEST_STOPED (-4)	 // 组播目标服务已停止
#define ANOS_MSG_ERR_CODE_BROADCAST_NO_DEST (-5)	 // 广播无目标服务
#define ANOS_MSG_ERR_CODE_BROADCAST_DEST_STOPED (-6) // 广播目标服务已停止
#define ANOS_MSG_ERR_CODE_DEST_NO_CAP (-7)			 // 目标服务无消息处理能力

	// #define ANOS_MSG_ERR_CODE_USR (>0 or < -6) // 用户拓展错误码

	/**
	 * @brief 消息控制结构体 (anos_msg_ctrl_t)
	 * @details 该结构体定义了消息帧的控制信息,用于存储消息状态 类型 错误码和时间戳.
	 *          作为 anos_msg_frame_t 的子结构体,为任务间通信 (IPC) 提供附加控制属性.
	 * @param m_msgStatus    消息状态,类型为 anos_msg_status_t,指示消息的处理状态
	 *        有效参数:
	 *        - \b e_msgStatus_none    : 无状态(初始或未定义)
	 *        - \b e_msgStatus_free    : 空闲(可用)
	 *        - \b e_msgStatus_using   : 使用中(已分配)
	 *        - \b e_msgStatus_pending : 待处理(已发送未完成)
	 *        - \b e_msgStatus_finish  : 处理完成
	 * @param m_msgType      消息类型,8 位无符号整数,标识消息的类别
	 *        有效参数:
	 *        - \b ANOS_MSG_TYPE_NORMAL (0): 普通消息,表示常规数据传输
	 *        - \b ANOS_MSG_TYPE_ERR (1): 错误消息,表示传输或处理出错
	 * @param m_msgErrCode   错误码,8 位有符号整数,表示消息处理中的错误状态
	 *        有效参数:
	 *        - \b ANOS_MSG_ERR_CODE_OK (0): 无错误
	 *        - \b ANOS_MSG_ERR_CODE_NO_DEST (-1): 无目标服务
	 *        - \b ANOS_MSG_ERR_CODE_DEST_STOPED (-2): 目标服务已停止
	 *        - \b ANOS_MSG_ERR_CODE_GROUP_NO_DEST (-3): 组播无目标服务
	 *        - \b ANOS_MSG_ERR_CODE_GROUP_DEST_STOPED (-4): 组播目标服务已停止
	 *        - \b ANOS_MSG_ERR_CODE_BROADCAST_NO_DEST (-5): 广播无目标服务
	 *        - \b ANOS_MSG_ERR_CODE_BROADCAST_DEST_STOPED (-6): 广播目标服务已停止
	 *        - \b ANOS_MSG_ERR_CODE_DEST_NO_CAP (-7): 目标服务无消息处理能力
	 *        - 其他值: 可由用户扩展定义(如正值表示其他错误类型)
	 * @param m_msgTimeStamp 时间戳,类型为 anos_tick_t Alloc出时 gtim tick
	 * @note 总大小 11 字节( anos_msg_status_t 为 1 字节,anos_time_t 为 8 字节).
	 *       m_msgErrCode 使用 int8_t 支持负值错误码,范围为 -128 ~ 127.
	 *       使用 __anos_packed 属性确保无填充字节.
	 */
	typedef struct
	{
		anos_msg_status_t m_msgStatus; // 消息状态
		uint8_t m_msgType;			   // 消息类型
		int8_t m_msgErrCode;		   // 错误码
		anos_tick_t m_msgTimeStamp;	   // 时间戳
	} __anos_packed anos_msg_ctrl_t;

	/**
	 * @brief 消息帧结构体 (anos_msg_frame_t) - 固定部分 33 字节
	 * @details 该结构体定义了一个消息帧,用于任务间通信 (IPC),支持组播和广播功能.
	 *          帧结构分为三部分:帧控制 帧路由和帧数据.固定部分大小为 33 字节(不含 m_msgData),
	 *          使用 __anos_packed 属性确保紧凑对齐,避免字节填充.
	 *
	 * @section 帧控制 (Frame Control)
	 * @param m_msgFrameNode 消息帧节点,双向链表节点,用于消息队列管理,通常 8 字节(双指针)
	 * @param m_frameID      消息 ID,32 位无符号整数,唯一标识消息帧
	 * @param m_msgCtrl      帧控制结构体,类型为 anos_msg_ctrl_t,大小 11 字节,包含消息状态 类型 错误码和时间戳
	 *
	 * @section 帧路由 (Frame Routing)
	 * @param m_destId       目的服务 ID,16 位无符号整数,标识消息的目标服务
	 *        - 特殊值: \b 0xFFFF 表示广播 ID,消息将发送到所有服务
	 * @param ms_msgGroup    组播消息组,32 位,用于组播消息的分组,0 表示最高优先级
	 *        - \b m_groupMask0_4b   : 组掩码 0,4 位,范围 0~15,最高级别组掩码
	 *        - \b m_groupMask1_12b  : 组掩码 1,12 位,范围 0~4095
	 *        - \b m_groupMask2_16b  : 组掩码 2,16 位,范围 0~65535,最低级别组掩码
	 *        - 特殊值: \b 0xFFFFFFFF 表示广播消息组,消息将发送到所有组
	 * @param m_srcId        源服务 ID,16 位无符号整数,标识消息的发送服务
	 *
	 * @section 帧数据 (Frame Data)
	 * @param m_msgLen       消息长度,16 位无符号整数,指示 m_msgData 的字节数,范围 0~65535
	 * @param m_msgData      实际数据,灵活数组成员,长度由 m_msgLen 指定,0 字节时不占空间
	 *
	 * @note 固定部分大小为 33 字节(不含 m_msgData),基于以下假设:
	 *       - anos_list_t 为 8 字节(双向链表典型大小)
	 *       - anos_msg_status_t 为 1 字节(若为 4 字节,则总大小为 36 字节)
	 *       - anos_time_t 为 8 字节(若为 4 字节,则总大小为 29 字节).
	 *       在跨平台使用时,需注意字节序对多字节字段(如 m_frameID m_destId m_msgTimeStamp)的影响.
	 */
	typedef struct
	{
		// 帧控制 (Frame Control)
		anos_list_t m_msgFrameNode; // 消息帧节点 (8 Bytes)
		uint32_t m_frameID;			// 消息 ID (4 Bytes)
		anos_msg_ctrl_t m_msgCtrl;	// 帧控制 (11 Bytes)

		// 帧路由 (Frame Routing)
		uint16_t m_destId; // 目的服务 ID (2 Bytes)
		struct			   // (4 Bytes)
		{
			uint32_t m_groupMask0_4b : 4;	// 组掩码 0 (0~15) 最高级组掩码
			uint32_t m_groupMask1_12b : 12; // 组掩码 1 (0~4095)
			uint32_t m_groupMask2_16b : 16; // 组掩码 2 (0~65535) 最低级组掩码
		} ms_msgGroup;						// 组播消息组 (同组消息可以实现组播)
		uint16_t m_srcId;					// 源服务 ID (2 Bytes)

		// 帧数据 (Frame Data)
		uint16_t m_msgLen;	 // 消息长度 (2 Bytes)
		uint8_t m_msgData[]; // 实际数据,灵活数组成员
	} __anos_packed anos_msg_frame_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

/**/ #define anos_msg_list_entry(l_ptr) anos_list_entry((l_ptr), anos_msg_frame_t, m_msgFrameNode)
/**/ #define anos_msg_list_foreach_entry_safe(l_ptr, c_it_ptr, tmpC_ptr) anos_list_foreach_entry_safe((l_ptr), anos_msg_frame_t, m_msgFrameNode, (c_it_ptr), (tmpC_ptr))
/**/ #define anos_msg_list_del(l_ptr, f_delNode_ptr) anos_list_del((l_ptr), (f_delNode_ptr))

	extern anos_err_t _anos_msg_init(void);

	extern anos_msg_frame_t *anos_msg_alloc(void);
	extern anos_err_t anos_msg_free(anos_msg_frame_t *f_msg_ptr);
	extern anos_err_t anos_msg_set(anos_msg_frame_t *f_msg_ptr,
								   uint16_t f_destId,
								   uint16_t f_msgGroup0,
								   uint16_t f_msgGroup1,
								   uint16_t f_msgGroup2,
								   uint16_t f_srcId,
								   uint16_t f_msgLen,
								   uint8_t *f_msgData_ptr);

	extern anos_err_t anos_msg_send_to_task(anos_msg_frame_t *f_msg_ptr);
	extern void anos_msg_stats_dump(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSMSG_H_PROTECT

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
