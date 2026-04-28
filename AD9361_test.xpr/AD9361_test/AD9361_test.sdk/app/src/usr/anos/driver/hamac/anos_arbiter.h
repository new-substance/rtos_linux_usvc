//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-10-31 20:46:13
 * File Name: xbsp_lmac_tx_er.h
 * Module Name: xbsp configuration register
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-10-31
 * ------------------
 * Description:
 * 底层 仲裁器错误状态寄存器控制组件
 * 提供对CAT层仲裁模块错误状态寄存器的配置与访问接口
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------
#ifndef __ANOS_ARBITER_ER_H_PROTECT
#define __ANOS_ARBITER_ER_H_PROTECT

/*---------------------------*\
          Include
\*---------------------------*/
#include "xbsp_creg.h"
#include "xbsp_fclk.h"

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
                            Define
    \*-------------------------------------------------------*/

// 寄存器基地址定义
#define CREG_ARBITER_BASEADDR XPAR_H_HA_SCIM_H_ARBITER_M_ARBITER_ERROR_INTC_BASEADDR // 仲裁器错误模块基地址
#define CREG_ARBITER_INFO_BASEADDR (CREG_ARBITER_BASEADDR + 0)                       // .PS(R) PL(W) 仲裁器信息上报寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_ARBITER_INTC_EN_BASEADDR (CREG_ARBITER_BASEADDR + 4)                    // .PS(W) PL(R) 仲裁器错误中断使能寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_ARBITER_TIME_STAMP_DELAY_BASEADDR (CREG_ARBITER_BASEADDR + 8)           // .PS(W) PL(R) 仲裁器时间戳延迟寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_PHY_TRANS_WAIT_TIME_BASEADDR (CREG_ARBITER_BASEADDR + 12)               // .PS(W) PL(R) 发端基带传输等待时间寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_RAT_CH_IDLE_CTRL_BASEADDR (CREG_ARBITER_BASEADDR + 16)                  // .PS(W) PL(R) 发端 RAT 信道空闲寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_ARBITER_BB_SOFT_RESET_BASEADDR (CREG_ARBITER_BASEADDR + 20)             // .PS(W) PL(R) 基带软复位寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_ARBITER_INTC_CLEAR_BASEADDR (CREG_ARBITER_BASEADDR + 24)                // .PS(W) PL(R) 仲裁器错误中断清除寄存器 寄存器体积: 32 Bits (1 * 32Bits)
#define CREG_ARBITER_SEND_INTER_BASEADDR (CREG_ARBITER_BASEADDR + 28)                // .PS(W) PL(R) 发端发送间隔寄存器 寄存器体积: 32 Bits (1 * 32Bits)

// 错误代码掩码(BIT0-BIT6)
#define CREG_ARBITER_BRAM_ERROR_MASK (ANOS_BIT0 | ANOS_BIT1)
#define CREG_ARBITER_BASEBAND_ERROR_MASK (ANOS_BIT2 | ANOS_BIT3)
#define CREG_ARBITER_LENGTH_ERROR_MASK (ANOS_BIT4)
#define CREG_ARBITER_REQUEST_ERROR_MASK (ANOS_BIT5)
#define CREG_ARBITER_STATE_ERROR_MASK (ANOS_BIT6)

#define CREG_ARBITER_ERROR_MASK (CREG_ARBITER_BRAM_ERROR_MASK |     \
                                 CREG_ARBITER_BASEBAND_ERROR_MASK | \
                                 CREG_ARBITER_LENGTH_ERROR_MASK |   \
                                 CREG_ARBITER_REQUEST_ERROR_MASK |  \
                                 CREG_ARBITER_STATE_ERROR_MASK)

#define CREG_ARBITER_TO_BASEBAND_INFO_MASK (ANOS_BIT7 |  \
                                            ANOS_BIT8 |  \
                                            ANOS_BIT9 |  \
                                            ANOS_BIT10 | \
                                            ANOS_BIT11 | \
                                            ANOS_BIT12 | \
                                            ANOS_BIT13 | \
                                            ANOS_BIT14 | \
                                            ANOS_BIT15 | \
                                            ANOS_BIT16 | \
                                            ANOS_BIT17 | \
                                            ANOS_BIT18 | \
                                            ANOS_BIT19 | \
                                            ANOS_BIT20 | \
                                            ANOS_BIT21 | \
                                            ANOS_BIT22 | \
                                            ANOS_BIT23)

#define PHY_TX_TRANS_INTER_VALUE (240U)

