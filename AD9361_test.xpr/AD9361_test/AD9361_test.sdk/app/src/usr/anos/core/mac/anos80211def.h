//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 24-11-01 11:46:51
 * File Name: anos80211def.h
 * Module Name: IEEE 80211n MAC Define
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 24-11-01
 * ------------------
 * Description:
 * IEEE 80211n MAC相关定义,直接使用了祖传文件并进行了适当修改
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/**
 *       .-') _   ('-.   .-') _                        .-')
 *      ( OO ) )_(  OO) (  OO) )                      ( OO ).
 *  ,--./ ,--,'(,------./     '._        .-'),-----. (_)---\_)
 *  |   \ |  |\ |  .---'|'--...__)      ( OO'  .-.  '/    _ |
 *  |    \|  | )|  |    '--.  .--'      /   |  | |  |\  :` `.
 *  |  .     |/(|  '--.    |  |         \_) |  |\|  | '..`''.)
 *  |  |\    |  |  .--'    |  |           \ |  | |  |.-._)   \
 *  |  | \   |  |  `---.   |  |            `'  '-'  '\       /
 *  `--'  `--'  `------'   `--'              `-----'  `-----'
 *
 * @file ieee80211.h
 * @author jstark (you@domain.com)
 * @brief
 * @version 0.1
 * @date 2023-06-26
 *
 * @copyright Copyright (c) 2023
 *
 */

#ifndef __ANOS80211DEF_H_PROTECT
#define __ANOS80211DEF_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anos_hmacdef.h"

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

#define IEEE80211_PHY_CTRL_FCS_BYTES (4U)
#define IEEE80211_MAC_MAX_DATA_LEN (2304U)
#define IEEE80211_FRAME_MAXLEN (2352U)
#define IEEE80211_SSID_MAXLEN (32U)

/* Authentication algorithms */
#define IEEE80211_AUTH_OPEN 0
#define IEEE80211_AUTH_SHARED_KEY 1
#define IEEE80211_AUTH_FT 2
#define IEEE80211_AUTH_SAE 3
#define IEEE80211_AUTH_FILS_SK 4
#define IEEE80211_AUTH_FILS_SK_PFS 5
#define IEEE80211_AUTH_FILS_PK 6
#define IEEE80211_AUTH_LEAP 128
#define IEEE80211_AUTH_CHALLENGE_LEN 128
#define IEEE80211_IBSS_KEY_MAX_LEN 32
#define IEEE80211_WEP_IV_LEN 4

#define MIX_ACCESS_BSS ANOS_BIT0
#define WLAN_CAPABILITY_PRIVACY ANOS_BIT1
#define bss_is_privacy(cap) ((cap) & WLAN_CAPABILITY_PRIVACY)

	/* Security key length */
	enum ieee80211_key_len
	{
		WLAN_KEY_LEN_WEP40 = 5,
		WLAN_KEY_LEN_WEP104 = 13,
		WLAN_KEY_LEN_CCMP = 16,
		WLAN_KEY_LEN_CCMP_256 = 32,
		WLAN_KEY_LEN_TKIP = 32,
		WLAN_KEY_LEN_AES_CMAC = 16,
		WLAN_KEY_LEN_SMS4 = 32,
		WLAN_KEY_LEN_GCMP = 16,
		WLAN_KEY_LEN_GCMP_256 = 32,
		WLAN_KEY_LEN_BIP_CMAC_256 = 32,
		WLAN_KEY_LEN_BIP_GMAC_128 = 16,
		WLAN_KEY_LEN_BIP_GMAC_256 = 32,
	};

#define IEEE80211_WEP_IV_LEN 4
#define IEEE80211_WEP_ICV_LEN 4
#define IEEE80211_CCMP_HDR_LEN 8
#define IEEE80211_CCMP_MIC_LEN 8
#define IEEE80211_CCMP_PN_LEN 6
#define IEEE80211_CCMP_256_HDR_LEN 8
#define IEEE80211_CCMP_256_MIC_LEN 16
#define IEEE80211_CCMP_256_PN_LEN 6

