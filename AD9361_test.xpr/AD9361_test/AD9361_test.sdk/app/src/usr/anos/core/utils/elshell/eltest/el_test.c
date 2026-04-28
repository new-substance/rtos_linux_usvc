/*---------------------------*\
			Include
\*---------------------------*/
#include "el_test.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	void EL_Run_All_Test(void)
	{
		run_elprintf_test();	  // 测试 elshell printf
		el_hash_table_test_all(); //! 测试 elshell hash 只要测试通过了,在这里报SMM错误也是正常的
		elbufgets_cmd_test_all();
		el_cmd_get_para_testall();
	}

#ifdef __cplusplus
}
#endif // Compatible C++