/*---------------------------*\
			Include
\*---------------------------*/
#include "anos_ibss_test.h"
#include "anosibss.h"
#include "anossta.h"
#include "anoshash_ex.h"
#include "anosrand.h"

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
#define Debug
#define TEST_ASSERT(condition, message)             \
	if (!(condition))                               \
	{                                               \
		LOCAL_PRINTF("TEST FAILED: %s\n", message); \
		return ANOS_ERROR;                          \
	}
#ifdef Debug
	anos_err_t ANOS_IBSS_Test(void)
	{
		uint8_t localMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN] = ANOS_DEVICE_802_11_MAC_ADDR2; //{0x01, 0x02, 0x03, 0x04, 0x05, 0x06}; // 本地 MAC 地址
		anos_sta_baseband_cap_t basebandCap = {e_bandCapRAT_ofdm40M, e_bandCapCAT_ofdm40M};
		anos_err_t ret = ANOS_IBSS_Config_Init(&g_anos_ibss0, ANOS_IBSS_TEST_HASH_TABLE_SIZE, basebandCap, localMacAddr);
		if (ret != ANOS_EOK)
		{
			LOCAL_PRINTF("ERR: ANOS_IBSS_Config_Init failed!\n\r");
			return ANOS_ERROR;
		}
		return ANOS_EOK;
	}