#define IEEE80211_PHY_SIG_RATE_MASK 0x000FU
#define ieee80211_phy_sig_get_rate(sig) (((sig).rate) & IEEE80211_PHY_SIG_RATE_MASK)
#define ieee80211_phy_sig_set_rate(sig, rate) ((sig).rate = ((rate) & IEEE80211_PHY_SIG_RATE_MASK))
// len = len2 : len1, len2 = MSB
#define ieee80211_phy_sig_get_len(sig) ((uint16_t)((sig).len2 << 11) | ((sig).len1))
#define ieee80211_phy_sig_set_len(sig, len) ((sig).len1 = ((len) & 0x7ff); (sig).len2 = (((len) >> 11) & 0x0001))
#define ieee80211_phy_sig_get_parity(sig) ((sig).parity)
#define ieee80211_phy_sig_set_parity(sig, parity) ((sig).parity = ((parity) & 0x0001))

	/**
	 * @brief 802.11管理帧(如Beacon Probe Response等)中信息元素的通用头部格式,用于描述后续数据的类型和长度
	 */
	struct ieee_80211_info_element_hdr
	{
		// 信息元素类型ID(对应enum ieee_80211_eid中的值)
		uint8_t elem_id;
		uint8_t datalen; // the length of the data
		// 动态分配时需手动计算该变长数组的空间
		uint8_t data[0];
	} __anos_packed; // 2 bytes
	typedef struct ieee_80211_info_element_hdr ieee80211_info_elem_hdr_t;

	/**
	 * struct ieee80211_rate - bitrate definition
	 *
	 * This structure describes a bitrate that an 802.11 PHY can
	 * operate with. The two values @hw_value and @hw_value_short
	 * are only for driver use when pointers to this structure are
	 * passed around.
	 *
	 * @flags: rate-specific flags
	 * @bitrate: bitrate in units of 100 Kbps
	 * @hw_value: driver/hardware value for this rate
	 * @hw_value_short: driver/hardware value for this rate when
	 *	short preamble is used
	 */
	struct ieee80211_rate
	{
		uint32_t flags;
		uint16_t bitrate;
		uint16_t hw_value;
		uint16_t hw_value_short;
	};

	//--------------------------------------------------------------------------------
	/* //-----------------------------------------------------------------------------
	 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
	 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
	 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
	 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
	 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
	 * Create Date: 25-02-28 15:00:43
	 * File Name: anos80211def.h
	 * Module Name: ANOS MAC Define
	 * Target Devices: *
	 * Tool Versions: VScode
	 *
	 * Versions | Modify
	 * ------------------
	 * v-alpha  | 25-02-28
	 * ------------------
	 * Description:
	 * 802.11n-lite 裁剪协议栈宏定义
	 *
	 */
	//-----------------------------------------------------------------------------
	//---------------------------------------------------------------------------------

	/*-------------------------------------------------------*\
						802.11 PHY
	\*-------------------------------------------------------*/

#define IEEE_80211_PHY_HDR_LEN (16U)

	/**
	 * @brief 兼容802.11g的物理层控制信息结构
	 */
	typedef struct
	{
		uint32_t len_r_mcs;				   // {all-0, len(12bit), 1'b0, mcs(4bit)}
		uint8_t m_reserve[4];			   // 保留位
		uint8_t m_usrCtrl[8];			   // 用户自定义控制信息
	} __anos_packed ieee80211g_phy_ctrl_t; // 16Bytses

	/**
	 * @brief 兼容802.11n的物理层控制信息结构
	 * @note 兼容ht
	 */
	typedef struct
	{
		uint32_t len_flag_mcs;			   // {all-0, length(16bit), HT40_FLAG(1'b1), mcs(7bit)}
		uint8_t m_reserve[4];			   // 保留位
		uint8_t m_usrCtrl[8];			   // 用户自定义控制信息
	} __anos_packed ieee80211n_phy_ctrl_t; // 16Bytses

	/*-------------------------------------------------------*\
						802.11 MAC
	\*-------------------------------------------------------*/
	/**
	 * @brief 支持速率帧 sup_rates 相关
	 * Bit 0:Basic Rate 标志(1表示该速率是IBSS网络的基本必需速率)
	 * Bit 1-5:实际速率值(单位:0.5 Mbps)
	 * Bit 6-7:保留位(通常为0)
	 */
