/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * amp_ipc_export.h
 *
 * 对外内核模块暴露�?AMP IPC 最小接口（支持 RX �?TX 方向）�? * 其他模块（如 sdr）通过此头文件调用 amp_core �?IPC 功能�? * 不直接依�?amp_core 内部实现细节�? *
 * 接口约定�? *   - amp_core 模块必须先于调用方模块加载；
 *   - 调用任何接口前先确认 amp_ipc_is_ready() 返回 1�? *   - RX: amp_ipc_rx_dequeue / rx_get_len / rx_copyout / rx_release 构成
 *     内存所有权链：dequeue 获取所有权，release 归还�? *     中间不得跨线程传递同一句柄�? *   - TX: amp_ipc_tx_alloc / tx_copyin / tx_submit / tx_release 构成
 *     对称的内存所有权链：alloc 获取所有权，submit 转移�?CORE1�? *     失败时须调用 tx_release 归还�? *   - notify 回调�?hardirq 上下文被调用，须符合 hardirq 限制�? *
 * 版本历史�? *   v1.1  2026-03  增加 TX 路径接口�? *   v1.0  2026-02  初始版本，RX 路径�? */

#ifndef AMP_IPC_EXPORT_H
#define AMP_IPC_EXPORT_H

#include <linux/types.h>

/* block 句柄类型，与 amp_core 内部 ipc_block_handle_t 等价 (int) */
typedef int amp_ipc_blk_t;

#define AMP_IPC_INVALID_BLK  (-1)

/**
 * amp_ipc_is_ready() - 检�?amp_core 是否完成初始化（magic 握手建立�? *
 * 返回�? 1 = 就绪�? = 未就�? */
int amp_ipc_is_ready(void);

/**
 * amp_ipc_register_rx_notify() - 注册 RX 到达通知回调
 * @notify_fn: 回调函数指针，在 mailbox ISR 收到 MB_EVENT_PKT_READY 时调用；
 *             �?NULL 可注销回调（注销�?amp_core 回退使用自身 NAPI 路径）�? * @arg:       透传给回调的私有参数，由调用方自定义�? *
 * 返回�? 0 = 成功�?ENODEV = amp_core 未初始化
 *
 * 约束�? *   - 仅可�?process 上下文调用；
 *   - 仅支持单个外部调用方（后注册覆盖先注册）�? *   - 注册后回调在 hardirq 上下文执行，须仅做轻量操作（�?dequeue + skb）�? */
int amp_ipc_register_rx_notify(void (*notify_fn)(void *arg), void *arg);
int amp_ipc_register_tx_done_notify(void (*notify_fn)(void *arg, int blk_idx), void *arg);

/**
 * amp_ipc_rx_dequeue() - �?C0 net ring 取出一�?block 链句�? *
 * 返回�? 有效 block handle，或 AMP_IPC_INVALID_BLK（ring 为空�? *
 * 约束�? *   - 可在任意上下文调用；
 *   - 返回有效句柄后调用方拥有所有权，消费完毕必须调�?amp_ipc_rx_release()�? */
amp_ipc_blk_t amp_ipc_rx_dequeue(void);

/**
 * amp_ipc_rx_get_len() - 获取 block 链的数据总长�? * @head: amp_ipc_rx_dequeue() 返回的句�? *
 * 返回�? 数据字节数；0 表示 block 无效或为�? */
u32 amp_ipc_rx_get_len(amp_ipc_blk_t head);

/**
 * amp_ipc_rx_copyout() - �?block 链数据复制到调用方缓冲区
 * @head:       amp_ipc_rx_dequeue() 返回的句�? * @buf:        目标缓冲区指�? * @buf_size:   缓冲区大小（字节�? * @actual_len: 实际复制字节数（输出参数�? *
 * 返回�? 实际复制字节�?(>=0)，或负数错误�? */
int amp_ipc_rx_copyout(amp_ipc_blk_t head, void *buf, u32 buf_size,
		       u32 *actual_len);

/**
 * amp_ipc_rx_release() - �?block 链归还给 blk_stack
 * @head: amp_ipc_rx_dequeue() 返回的句�? *
 * 约束：消费完毕必须调用，否则 block pool 将被耗尽�? */
void amp_ipc_rx_release(amp_ipc_blk_t head);

/* ===== TX 方向 (Linux/CORE0 -> CORE1) ===== */

/**
 * amp_ipc_tx_alloc() - �?block pool 分配一�?block chain head
 * @flags: 预留标志位，当前�?0 即可
 *
 * 返回�? 有效句柄，或 AMP_IPC_INVALID_BLK（pool 耗尽�? *
 * 约束�? *   - 可在任意非睡眠上下文调用�? *   - 分配后调用方拥有所有权，必须经�?tx_submit �?tx_release 归还�? */
amp_ipc_blk_t amp_ipc_tx_alloc(u16 flags);

/**
 * amp_ipc_tx_copyin() - 将调用方缓冲区数据复制到 block chain
 * @head:     amp_ipc_tx_alloc() 返回的句�? * @buf:      源数据缓冲区
 * @buf_size: 数据字节�? *
 * 返回�? 0 成功，负数错误码
 *
 * 约束：可多次调用以追加数据，block chain 会自动扩展�? */
int amp_ipc_tx_copyin(amp_ipc_blk_t head, const void *buf, u32 buf_size);

/**
 * amp_ipc_tx_submit() - �?block chain 入队�?C1_net_ring 并通知 CORE1
 * @head: amp_ipc_tx_alloc() 返回的句�? *
 * 返回�? 0 成功�?ENOSPC ring 满，-EIO mailbox �? *
 * 约束�? *   - 提交成功后所有权转移�?CORE1，调用方不得再访问该句柄�? *   - 失败时句柄仍归调用方所有，须调�?tx_release 归还�? */
int amp_ipc_tx_submit(amp_ipc_blk_t head);

/**
 * amp_ipc_tx_release() - 释放未提交的 block chain（错�?取消路径�? * @head: amp_ipc_tx_alloc() 返回的句�? *
 * 约束：仅用于 tx_submit 之前的异常路径；submit 成功后不得调用�? */
void amp_ipc_tx_release(amp_ipc_blk_t head);

#endif /* AMP_IPC_EXPORT_H */
