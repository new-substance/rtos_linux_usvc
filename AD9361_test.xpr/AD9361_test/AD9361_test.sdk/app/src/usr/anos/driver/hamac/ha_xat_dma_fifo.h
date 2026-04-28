#ifndef __HA_XAT_DMA_FIFO_H_PROTECT
#define __HA_XAT_DMA_FIFO_H_PROTECT

/*---------------------------*\
           Include
\*---------------------------*/
#include "xbsp_creg.h"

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

#define CREG_XAT_DMA_FIFO_REG_BASEADDR XPAR_H_Z7_CTRL_MATRIX_H_DMA_AXI_DATAFIFO_M_SCIM_DMA_AXIS_FIFO_BASEADDR
#define CREG_CAT_DMA_FIFO_REG_BASEADDR (CREG_XAT_DMA_FIFO_REG_BASEADDR + 0x00) // PS(R) PL(W) CAT DMA FIFO 寄存器地址(只读) 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_RAT_DMA_FIFO_REG_BASEADDR (CREG_XAT_DMA_FIFO_REG_BASEADDR + 0x04) // PS(R) PL(W) RAT DMA FIFO 寄存器地址(只读) 寄存器体积: 32 Bits (1 * 32Bits)

#define CREG_CAT_DMA_FIFO_LEFT_MASK (~(ANOS_BIT30 | ANOS_BIT31))
#define CREG_CAT_DMA_FIFO_FULL_MASK (ANOS_BIT31)
#define CREG_CAT_DMA_FIFO_EMPTY_MASK (ANOS_BIT30)

#define CREG_RAT_DMA_FIFO_LEFT_MASK (~(ANOS_BIT30 | ANOS_BIT31))
#define CREG_RAT_DMA_FIFO_FULL_MASK (ANOS_BIT31)
#define CREG_RAT_DMA_FIFO_EMPTY_MASK (ANOS_BIT30)

// 寄存器操作宏
/**
 * @brief 读寄存器宏
 * @param register 寄存器地址
 * @return 读取的32位寄存器值
 */
#define xat_fifo_read_reg(register) XBSP_CReg_ReadReg32((anos_xreg32_t *)register)

// /**
//  * @brief 读取寄存器指定位
//  * @param register 寄存器地址
//  * @param bit 位掩码
//  * @return 读取的位状态(0或非0)
//  */
// #define xat_fifo_read_bit(register, bit) XBSP_CReg_ReadBit32((anos_xreg32_t *)register, (anos_xreg32_t)bit)

    /*-------------------------------------------------------*\
                       Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                Referential function definition
    \*-------------------------------------------------------*/

    /**
     * @brief 获取CAT DMA FIFO剩余空间容量
     * @return FIFO中可用的数据单元数量
     * 
     * 寄存器数据结构:
     *   ------------------------------------------------------
     *  | 31 | 30 |            29 ... 0              |
     *  |----|----|-----------------------------------|
     *  |Full|Empty|         Available Space         |
     *   ------------------------------------------------------
     *
     * 典型场景:
     * - 数据发送前检查FIFO空间
     * - DMA传输流量控制
     * - 系统资源监控
     */
    ANOS_INLINE uint32_t ANOS_CAT_Get_DMA_FIFO_Left(void)
    {
        return (xat_fifo_read_reg(CREG_CAT_DMA_FIFO_REG_BASEADDR) & CREG_CAT_DMA_FIFO_LEFT_MASK);
    }

    /** 
     * @brief 检查CAT DMA FIFO是否满
     * @return ANOS_TRUE - FIFO已满, ANOS_FALSE - FIFO未满
     * 
     * 当FIFO满时:
     * - 继续写入将导致数据丢失或阻塞
     * - 需暂停发送直到FIFO有空闲空间
     * - 高优先级事务可能需要抢占资源
     */
    ANOS_INLINE anos_bool_t ANOS_CAT_DMA_FIFO_Is_Prog_Full(void)
    {
        if ((xat_fifo_read_reg(CREG_CAT_DMA_FIFO_REG_BASEADDR) & CREG_CAT_DMA_FIFO_FULL_MASK) != 0)
        {
            return ANOS_TRUE;
        }
        else
        {
            return ANOS_FALSE;
        }
    }

    /** 
     * @brief 检查CAT DMA FIFO是否为空
     * @return ANOS_TRUE - FIFO为空, ANOS_FALSE - FIFO非空
     * 
     * 当FIFO空时:
     * - 读操作可能无效
     * - DMA传输可能停滞
     * - 功耗管理可进入低功耗状态
     */
    ANOS_INLINE anos_bool_t ANOS_CAT_DMA_FIFO_Is_Empty(void)
    {
        if ((xat_fifo_read_reg(CREG_CAT_DMA_FIFO_REG_BASEADDR) & CREG_CAT_DMA_FIFO_EMPTY_MASK) != 0)
        {
            return ANOS_TRUE;
        }
        else
        {
            return ANOS_FALSE;
        }
    }

    /**
     * @brief 获取RAT DMA FIFO剩余空间容量
     * @return FIFO中可用的数据单元数量
     * 
     * 注意:
     * - RAT和CAT FIFO使用相同的寄存器布局
     * - 但通常分配不同的内存资源
     * - RAT通常用于实时数据流
     */
    ANOS_INLINE uint32_t ANOS_RAT_Get_DMA_FIFO_Left(void)
    {
        return (xat_fifo_read_reg(CREG_RAT_DMA_FIFO_REG_BASEADDR) & CREG_RAT_DMA_FIFO_LEFT_MASK);
    }

    /** 
     * @brief 检查RAT DMA FIFO是否满
     * @return ANOS_TRUE - FIFO已满, ANOS_FALSE - FIFO未满
     * 
     * 设计考虑:
     * - 实时流处理中满状态可能导致数据丢失
     * - 应设计合适的背压机制
     * - 优先级高的RAT事务可中断低优先级任务
     */
    ANOS_INLINE anos_bool_t ANOS_RAT_DMA_FIFO_Is_Prog_Full(void)
    {
        if ((xat_fifo_read_reg(CREG_RAT_DMA_FIFO_REG_BASEADDR) & CREG_RAT_DMA_FIFO_FULL_MASK) != 0)
        {
            return ANOS_TRUE;
        }
        else
        {
            return ANOS_FALSE;
        }
    }

    /** 
     * @brief 检查RAT DMA FIFO是否为空
     * @return ANOS_TRUE - FIFO为空, ANOS_FALSE - FIFO非空
     * 
     * 系统影响:
     * - 持续空状态可能指示数据流中断
     * - 可用于触发DMA传输错误恢复
     * - 可结合中断提高系统响应效率
     */
    ANOS_INLINE anos_bool_t ANOS_RAT_DMA_FIFO_Is_Empty(void)
    {
        if ((xat_fifo_read_reg(CREG_RAT_DMA_FIFO_REG_BASEADDR) & CREG_RAT_DMA_FIFO_EMPTY_MASK) != 0)
        {
            return ANOS_TRUE;
        }
        else
        {
            return ANOS_FALSE;
        }
    }

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __HA_XAT_DMA_FIFO_H_PROTECT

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