#define IEEE80211_1_2_BPSK_RATE (0x0C)	// 6 Mbps  (BPSK,   1/2)
#define IEEE80211_3_4_BPSK_RATE (0x12)	// 9 Mbps  (BPSK,   3/4)
#define IEEE80211_1_2_QPSK_RATE (0x18)	// 12Mbps  (QPSK,   1/2)
#define IEEE80211_3_4_QPSK_RATE (0x24)	// 18Mbps  (QPSK,   3/4)
#define IEEE80211_1_2_16QAM_RATE (0x30) // 24Mbps  (16-QAM, 1/2)
#define IEEE80211_3_4_16QAM_RATE (0x48) // 36Mbps  (16-QAM, 3/4)
#define IEEE80211_2_3_64QAM_RATE (0x60) // 48Mbps  (64-QAM, 2/3)
#define IEEE80211_3_4_64QAM_RATE (0x6C) // 54Mbps  (64-QAM, 3/4)
#define IEEE80211_IBSS_BASIC_RATE_SET_FLAG (0x01)


#define IEEE80211_ADDR_4_FILED_LENGTH (0x6)
#define IEEE80211_QOS_LENGTH (0x2)
#define IEEE80211_HT_CTRL_LENGTH (0x4)



	extern uint8_t default_sup_rates_arr[8];
	/**
	 * @brief 序列控制 Sequence Ctrl 相关
	 */

/*	*/ #define IEEE80211_SEQ_CTRL_FN_MASK 0x000F							 // 分片号(FN)掩码
/*	*/ #define IEEE80211_SEQ_CTRL_SN_MASK 0xFFF0							 // 序列号(SN)掩码
/*	*/ #define IEEE80211_SEQ_CTRL_FN_SHIFT 0								 // 分片号(FN)位移
/*	*/ #define IEEE80211_SEQ_CTRL_SN_SHIFT 4								 // 序列号(SN)位移
/*	*/ #define IEEE80211_SEQ_CTRL_SN_MODULO (IEEE80211_SEQ_CTRL_SN_MASK + 1) // 序列号(SN)求模值

