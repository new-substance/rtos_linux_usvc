//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-23 10:52:04
 * File Name: anos_usrcfg.h
 * Module Name: anos_usrcfg
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-23
 * ------------------
 * Description:
 * usr configuration
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOS_USRCFG_H_PROTECT
#define __ANOS_USRCFG_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
// #include ".h"
#include "amp_printf.h"
#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

/*-------------------------------------------------------*\
                         Define
\*-------------------------------------------------------*/

/**
 * @brief 编译器是否支持 offsetof
 * @note -//!如果编译器不支持 offsetof ,那么只要保证mb位于结构体
 * 		-//!首位则可将 offsetof(c_type, mb) 替换为 0,这类似于
 * 		-//!继承这一操作,这其实是为了IAR编译器做的兼容,要慎用!!!
 */
#define __XCC_SUPPORT_OFFSETOF 1

/**
 * @brief 大小端配置
 */
#define ANOS_ARCH_BIG_ENDIAN (0U)
#define ANOS_ARCH_LITTLE_ENDIAN (1U)
// 大小端配置项
#define ANOS_ARCH_BYTE_ORDER ANOS_ARCH_LITTLE_ENDIAN

/**
 * @brief AAIO 初始化测试
 * @note AAIO 轮询Check会将AAIO输出轮询置位,这可能会影响PL逻辑,故仅在测试时启用
 */
#define ANOS_AAIO_INIT_TEST_ENABLE 0

/**
 * @brief CREG 初始化测试
 * @note CREG 写入固定值测试,这可能会影响PL逻辑,故仅在测试时启用
 */
#define ANOS_CREG_INIT_TEST_ENABLE 0

//* 是否使用缓存(如果你不知道自己在干什么请务必启用Cache)
#define ANOS_USRCFG_USE_CACHE 1

//* 是否检查 CACHE_LINE 对齐
#define ANOS_CHECK_CACHE_LINE_ALIGNED 1

/**
 * @brief 第1/2跳网络规模
 * @note 与软件计时器池子大小 和 调度器 CAT 时隙上限有关
 */
#define ANOS_NETWORK_SCALE_FIRST_HOP (32U)
#define ANOS_NETWORK_SCALE_SECOND_HOP (16U)
#define ANOS_NETWORK_SCALE_WITHIN_TWO_HOPS (ANOS_NETWORK_SCALE_SECOND_HOP * ANOS_NETWORK_SCALE_FIRST_HOP)

/**
 * @brief OLSR 单个节点最大使用计时器数目
 * @note 与软件计时器池子大小有关
 */
#define ANOS_OLSR_PER_NODE_TIMER_MAXNUM (10)

//* 测试值设置
#define ANOS_MEM_POOL_INIT_TEST_VAL 0x14
#define ANOS_SGDMA_INIT_TEST_VAL 0x00 // self increase

/**
 * @brief 是否启用DMA初始化Echo测试
 * @note 如果启用,会增加3个内存描述符(mdp) g_ratPbufTest_mpd g_catPbufTest_mpd 和
 * g_rxPbufTest_mpd. g_ratPbufTest_mpd 使用 ANOS_PBUF_BUFFER 的 0至1/4部分,
 * g_catPbufTest_mpd 使用 ANOS_PBUF_BUFFER 缓冲区的 1/4至1/2部分 g_rxPbufTest_mpd
 * 使用 ANOS_PBUF_BUFFER 缓冲区的 1/2至3/4部分,这一宏选项要伴随SGDMA的 XBSP_SGDMA_RAT_ECHO_MOD
 * 和 XBSP_SGDMA_CAT_ECHO_MOD 两个模式共同使用.另外要注意!其用此模式会改变SGDMA初始化时RX BD的内存指
 * 向,具体为由一般的 pktd_Alloc 转变为确定分配至 g_rxPbufTest_mpd
 */
#define ANOS_SGDMA_INIT_TEST_ENABLE 1

/**
 * @brief 如果启用SGDMA初始化测试,设置的测试模式
 * @param 有效参数:
 *        - \b XBSP_SGDMA_WORK_MOD
 *        - \b XBSP_SGDMA_RAT_ECHO_MOD
 *        - \b XBSP_SGDMA_CAT_ECHO_MOD
 * @note ANOS_SGDMA_INIT_TEST_ENABLE == 1 时生效,否则默认 XBSP_SGDMA_WORK_MOD
 */