#define CREG_ARBITER_TO_BASEBAND_INFO_OFFSET (7U)

// BRAM错误中断使能位(BIT0)
#define CREG_ARBITER_BRAM_ERROR_INTC_EN_MASK (ANOS_BIT0)
// 基带错误中断使能位(BIT1)
#define CREG_ARBITER_BASEBAND_ERROR_INTC_EN_MASK (ANOS_BIT1)
// 长度错误中断使能位(BIT2)
#define CREG_ARBITER_LENGTH_ERROR_INTC_EN_MASK (ANOS_BIT2)
// CAT 请求错误中断使能位(BIT3)
#define CREG_ARBITER_REQUEST_ERROR_INTC_EN_MASK (ANOS_BIT3)
// 仲裁器状态错误中断使能位(BIT4)
#define CREG_ARBITER_STATE_ERROR_INTC_EN_MASK (ANOS_BIT4)

// 中断清除操作掩码(BIT0)
#define CREG_ARBITER_CLEAR_INTC_MASK (ANOS_BIT0)

// 基带软复位操作掩码(BIT0)
#define CREG_ARBITER_BASEBAND_SOFT_RESET_MASK (ANOS_BIT0)

#define CREG_PHY_MAX_TRANS_WAIT_TIME (0xFFFF0000)

// RAT 实际使用门限 (单位为 HA PL 时隙调度器 时钟周期 默认 100M)
#define CREG_RAT_ACTURAL_USED ANOS_RAT_ACTURAL_USED_IN_CNT