/*	*/ #define ieee80211_seq_to_sn(seq_ctrl) (((uint16_t)(seq_ctrl) & IEEE80211_SEQ_CTRL_SN_MASK) >> IEEE80211_SEQ_CTRL_SN_SHIFT)								   // SEQ转化为SN
/*	*/ #define ieee80211_seq_to_fragment(seq_ctrl) ((uint8_t)((seq_ctrl) & IEEE80211_SEQ_CTRL_FN_MASK))															   // 获取分片号
/*	*/ #define ieee80211_set_seq(fn, sn) ((uint16_t)((((sn) << IEEE80211_SEQ_CTRL_SN_SHIFT) & IEEE80211_SEQ_CTRL_SN_MASK) || ((fn) & IEEE80211_SEQ_CTRL_FN_MASK))) // 设置序列控制(SEQ)

	/**
	 * @brief IEEE 802.11信息元素标识符(Element IDs)枚举
	 * @param e_ieee80211_eid_usr 本协议栈不使用 EID 参数区分方式
	 * @note 部分EID值保留或特定于厂商实现,参考IEEE 802.11标准
	 * 		本协议栈控制和管理帧结构较为固定,//!没有兼容完整的802.11n标准
	 * 		* 如果想要了解请参考本文件夹下的 80211 ID or Code Ref.txt 文件
	 */
	typedef enum ieee_80211_eid
	{
		e_ieee80211_eid_ssid = 0,
		e_ieee80211_eid_supp_rates = 1,
		e_ieee80211_eid_ibss_params = 6
	} ieee80211_eid_t;
	
	/**
	 * @brief IEEE 802.11原因码(Reason Code)枚举
	 * @param e_ieee80211_reason_unspecified 未指定原因,通用的未说明原因
	 * @param e_ieee80211_reason_prev_auth_not_valid 前次认证无效,之前的认证不再有效
	 * @param e_ieee80211_reason_deauth_leaving 去认证因离开,站点主动离开网络
	 * @note 原因码用于去认证(Deauthentication)和去关联(Disassociation)帧
	 * 		 参考IEEE 802.11标准
	 * 		 本协议栈控制和管理帧结构较为固定,//!没有兼容完整的802.11n标准
	 * 		 * 如果想要了解请参考本文件夹下的 80211 ID or Code Ref.txt 文件
	 */
	typedef enum ieee_80211_reason_code
	{
		e_ieee80211_reason_unspecified = 1,			// 未指定原因
		e_ieee80211_reason_prev_auth_not_valid = 2, // 前次认证无效
		e_ieee80211_reason_deauth_leaving = 3,		// 去认证因离开

		// ...
	} ieee80211_reason_code_t;

	/**
	 * @brief IEEE 802.11状态码(Status Code)枚举
	 * @param e_ieee80211_status_success 成功,表示操作(如关联或认证)成功完成
	 * @param e_ieee80211_status_unspecified_failure 未指定失败,表示发生通用但未具体说明原因的失败
	 * @param e_ieee80211_status_caps_unsupported 不支持的能力,表示站点请求的能力(如数据速率或模式)不被支持
	 * @param e_ieee80211_status_not_supported_auth_alg 不支持的认证算法,表示请求的认证算法(如WPA版本)不被支持
	 * @param e_ieee80211_status_unknown_auth_transaction 未知认证事务,表示认证事务序列号未知或不匹配
	 * @param e_ieee80211_status_challenge_fail 挑战失败,表示认证过程中的挑战响应验证失败
	 * @param e_ieee80211_status_auth_timeout 认证超时,表示认证过程未在规定时间内完成
	 * @param e_ieee80211_status_ap_unable_to_handle_new_sta AP无法处理新站点,表示接入点资源不足,无法接受更多站点
	 * @param e_ieee80211_status_fils_authentication_failure FILS认证失败,表示快速初始链路建立(FILS)认证未成功(802.11ai扩展)
	 * @param e_ieee80211_status_unknown_authentication_server 未知认证服务器,表示无法识别或联系认证服务器(802.11ai扩展)
	 * @param e_ieee80211_status_unknown_password_identifier 未知密码标识符,表示密码标识符无效或未识别(802.11ai扩展)
	 * @param e_ieee80211_status_sae_hash_to_element SAE哈希到元素失败,表示SAE(同步认证平等)协议中哈希到元素过程出错(802.11ai扩展)
	 * @param e_ieee80211_status_sae_pk SAE公钥失败,表示SAE协议中的公钥验证失败(802.11ai扩展)
	 * @return 无返回值,仅为枚举定义
	 * @note 状态码用于关联响应(Association Response) 重关联响应(Reassociation Response)等管理帧中,
	 *       用于指示操作的结果或失败原因.
	 *       - 参考IEEE 802.11标准定义的状态码表.
	 *       - 本协议栈的管理和控制帧结构较为固定,暂未完全兼容802.11n标准.
	 *       * 如果想要了解请参考本文件夹下的 80211 ID or Code Ref.txt 文件
	 */
	typedef enum
	{
		e_ieee80211_status_success = 0,						 // 成功
		e_ieee80211_status_unspecified_failure = 1,			 // 未指定失败
		e_ieee80211_status_caps_unsupported = 10,			 // 不支持的能力
		e_ieee80211_status_not_supported_auth_alg = 13,		 // 不支持的认证算法
		e_ieee80211_status_unknown_auth_transaction = 14,	 // 未知认证事务
		e_ieee80211_status_challenge_fail = 15,				 // 挑战失败
		e_ieee80211_status_auth_timeout = 16,				 // 认证超时
		e_ieee80211_status_ap_unable_to_handle_new_sta = 17, // AP无法处理新站点

		e_ieee80211_status_request_refused = 37,		   // 请求被拒绝 (这是一个通用拒绝, 可用于资源不足等情况)
		e_ieee80211_status_invalid_parameters = 38,		   // 请求包含无效参数
		e_ieee80211_status_qos_feature_not_supported = 53, // 对端STA不支持块确认(Block Ack)功能

		/* 802.11ai */
		e_ieee80211_status_fils_authentication_failure = 108,
		e_ieee80211_status_unknown_authentication_server = 109,
		e_ieee80211_status_unknown_password_identifier = 123,
		e_ieee80211_status_sae_hash_to_element = 126,
		e_ieee80211_status_sae_pk = 127

		// ...
	} ieee80211_status_code_t;

	/**
	 * @brief IEEE 802.11帧类型字段
	 * @param maintype 主类型,4位字段,指示帧的主要类别(如管理帧 控制帧 数据帧)
	 * @param subtype 子类型,4位字段,进一步细化主类型的具体帧类型(如Beacon RTS等)
	 * @note 未测试
	 */
	typedef struct
	{
		uint8_t maintype : 4;					// 主类型,4位
		uint8_t subtype : 4;					// 子类型,4位
	} __anos_packed ieee80211_frm_type_field_t; // 1 bytes

	/**
	 * @brief IEEE 802.11帧控制字段
	 * @param u 联合体,提供两种访问帧类型的方式
	 *        有效参数:
	 *        - \b frm_type: 完整8位帧类型字段(maintype和subtype的组合)
	 *        - \b frm_type_field: 分解为4位maintype和4位subtype的结构体
	 * @param tods To DS标志位,指示帧是否发送到分布系统(DS)
	 * @param fromds From DS标志位,指示帧是否来自分布系统(DS)
	 * @param more_fragments 更多分片标志位,指示是否还有后续分片
	 * @param retry 重传标志位,指示该帧是否为重传帧
	 * @param power_management 电源管理标志位,指示发送设备的电源状态
	 * @param more_data 更多数据标志位,指示发送方是否有更多数据待发送
	 * @param protected_frame 加密帧标志位,指示该帧是否经过加密保护
	 * @param order 顺序标志位,指示是否要求严格顺序处理
	 * @note 2 bytes
	 */
	typedef struct
	{
		union
		{
			uint8_t frm_type;						   // 完整帧类型,1字节
			ieee80211_frm_type_field_t frm_type_field; // 分解为主类型和子类型
		} u;
		uint8_t tods : 1;			  // To DS,1位
		uint8_t fromds : 1;			  // From DS,1位
		uint8_t more_fragments : 1;	  // 更多分片,1位
		uint8_t retry : 1;			  // 重传,1位
		uint8_t power_management : 1; // 电源管理,1位
		uint8_t more_data : 1;		  // 更多数据,1位
		uint8_t protected_frame : 1;  // 加密帧,1位
		uint8_t order : 1;			  // 顺序,1位
	} __anos_packed ieee80211_frm_ctrl_field_t;