#define ANOS_SGDMA_INIT_TEST_MOD XBSP_SGDMA_RAT_ECHO_MOD

/**
 * @brief SGDMA测试数据长度缩短因子
 * @note 可以将4096Bytes的测试长度缩短至 4096/ANOS_SGDMA_INIT_TEST_DATA_LEN_DIV
 */
#define ANOS_SGDMA_INIT_TEST_DATA_LEN_DIV 1U

/**
 * @brief SGDMA TX测试时每次合并发送的BD个数
 * @note 因为TX使用的逻辑是每包都中断然后合并,而中断合并最多做255,所以此值最大为255
 * 测试中此数值 最大为 ANOS_NET_BD_MAXNUM
 */
#define ANOS_SGDMA_INIT_TEST_PKT_NUM 128U

/**
 * @brief SGDMA 测试时 Tx中断合并数
 * @note 默认每次发包仅触发1次中断,函数内自行处理,此宏一般不使用
 */
// #define ANOS_SGDMA_INIT_TEST_TX_COALESCE_NUM ANOS_SGDMA_INIT_TEST_PKT_NUM

/**
 * @brief SGDMA 测试时 Rx中断合并数,如果采用回环测试模式,则和每次发端发送包数目相等
 * 		  否则此宏由开发者控制,用来减少中断数目
 */
#if (ANOS_SGDMA_INIT_TEST_ENABLE == 1)
#define ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM ANOS_SGDMA_INIT_TEST_PKT_NUM
#else
#define ANOS_SGDMA_INIT_TEST_RX_COALESCE_NUM 4
#endif

/**
 * @brief ANOS_LPRINTF ANOS日志输出
 */
// #define ANOS_LPRINTF xil_printf
#define ANOS_LPRINTF amp_printf

/**
 * @brief 默认日志输出函数
 * @note 未来应该双核处理,一个核专管打印和交互
 */
#define LOG_PRINTF ANOS_LPRINTF

/**
 * @brief ANOS_PKTD_TEST_PKTD_ALLOC
 * @note 在 PKTD 初始化时进行 pktd alloc free 测试
 * ANOS_PKTD_TEST_PKTD_ALLOC_NUM 为测试申请和释放的
 * pktd数目
 */
#define ANOS_PKTD_TEST_PKTD_ALLOC 1
#if (ANOS_PKTD_TEST_PKTD_ALLOC == 1)
#define ANOS_PKTD_TEST_PKTD_ALLOC_NUM 32
#endif

/**
 * @brief ANOS_DEVICE_ETH0_ENABLE 设备ETH0 使能
 */
#define ANOS_DEVICE_ETH0_ENABLE 1

/**
 * @brief ANOS_DEVICE_ETH1_ENABLE 设备ETH1 使能
 */
#define ANOS_DEVICE_ETH1_ENABLE 0

/**
 * @brief ANOS_DEVICE_ETH0_MAC_ADDR 设备ETH0 MAC地址
 */
#define ANOS_DEVICE_ETH0_MAC_ADDR {0x10, 0xff, 0xe0, 0x5c, 0xfe, 0x13}

/**
 * @brief ANOS_DEVICE_ETH1_MAC_ADDR 设备ETH1 MAC地址
 */
#define ANOS_DEVICE_ETH1_MAC_ADDR {0x00, 0x0a, 0x77, 0x52, 0x62, 0xa7}

/**
 * @brief ANOS_DEVICE_802_11_MAC_ADDR2 设备HA0 MAC地址
 */
#define ANOS_DEVICE_802_11_MAC_ADDR2 {0x10, 0xff, 0xe0, 0x5c, 0xfe, 0x14}

/**
 * @brief ANOS_DEVICE_ID 设备ID (可用范围 0 - 254)
 * @note 用于 HASCH 识别和时隙分配算法,IP-ID映射等
 */
#define ANOS_DEVICE_ID (234U)
/**
 * @brief ANOS_DEVICE_INVALID_ID 空设备ID
 * @note 当作无效ID使用
 */
#define ANOS_DEVICE_INVALID_ID (255U)

/**
 * @brief ANOS 最大任务数量
 * @note 影响 ANOS_TASKD_MAXNUM 和 ANOS_TW_TASKD_MAXNUM
 */
#define ANOS_TASK_MAXNUM (256U)

/**
 * @brief 默认 RAT 时隙长度(CSMA)
 */
