//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-25 11:40:42
 * File Name: anostminfo_test.h
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-25
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSTMINFO_TEST_H__
#define __ANOSTMINFO_TEST_H__

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anostminfo.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

	/**
	 * @brief 测试任务管理信息模块的所有功能.
	 * @return int 返回测试结果,0 表示成功,非 0 表示失败.
	 * @note 该函数整合了所有 API 的测试用例.
	 */
	anos_err_t ANOS_Tminfo_Test(void);

#ifdef __cplusplus
}
#endif // Compatible C++

#endif // __ANOSTMINFO_TEST_H__