#endif

	// // 测试函数
	// anos_err_t ANOS_IBSS_Test(void)
	// {
	//     anos_ibss_t ibss;                                                                       // 测试用的 IBSS 结构体
	//     uint8_t localMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06}; // 本地 MAC 地址
	//     anos_sta_baseband_cap_t basebandCap = {e_bandCapRAT_ofdm40M, e_bandCapCAT_ofdm40M};

	//     // 测试 ANOS_IBSS_Config_Init
	//     {
	//         // 正常情况:有效参数初始化
	//         anos_err_t ret = ANOS_IBSS_Config_Init(&ibss, 16, basebandCap, localMacAddr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Config_Init failed with valid parameters");
	//         TEST_ASSERT(memcmp(ibss.m_bssid, fg_zeroMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN) == 0, "BSSID not initialized to zero");
	//         TEST_ASSERT(ibss.m_ssid[0] == 0, "SSID not initialized to empty");
	//         TEST_ASSERT(ibss.m_ibssStaTable_ptr != ANOS_NULL, "STA table not created");
	//         TEST_ASSERT(ibss.m_ibssInfo.m_beaconIntervalInus == ANOS_IBSS_DEFAULT_BEACON_TIME, "Beacon interval not set to default");
	//         TEST_ASSERT(ibss.m_capabilities.m_isHTCapable == ANOS_FALSE, "HT capability not set to false");
	//         TEST_ASSERT(ibss.m_encryption.m_authAlgorithm == 0, "Auth algorithm not set to 0");
	//         TEST_ASSERT(ibss.m_staRole.m_role == e_staRole_member, "Role not set to member");
	//         TEST_ASSERT(ibss.m_staRole.mu_ibssState.m_ibssStateAsHdr == e_ibssStateAsHdr_float, "State not set to float");
	//         TEST_ASSERT(memcmp(ibss.m_staRole.m_loaclMacAddr, localMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN) == 0, "Local MAC address not set correctly");
	//         TEST_ASSERT(anos_list_is_empty(&ibss.m_ibssStaList), "STA list not initialized to empty");

	//         // // 异常情况:NULL 指针
	//         // ret = ANOS_IBSS_Config_Init(ANOS_NULL, 16, basebandCap, localMacAddr);
	//         // TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Config_Init should return error for NULL ibss pointer");
	//         // ret = ANOS_IBSS_Config_Init(&ibss, 16, basebandCap, ANOS_NULL);
	//         // TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Config_Init should return error for NULL MAC address");
	//     }

	//     // 新增一个站点信息
	//     anos_stad_t *sta_ptr;
	//     sta_ptr = ANOS_STAD_Alloc();

	//     uint8_t staMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
	//     memcpy(sta_ptr->m_macAddr, staMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);

	//     // 测试 ANOS_IBSS_Add_Sta_Info_Accessing
	//     {
	//         // 正常情况:添加站点到接入列表
	//         anos_err_t ret = ANOS_IBSS_Add_Sta_Info_Accessing(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Add_Sta_Info_Accessing failed with valid parameters");
	//         anos_stad_t *found = ANOS_NULL;
	//         anos_list_t *thisList = &(ibss.m_ibssStaList);
	//         anos_list_foreach_entry(thisList, anos_stad_t, m_stadNode, found)
	//         {
	//             if (memcmp(found->m_macAddr, staMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN) == 0)
	//             {
	//                 break;
	//             }
	//         }
	//         TEST_ASSERT(found != ANOS_NULL, "STA not added to accessing list");

	//         // 异常情况:NULL 指针
	//         ret = ANOS_IBSS_Add_Sta_Info_Accessing(ANOS_NULL, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Add_Sta_Info_Accessing should return error for NULL ibss pointer");
	//         ret = ANOS_IBSS_Add_Sta_Info_Accessing(&ibss, ANOS_NULL);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Add_Sta_Info_Accessing should return error for NULL sta pointer");
	//     }

	//     // 测试 ANOS_IBSS_Find_Sta_Info_Accessing
	//     {
	//         // 正常情况:查找已存在的站点
	//         anos_err_t ret = ANOS_IBSS_Find_Sta_Info_Accessing(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Find_Sta_Info_Accessing failed to find existing STA");

	//         // 异常情况:NULL 指针
	//         ret = ANOS_IBSS_Find_Sta_Info_Accessing(ANOS_NULL, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Find_Sta_Info_Accessing should return error for NULL ibss pointer");
	//         ret = ANOS_IBSS_Find_Sta_Info_Accessing(&ibss, ANOS_NULL);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Find_Sta_Info_Accessing should return error for NULL sta pointer");

	//         // 异常情况:查找不存在的站点
	//         anos_stad_t nonExistingSta;
	//         uint8_t nonExistingMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC};
	//         memcpy(nonExistingSta.m_macAddr, nonExistingMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
	//         ret = ANOS_IBSS_Find_Sta_Info_Accessing(&ibss, &nonExistingSta);
	//         TEST_ASSERT(ret != ANOS_EOK, "ANOS_IBSS_Find_Sta_Info_Accessing should not find non-existing STA");
	//     }

	//     // 测试 ANOS_IBSS_Del_Sta_Info_Accessing
	//     {
	//         // 正常情况:删除已存在的站点
	//         anos_err_t ret = ANOS_IBSS_Del_Sta_Info_Accessing(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Del_Sta_Info_Accessing failed to delete existing STA");
	//         anos_stad_t *found = ANOS_NULL;
	//         anos_list_t *thisList = &(ibss.m_ibssStaList);
	//         anos_list_foreach_entry(thisList, anos_stad_t, m_stadNode, found)
	//         {
	//             if (memcmp(found->m_macAddr, staMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN) == 0)
	//             {
	//                 break;
	//             }
	//         }
	//         TEST_ASSERT(found == ANOS_NULL, "STA not removed from accessing list");

	//         // 异常情况:NULL 指针
	//         ret = ANOS_IBSS_Del_Sta_Info_Accessing(ANOS_NULL, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Del_Sta_Info_Accessing should return error for NULL ibss pointer");
	//         ret = ANOS_IBSS_Del_Sta_Info_Accessing(&ibss, ANOS_NULL);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Del_Sta_Info_Accessing should return error for NULL sta pointer");

	//         // 异常情况:删除不存在的站点
	//         ret = ANOS_IBSS_Del_Sta_Info_Accessing(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Del_Sta_Info_Accessing should handle deleting non-existing STA gracefully");
	//     }

	//     // 测试 ANOS_IBSS_Add_Sta_Info_Accessed
	//     {
	//         // 正常情况:添加站点到已接入哈希表
	//         anos_err_t ret = ANOS_IBSS_Add_Sta_Info_Accessed(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Add_Sta_Info_Accessed failed with valid parameters");
	//         anos_stad_t *found = (anos_stad_t *)anos_hash_table_find(ibss.m_ibssStaTable_ptr, sta_ptr->m_macAddr);
	//         TEST_ASSERT(found != ANOS_NULL && memcmp(found->m_macAddr, staMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN) == 0, "STA not added to accessed hash table");

	//         // 异常情况:NULL 指针
	//         ret = ANOS_IBSS_Add_Sta_Info_Accessed(ANOS_NULL, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Add_Sta_Info_Accessed should return error for NULL ibss pointer");
	//         ret = ANOS_IBSS_Add_Sta_Info_Accessed(&ibss, ANOS_NULL);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Add_Sta_Info_Accessed should return error for NULL sta pointer");

	//         // 异常情况:添加已存在的站点
	//         ret = ANOS_IBSS_Add_Sta_Info_Accessed(&ibss, sta_ptr);
	//         TEST_ASSERT(ret != ANOS_EOK, "ANOS_IBSS_Add_Sta_Info_Accessed should not allow adding duplicate STA");
	//     }

	//     // 测试 ANOS_IBSS_Find_Sta_Info_Accessed
	//     {
	//         // 正常情况:查找已存在的站点
	//         anos_err_t ret = ANOS_IBSS_Find_Sta_Info_Accessed(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Find_Sta_Info_Accessed failed to find existing STA");

	//         // 异常情况:NULL 指针
	//         ret = ANOS_IBSS_Find_Sta_Info_Accessed(ANOS_NULL, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Find_Sta_Info_Accessed should return error for NULL ibss pointer");
	//         ret = ANOS_IBSS_Find_Sta_Info_Accessed(&ibss, ANOS_NULL);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Find_Sta_Info_Accessed should return error for NULL sta pointer");

	//         // 异常情况:查找不存在的站点
	//         anos_stad_t nonExistingSta;
	//         uint8_t nonExistingMacAddr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC};
	//         memcpy(nonExistingSta.m_macAddr, nonExistingMacAddr, ANOS_HIGH_MAC_ADDR_MAXLEN);
	//         ret = ANOS_IBSS_Find_Sta_Info_Accessed(&ibss, &nonExistingSta);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Find_Sta_Info_Accessed should return error for non-existing STA");
	//     }

	//     // 测试 ANOS_IBSS_Del_Sta_Info_Accessed
	//     {
	//         // 正常情况:删除已存在的站点
	//         anos_err_t ret = ANOS_IBSS_Del_Sta_Info_Accessed(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_EOK, "ANOS_IBSS_Del_Sta_Info_Accessed failed to delete existing STA");
	//         anos_stad_t *found = (anos_stad_t *)anos_hash_table_find(ibss.m_ibssStaTable_ptr, sta_ptr->m_macAddr);
	//         TEST_ASSERT(found == ANOS_NULL, "STA not removed from accessed hash table");

	//         // 异常情况:NULL 指针
	//         ret = ANOS_IBSS_Del_Sta_Info_Accessed(ANOS_NULL, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Del_Sta_Info_Accessed should return error for NULL ibss pointer");
	//         ret = ANOS_IBSS_Del_Sta_Info_Accessed(&ibss, ANOS_NULL);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Del_Sta_Info_Accessed should return error for NULL sta pointer");

	//         // 异常情况:删除不存在的站点
	//         ret = ANOS_IBSS_Del_Sta_Info_Accessed(&ibss, sta_ptr);
	//         TEST_ASSERT(ret == ANOS_ERROR, "ANOS_IBSS_Del_Sta_Info_Accessed should return error for non-existing STA");
	//     }

	//     LOCAL_PRINTF("All tests passed successfully!\n");
	//     return ANOS_EOK;
	// }

#ifdef __cplusplus
}
#endif // Compatible C++