#define ANOS_RAT_PERIOD_IN_US_DEFAULT 1000
/**
 * @brief RAT 实际使用时间 (us)
 * @note  一般会给1us提前量确保RAT不要在边界计时结束
 */
#define ANOS_RAT_ACTURAL_USED_IN_US (ANOS_RAT_PERIOD_IN_US_DEFAULT - 1)
#if (ANOS_RAT_ACTURAL_USED_IN_US > ANOS_RAT_PERIOD_IN_US_DEFAULT)
// RAT结束门限不能大于RAT设置时间片
#error RAT Stop Gate More Than RAT Period
#endif
/**
 * @brief RAT 实际使用时间 (cnt)
 * @note  单位为 HA PL 时隙调度器 时钟周期 默认 100M 根据 ANOS_RAT_PERIOD_IN_US_DEFAULT
 * 		换算, 将会写入 CREG_RAT_ACTURAL_USED 位置(位于 PL Arbiter 模块);
 */
#define ANOS_RAT_ACTURAL_USED_IN_CNT (ANOS_RAT_ACTURAL_USED_IN_US * 100) // 100为PL 时隙调度器默认时钟 100MHz

/**
 * @brief 默认 CAT 时隙长度(TDMA)
 */
#define ANOS_CAT_PERIOD_IN_US_DEFAULT 5000
/**
 * @brief 默认 OA 时隙长度
 */
#define ANOS_OA_PERIOD_IN_US_DEFAULT 100 // 1000
/**
 * @brief 默认 GI 时隙长度
 * @note 金色V3板卡的GI时隙长度建议不要小于8us(这个是和PL端处理时延相关)
 */
#define ANOS_GI_PERIOD_IN_US_DEFAULT 10
/**
 * @brief 默认 RAT 保护提前量周期数
 */
#define ANOS_RAT_LEAD_IN_CNT_DEFAULT 10
/**
 * @brief 默认 CAT 保护提前量周期数
 */
#define ANOS_CAT_LEAD_IN_CNT_DEFAULT 10
/**
 * @brief 默认 VSN 可用时隙数
 */
#define ANOS_VSN_DEFAULT 4

/**
 * @brief Kernel Timer 默认计数值
 * @note 控制了 ScuTimer 0 计时时间,其实际时间为:
 * 		ANOS_KTIM_LOAD_VAL_DEFAULT (ANOS_KTIM_LOAD_UNIT_DEFAULT)
 */
#define ANOS_KTIM_LOAD_VAL_DEFAULT (2)

/**
 * @brief Kernel Timer 默认计数值单位
 * @note 控制了 ScuTimer 0 计时时间,其实际时间为:
 * 		ANOS_KTIM_LOAD_VAL_DEFAULT (ANOS_KTIM_LOAD_UNIT_DEFAULT)
 */
#define ANOS_KTIM_LOAD_UNIT_DEFAULT (e_timeUnit_ms)

/**
 * @brief 网络设备名称长度限制
 * @note 控制了 anos_netdevd_t 名最大长度为:
 * 		(ANOS_NET_DEVICE_NAME_MAXLEN - 1)
 */
#define ANOS_NET_DEVICE_NAME_MAXLEN (32U)

/**
 * @brief 任务名称长度限制
 * @note 控制了 task 和 tw_task 任务名最大长度为:
 * 		(ANOS_TASK_NAME_MAXLEN - 1)
 */
#define ANOS_TASK_NAME_MAXLEN (32U)
/**
 * @brief ANOS 服务名称长度限制
 * @note 控制了 anos service 务名最大长度为:
 * 		(ANOS_TASK_NAME_MAXLEN - 1)
 */
#define ANOS_USVC_NAME_MAXLEN (32U)

/**
 * @brief 主线程任务调度,中断打断测试使能(未实现)
 */
#define ANOS_TASK_TEST_IN_IT_ENABLE (0U)

/**
 * @brief 软件计时器驱动周期(In Ticks)
 * @note 不建议定义过小的计时器驱动周期,这可能会导致过高的CPU占用
 */
#define ANOS_TWTIM_DRIVER_PERIOD_DEFAULT (5U)

/**
 * @brief 单次运行计时器处理任务可以运行的最大回调函数个数
 * @note 0时为无限制,此参数意在使软件计时器处理获得更小的系统粒度
 */
#define ANOS_TWTIM_CALLBACK_PER_SCH_MAXNUM_DEFAULT (0)

    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_USRCFG_H_PROTECT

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