/*	*/ #define ieee80211_frm_has_tods(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->tods)
/*	*/ #define ieee80211_frm_has_fromds(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->fromds)
/*	*/ #define ieee80211_frm_has_morefrags(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->more_fragments)
/*	*/ #define ieee80211_frm_has_retry(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->retry)
/*	*/ #define ieee80211_frm_has_power_mgmt(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->power_management)
/*	*/ #define ieee80211_frm_has_moredata(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->more_data)
/*	*/ #define ieee80211_frm_has_protected(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->protected_frame)
/*	*/ #define ieee80211_frm_has_order(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->order)

	/**
	 * @brief IEEE 802.11帧主类型枚举
	 * @param e_ieee80211_frm_maintype_management 管理帧主类型,用于网络管理和控制(如Beacon 认证等)
	 * @param e_ieee80211_frm_maintype_control 控制帧主类型,用于介质访问控制(如RTS CTS等)
	 * @param e_ieee80211_frm_maintype_data 数据帧主类型,用于传输用户数据
	 * @param e_ieee80211_frm_maintype_reserved 保留主类型,留给未来扩展
	 * @note
	 */
	typedef enum
	{
		e_ieee80211_frm_maintype_management = 0b0000, // 管理帧
		e_ieee80211_frm_maintype_control = 0b0100,	  // 控制帧
		e_ieee80211_frm_maintype_data = 0b1000,		  // 数据帧
		e_ieee80211_frm_maintype_reserved = 0b1100	  // 保留
	} ieee80211_frm_maintype_t;

	/**
	 * @brief IEEE 802.11帧类型枚举(主类型和子类型的组合)
	 * @param e_ieee80211_frm_type_probeRequest 探测请求帧,用于客户端扫描可用网络
	 * @param e_ieee80211_frm_type_probeResponse 探测响应帧,用于AP回复探测请求
	 * @param e_ieee80211_frm_type_beacon 信标帧,用于AP广播网络信息
	 * @param e_ieee80211_frm_type_authentication 认证帧,用于认证过程
	 * @param e_ieee80211_frm_type_deauthentication 去认证帧,用于终止认证状态
	 * @param e_ieee80211_frm_type_rts RTS帧(Request To Send),用于请求信道访问
	 * @param e_ieee80211_frm_type_cts CTS帧(Clear To Send),用于确认信道可用
	 * @param e_ieee80211_frm_type_ack ACK帧(Acknowledgment),用于确认数据接收
	 * @param e_ieee80211_frm_type_data 数据帧,用于传输用户数据
	 * @param e_ieee80211_frm_type_qosData QoS数据帧,支持服务质量的数据传输
	 * @param 关联相关过程本协议栈不支持
	 * @note
	 */
	typedef enum
	{
		e_ieee80211_frm_type_probeRequest = 0b01000000,		// 管理帧:探测请求
		e_ieee80211_frm_type_probeResponse = 0b01010000,	// 管理帧:探测响应
		e_ieee80211_frm_type_beacon = 0b10000000,			// 管理帧:信标
		e_ieee80211_frm_type_authentication = 0b10110000,	// 管理帧:认证
		e_ieee80211_frm_type_deauthentication = 0b11000000, // 管理帧:去认证

		e_ieee80211_frm_type_rts = 0b10110100, // 控制帧:RTS
		e_ieee80211_frm_type_cts = 0b11000100, // 控制帧:CTS
		e_ieee80211_frm_type_ack = 0b11010100, // 控制帧:ACK

		e_ieee80211_frm_type_data = 0b00001000,	   // 数据帧:普通数据
		e_ieee80211_frm_type_qosData = 0b10001000, // 数据帧:QoS数据

		e_ieee80211_frm_type_cat_action = 0b11101100, // CAT管理帧:无需确认的功能帧
		e_ieee80211_frm_type_cat_bar = 0b10001100,	  // CAT控制帧:块确认请求(BAR)
		e_ieee80211_frm_type_cat_ba = 0b10011100	  // CAT控制帧:块确认(BA)
												  // ...
	} ieee80211_frame_type_t;