// 寄存器操作宏
#define arbiter_write_reg(register, value) XBSP_CReg_WriteReg32((anos_xreg32_t *)(register), (anos_xreg32_t)value)
#define arbiter_read_reg(register) XBSP_CReg_ReadReg32((anos_xreg32_t *)register)
#define arbiter_set_bit(register, bit) XBSP_CReg_SetBit32((anos_xreg32_t *)register, (anos_xreg32_t)bit)
#define arbiter_clear_bit(register, bit) XBSP_CReg_ClearBit32((anos_xreg32_t *)register, (anos_xreg32_t)bit)

    /*-------------------------------------------------------*\
                        Enum/Union/Struct
    \*-------------------------------------------------------*/

    /*-------------------------------------------------------*\
                    Referential function definition
    \*-------------------------------------------------------*/

    /**
     * @brief ANOS_Arbiter_Read_Info_Code
     * @return uint32_t 给基带的信息和错误代码(BIT0-BIT6有效)
     * @note 读取仲裁器信息寄存器, 包括当前错误代码和给基带的信息
     */
    ANOS_INLINE uint32_t ANOS_Arbiter_Read_Info_Code(void)
    {
        return (uint32_t)arbiter_read_reg(CREG_ARBITER_INFO_BASEADDR);
    }

    /**
     * @brief ANOS_Arbiter_It_Clear
     * @note 清除仲裁器错误中断标志(写清除寄存器)
     */
    ANOS_INLINE void ANOS_Arbiter_It_Clear(void)
    {
        arbiter_write_reg(CREG_ARBITER_INTC_CLEAR_BASEADDR, CREG_ARBITER_CLEAR_INTC_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Bram_Err_Intc_Enable
     * @note 使能BRAM错误中断(设置中断使能寄存器BIT0)
     */
    ANOS_INLINE void ANOS_Arbiter_Bram_Err_Intc_Enable(void)
    {
        arbiter_set_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_BRAM_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Bram_Err_Intc_Disable
     * @note 禁用BRAM错误中断(清除中断使能寄存器BIT0)
     */
    ANOS_INLINE void ANOS_Arbiter_Bram_Err_Intc_Disable(void)
    {
        arbiter_clear_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_BRAM_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Baseband_Err_Intc_Enable
     * @note 使能基带错误中断(设置中断使能寄存器BIT1)
     */
    ANOS_INLINE void ANOS_Arbiter_Baseband_Err_Intc_Enable(void)
    {
        arbiter_set_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_BASEBAND_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Baseband_Err_Intc_Disable
     * @note 禁用基带错误中断(清除中断使能寄存器BIT1)
     */
    ANOS_INLINE void ANOS_Arbiter_Baseband_Err_Intc_Disable(void)
    {
        arbiter_clear_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_BASEBAND_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Length_Err_Intc_Enable
     * @note 使能长度错误中断(设置中断使能寄存器BIT2)
     */
    ANOS_INLINE void ANOS_Arbiter_Length_Err_Intc_Enable(void)
    {
        arbiter_set_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_LENGTH_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Length_Err_Intc_Disable
     * @note 禁用长度错误中断(清除中断使能寄存器BIT2)
     */
    ANOS_INLINE void ANOS_Arbiter_Length_Err_Intc_Disable(void)
    {
        arbiter_clear_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_LENGTH_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Req_Err_Intc_Enable
     * @note 使能 CAT 请求错误中断(设置中断使能寄存器BIT3)
     */
    ANOS_INLINE void ANOS_Arbiter_Req_Err_Intc_Enable(void)
    {
        arbiter_set_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_REQUEST_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Req_Err_Intc_Disable
     * @note 禁用 CAT 请求错误中断(清除中断使能寄存器BIT3)
     */
    ANOS_INLINE void ANOS_Arbiter_Req_Err_Intc_Disable(void)
    {
        arbiter_clear_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_REQUEST_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_State_Err_Intc_Enable
     * @note 使能仲裁器状态错误中断(设置中断使能寄存器BIT4)
     */
    ANOS_INLINE void ANOS_Arbiter_State_Err_Intc_Enable(void)
    {
        arbiter_set_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_STATE_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_State_Err_Intc_Disable
     * @note 禁用仲裁器状态错误中断(清除中断使能寄存器BIT4)
     */
    ANOS_INLINE void ANOS_Arbiter_State_Err_Intc_Disable(void)
    {
        arbiter_clear_bit(CREG_ARBITER_INTC_EN_BASEADDR, CREG_ARBITER_STATE_ERROR_INTC_EN_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Baseband_Soft_Do_Reset
     * @note 基带软复位
     */
    ANOS_INLINE void ANOS_Arbiter_Baseband_Soft_Do_Reset(void)
    {
        arbiter_set_bit(CREG_ARBITER_BB_SOFT_RESET_BASEADDR, CREG_ARBITER_BASEBAND_SOFT_RESET_MASK);
        return;
    }

    /**
     * @brief ANOS_Arbiter_Baseband_Soft_Undo_Reset
     * @note 清除基带软复位
     */
    ANOS_INLINE void ANOS_Arbiter_Baseband_Soft_Undo_Reset(void)
    {
        arbiter_clear_bit(CREG_ARBITER_BB_SOFT_RESET_BASEADDR, CREG_ARBITER_BASEBAND_SOFT_RESET_MASK);
        return;
    }

    /**
     * @brief ANOS_Set_Tx_Beacon_Delay
     * @note 设置发端Beacon延时,实际帧内时间戳为调度器时间 + 此delay
     * 		此功能不是Arbiter功能,但是与Arbiter共用一组AXI-Lite配置
     * 		总线寄存器
     */
    ANOS_INLINE void ANOS_Set_Tx_Beacon_Delay(uint32_t f_delay)
    {
        arbiter_write_reg(CREG_ARBITER_TIME_STAMP_DELAY_BASEADDR, f_delay);
    }

    /**
     * @brief ANOS_Set_RAT_CH_IDLE_Period
     * @note 设置 RAT 信道空闲周期
     *       此功能不是Arbiter功能,但是与Arbiter共用一组AXI-Lite配置
     * 		 总线寄存器
     */
    ANOS_INLINE void ANOS_Set_RAT_CH_IDLE_Period(uint32_t f_period)
    {
        arbiter_write_reg(CREG_RAT_CH_IDLE_CTRL_BASEADDR, f_period);
    }

    /**
     * @brief ANOS_Set_PHY_Trans_Wait_Time
     * @note 设置发端基带传输等待时间
     *       此功能不是Arbiter功能,但是与Arbiter共用一组AXI-Lite配置
     * 		 总线寄存器
     */
    ANOS_INLINE void ANOS_Set_PHY_Trans_Wait_Time(uint32_t f_delay)
    {
        arbiter_write_reg(CREG_PHY_TRANS_WAIT_TIME_BASEADDR, f_delay);
    }

    /**
     * @brief ANOS_Set_PHY_Trans_Inter
     * @param f_inter uint32_t
     *        有效参数:
     *        - \b 大于512
     * @note 此函数用于设置物理层发端基带发送间隔，单位us
     */
    ANOS_INLINE void ANOS_Set_PHY_Trans_Inter(uint32_t f_inter)
    {
        uint32_t inter;
        inter = f_inter * PHY_TX_TRANS_INTER_VALUE;
        arbiter_write_reg(CREG_ARBITER_SEND_INTER_BASEADDR, inter);
    }

    extern anos_err_t _anos_arbiter_err_it_init(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_ARBITER_ER_H_PROTECT