/*	*/ #define ieee80211_frm_is_mgmt(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type_field.maintype == e_ieee80211_frm_maintype_management)
/*	*/ #define ieee80211_frm_is_ctrl(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type_field.maintype == e_ieee80211_frm_maintype_control)
/*	*/ #define ieee80211_frm_is_data(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type_field.maintype == e_ieee80211_frm_maintype_data)

/*	*/ #define ieee80211_frm_is_probe_req(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_probeRequest)
/*	*/ #define ieee80211_frm_is_probe_resp(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_probeResponse)
/*	*/ #define ieee80211_frm_is_beacon(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_beacon)
/*	*/ #define ieee80211_frm_is_auth(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_authentication)
/*	*/ #define ieee80211_frm_is_deauth(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_deauthentication)
/*	*/ #define ieee80211_frm_is_rts(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_rts)
/*	*/ #define ieee80211_frm_is_cts(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_cts)
/*	*/ #define ieee80211_frm_is_ack(f_frmCtrl_ptr) ((f_frmCtrl_ptr)->u.frm_type == e_ieee80211_frm_type_ack)

	/**
	 * @brief 802.11 MAC 帧头结构
	 * @param m_frmCtrl 帧控制字段,包含帧的类型(如管理 控制 数据) 子类型 协议版本等信息
	 * @param m_duration_id 持续时间/连接ID,在数据和管理帧中表示帧的持续时间,在控制帧中可能用作连接ID
	 * @param m_addr_1 地址1,通常是接收地址(RA),根据帧类型含义可能不同
	 * @param m_addr_2 地址2,通常是发送地址(TA),根据帧类型含义可能不同
	 * @param m_addr_3 地址3,根据帧类型可能是BSSID 源地址(SA)或目标地址(DA)
	 * @param m_seqCtrl 序列控制字段,包含帧的序列号和分段号,用于重传和重组
	 * @param m_addr_4 地址4,在特定帧类型(如无线桥接)中用于扩展地址字段
	 * @param m_qosCtrl QoS控制字段,用于QoS数据帧,包含流量ID(TID)和确认策略等信息
	 * @param m_htCtrl HT控制字段,用于高吞吐量(HT)帧,包含HT相关的控制信息
	 */
	typedef struct
	{
		ieee80211_frm_ctrl_field_t m_frmCtrl;	// 帧控制字段,2字节
		uint16_t m_duration_id;					// 持续时间/连接ID,2字节
		uint8_t m_addr_1[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 地址1,6字节
		uint8_t m_addr_2[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 地址2,6字节
		uint8_t m_addr_3[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 地址3,6字节
		uint16_t m_seqCtrl;						// 序列控制,2字节
		uint8_t m_addr_4[ANOS_HIGH_MAC_ADDR_MAXLEN]; // 地址4,6字节
		uint16_t m_qosCtrl;						// QoS控制,2字节
		uint32_t m_htCtrl;						// HT控制,4字节

	} __anos_align(2) ieee80211_mac_hdr_t; // 总共36字节

#define ieee80211_is_frag(ieee80211_mac_hdr_ptr) (ieee80211_has_morefrags((ieee80211_mac_hdr_ptr)->m_frmCtrl) || ((ieee80211_mac_hdr_ptr)->seq_ctrl & IEEE80211_SCTL_FRAG))
#define IEEE80211_MAC_HDR_LEN sizeof(ieee80211_mac_hdr_t)

	/*-------------------------*\
	  802.11 MAC Station Structs
	\*-------------------------*/

	/**
	 * @brief IEEE 802.11 站点接入状态枚举
	 *
	 * 该枚举定义了站点(STA)在接入 IEEE 802.11 无线网络过程中的各种状态.
	 * 这些状态反映了站点从不存在到完全连接并加入网络的逐步过程.
	 * 状态的顺序从低到高,依次表示接入网络的阶段.
	 *
	 * @param e_ieee80211_accessState_notexist 站点不存在,通常作为初始或移除时的状态 (必要)
	 * @param e_ieee80211_accessState_detecting 站点正在检测网络,扫描阶段 (必要)
	 * @param e_ieee80211_accessState_detected 站点已检测到网络,确认存在可用网络 (必要)
	 * @param e_ieee80211_accessState_synchronizing 站点正在与网络同步时间 (必要)
	 * @param e_ieee80211_accessState_synchronized 站点已完成时间同步 (必要)
	 * @param e_ieee80211_accessState_authenticating 站点正在与网络认证 (必要)
	 * @param e_ieee80211_accessState_authenticated 站点已完成认证 (必要)
	 * @param 关联相关过程本协议栈不支持
	 * @note 这些状态的顺序对逻辑实现有重要意义,建议保持定义顺序关联
	 * 		相关的过程是可以省略的,对本协议栈来说只要认证成功就可以通信
	 */
	typedef enum
	{
		e_ieee80211_accessState_notExist = -1,
		e_ieee80211_accessState_detecting,
		e_ieee80211_accessState_detected,
		e_ieee80211_accessState_synchronizing,
		e_ieee80211_accessState_synchronized,
		e_ieee80211_accessState_authenticating,
		e_ieee80211_accessState_authenticated

	} ieee80211_access_state_t;

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS80211DEF_H_PROTECT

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
