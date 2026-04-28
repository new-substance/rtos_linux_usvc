/*---------------------------*\
			Include
\*---------------------------*/
#include "arp.h"
#include "ipv6.h"
#include "anospktd.h"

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

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        閺堝鏅ラ崣鍌涙殶:
	 *        - \b XXX
	 * @return None
	 * @note 閺堫亝绁寸拠锟�
	 */
	arp_entry_t g_arp_entry[ARP_ENTRY_SIZE];

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/
	// static nos_pbuf_t* arp_output(nos_pbuf_t* pbuf_ptr,nos_netdev_t* netdev_ptr);
	static anos_pktd_t *build_arp_req(ipv6_addr_t src_ip_addr,
									  uint8_t *src_mac_addr,
									  ipv6_addr_t dest_ip_addr);
	static anos_pktd_t *build_arp_resp(ipv6_addr_t src_ip_addr,
									   uint8_t *src_mac_addr,
									   ipv6_addr_t dest_ip_addr,
									   uint8_t *dest_mac_addr);
	// static void arp_timer();
	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

#ifdef __cplusplus
}
#endif // Compatible C++

// need
void arp_entry_init()
{
	int i;
	for (i = 0; i < ARP_ENTRY_SIZE; ++i)
	{
		memset(g_arp_entry[i].mac_addr, 0x00, ANOS_HIGH_MAC_ADDR_MAXLEN);
		//    g_arp_entry[i].ip_addr  = 0;
		ipv6_addr_set_zero(&g_arp_entry[i].ip_addr);

		anos_list_init(&g_arp_entry[i].pending_packet);
		g_arp_entry[i].time = 0;
		g_arp_entry[i].state = ARP_STATE_EMPTY;
	}
}

// void arp_entry_update(ipv6_addr_t next_ip_addr, uint8_t *mac_addr_ptr, uint16_t flag, uint16_t arp_type)
// {
// 	int16_t i = 0;

// 	switch (flag)
// 	{
// 	case ARP_FLAG_TRY:
// 		if (ipv6_addr_isany_val(&(g_arp_entry[ARP_ENTRY_SIZE - 1].ip_addr)) || arp_entry_search_ipaddr(next_ip_addr) < 0)
// 		{
// 			return;
// 		}
// 		else
// 		{
// 			i = arp_entry_search_ipaddr(next_ip_addr);
// 			memcpy(g_arp_entry[i].mac_addr, mac_addr_ptr, ANOS_HIGH_MAC_ADDR_MAXLEN);
// 			g_arp_entry[i].time = 0;
// 			// nos_dl_list_head_init(g_arp_entry[i].pending_packet);
// 			g_arp_entry[i].state = ARP_STATE_EMPTY;
// 		}
// 		break;
// 	case ARP_FLAG_MUST:
// 		if (arp_entry_search_ipaddr(next_ip_addr) >= 0)
// 		{
// 			i = arp_entry_search_ipaddr(next_ip_addr);
// 			memcpy(g_arp_entry[i].mac_addr, mac_addr_ptr, ANOS_HIGH_MAC_ADDR_MAXLEN);
// 			g_arp_entry[i].time = 0;
// 			// nos_dl_list_head_init(g_arp_entry[i].pending_packet);
// 		}
// 		else // 婵犵數濮烽弫鍛婃叏閻戣棄鏋侀柛娑橈攻閸欏繘鏌ｉ幋锝嗩棄闁哄绶氶弻鐔兼⒒鐎靛壊妲紒鎯у⒔缁垳鎹㈠☉銏犵闁绘劕鐏氶崳褏绱撴担绋款暢闁稿鍊濆璇测槈閵忕姈銊︺亜閺冨倸甯舵い顐熸櫇缁辨挻绗熸繝鍐伓闂備礁澹婇崑鍡涘窗閹捐泛濮柨鐔剁矙濮婂宕掑鍗烆杸缂備礁顑嗙敮锟犲极瀹ュ绫嶉柛顐ゅ枔閸橀箖姊洪崫鍕垫Ъ婵炲娲樼粋鎺楀閵堝棛鍘梺绯曞墲閿氱紒妤佸笚閵囧嫰顢曢敐鍥╃杽闂佽鍠楅悷鈺呫€佸Δ鍛櫢濞寸姴顑愰弫鍌炴煕椤愶絾绀冮柣鎾跺枛楠炴牕菐椤掆偓閿熷鍊曢…鍥箛椤撶姷顔曢梺鍛婄懃椤﹂亶鎯岀€ｎ喗鐓欏〒姘仢婵′粙鏌曢崼顒傜М鐎规洘锕㈡俊鍛婃償椤栨粎鏆ら梺鍝勭灱閸犳牠骞冭瀹曞ジ鎮㈤崫鍕缂傚倸鍊烽懗鑸垫叏閸偆绠惧┑鐘叉搐閽冪喖鏌ｉ弮鍌氱殤闁瑰嘲鍢查埥澶娾枎濡厧濮虹紓鍌欒兌婵潧顫濋妸褎顫曢柟鐑樻尰婵挳鎮峰▎蹇擃仼闁哥偛顦埞鎴︻敊绾嘲濮涚紓渚囧櫘閸ㄥ爼鐛箛娑樺窛闁哄鍨跺畵宥咁渻閵堝棙灏甸柛鐘虫礀椤曪綁骞橀瑙ｆ嫽婵炶揪绲介幉锟犲疮閻愮儤鐓涢悘鐐额嚙婵倿鏌熼姘辩劯鐎规洘甯掗～婵囨綇閵婏富鍟庡┑鐘垫暩閸嬫稑螣婵犲啰顩叉繝濠傜墛閳锋帗銇勯弽顐沪闁稿﹦鏁婚弻銊モ攽閸℃侗鈧鏌＄€ｎ剙鏋涢柡灞界Ч閺屻劎鈧綆浜炴导灞解攽椤旂》宸ユい顓炲槻閻ｇ兘鎮℃惔顔藉兊濡炪倖鎸鹃崰鎾广亹鐎ｎ偆绡€缁炬澘顦辩壕鍧楁煣韫囨捇鍙勭€规洘婢樿灃闁告劏鏅涙惔濠傗攽閻樼粯娑фい鎴濇嚇閿濈偤宕ㄧ€涙鍘撳銈嗘尪閸╁嫰寮堕崫鍔界懓饪版惔婵嬪仐闂佹悶鍔戠粻鏍极閸愵喖纾兼慨妯哄船閿熺晫鍋涢—鍐Χ閸℃鍤嬮梺鍦厴椤ユ挾妲愰幒妤佹櫢濞寸姴顑呯粈鍐┿亜閺冨倹娅曢柛妯绘崌濮婃椽鎳￠妶鍛亞闂佺硶鏅涘ú锔剧矉閹烘绠抽柡鍐ㄥ€婚敍婊堟⒑闂堟侗鐒鹃柛搴㈡そ閹繝宕楅崗鐓庡伎婵犵數濮撮幊蹇涱敂閻樼粯鐓欏┑鍌氼槸娴滄繈鏌熼娑欘棃闁搞劑绠栭幖褰掝敃閿濆骸鏁奸梻鍌氬€峰ù鍥綖婢跺簺浜归柛鎰靛枛缁犵儤绻濇繝鍌涘櫤妞ゎ偅娲熼弻鐔兼倻濮楀棙鐣烽梺鍝勬噺閹倿寮婚妶澶婄畳闁圭儤鍨垫慨搴ｇ磽娴ｇǹ顣抽柛瀣洴閸╃偤骞嬮敂钘夆偓鐑芥⒒閸喓鈼ュ瑙勬礀椤啴濡舵惔鈥茬盎缂備礁顦遍幊鎾伙綖韫囨稒鎯為悷娆忓閺嬪倿姊洪崨濠冨闁稿瀚幈銊╁閵忋垻锛滈梺鍛婃寙閸℃﹩鈧姊洪崨濠勬嚂闁归鍏樺铏圭矙閸栤€充紣闂佸鏉垮缂佸矁椴哥换婵嬪炊閵娿儻鎷烽柨瀣ㄤ簻闊洦鎸搁鐢告煙妞嬪骸鍘寸€殿喕绮欓 姗€鎮欏▓鍨暪婵犲痉鏉库偓褏寰婃禒瀣柈闁绘绮弲鎼佹煛閸屾ê鈧鎮鹃悽纰夋嫹鐟欏嫭绀€闁靛牆鎲℃穱濠囨倻閺傘倗绋忓銈嗘濡嫰顢旈崼鏇熲拺闁圭ǹ瀛╃粈鈧梺绋匡工閹诧繝宕曢锔解拻濞达絽鎽滈弸鍐╀繆濡炵厧濮傞柟铏殜閹虫粓妫冨☉鍗炴闂佽鍑界紞鍡涘窗濡ゅ懎鐓曢柟杈鹃檮閻撶姵绻涢弶鎴剱闁哄缍婇弻鐔煎礄閵堝洨鐦堥梺鍝勬湰閻╊垶鐛Ο纭锋嫹闂堟稒鍟為柛鎺撶☉铻栭柣姗€娼ф禒婊勩亜閿旂偓鏆鐐插暣閹粓鎸婃径宀婂悑闂備焦鍎冲ù姘跺磻閸涙潙绾ч柟闂寸劍閳锋帒霉閿濆牊顏犻悽顖涚洴閺屻劌顫濋婵堢畾濡炪倖鐗楅悢顒勭叕椤掑嫭鐓欐い鏇炴缁♀偓濡炪們鍨洪敃銏ゅ箖閳哄懏鍋ㄧ痪鏉款槺鎼村﹦绱撻崒姘偓鎼佸磹閻戣姤鍊块柨鏇炲€甸敓鏂ょ畵瀹曞爼鍩￠崘褏鐟濋梻浣虹帛閸旀銆傞鈧獮蹇旑槹鎼淬垹鏋傞梺鍛婃处閸撴盯藝閵娿儺娓婚柕鍫濆暙婵″ジ鏌熼搹顐ｅ磳闁诡喗锕㈤獮鎺懳旀担鍙夊缂傚倷绀侀鍫濃枖閺囩姷涓嶉柟鎯板Г閻撴洘淇婇婊冃㈡繛灞傚€曟晥闁告瑥顦禍婊堟煙閺夊灝顣抽柟顔垮亹缁辨帡鎮╅懡銈囨毇閻庢鍠栭悥鐓庣暦閻撳簶鏀介柛鈥崇箲鐎垫牠姊绘担绛嬪殐闁哥姵鐗犲畷銉р偓锝庡枛妗呴梺鍛婃处閸ㄥジ寮崶顒佺厽闁规壆澧楀☉褔鏌嶉鍫滄喚婵﹥妞介幃鐑藉箥椤旂偓娈梻浣规偠閸斿繐鈻嶉敐鍥у灊妞ゆ挶鍨洪崑鍕煕韫囨挸鎮戞繛鍛灪缁绘稓鈧數枪瀛濆銈嗗灥閹虫﹢骞忛幋锔藉亜闁告縿鍎抽鏇㈡⒑閻熸壆鎽犻柣鐔村劦閹﹢鍩￠崘顏嗭紲闂佺粯锚閸熷潡鍩㈤弴銏＄厸鐎光偓閿熶粙宕伴弽顓犲祦闁糕剝鍑瑰Σ濠氭⒑閸濆嫭顥滅€规洦鍓熼崺鐐哄箣閿旂粯鏅╅梺绋跨箰閸氬宕伴幇顔剧＝濞达絼绮欓崫娲煙缁嬫鐓兼鐐茬箻瀹曘劎鈧稒蓱閸庮亪姊洪懡銈呮瀾濠㈢懓妫濋 鏇熺附閸涘ň鎷绘繛杈剧秬椤宕戦悩缁樼厱闁哄倽娉曢悞鎼佹煙椤旂煫顏堝煘閹寸媴鎷烽敐搴′簻濞寸姴銈稿铏圭磼濡櫣浼囧┑鈽嗗亜鐎氫即寮荤€ｎ喖鐐婃い鎺嶈兌閸樻悂姊洪幖鐐插姉闁哄懏鐩鍛婃償閵婏妇鍙嗛梺缁樻⒒閸庛倕鈻嶉弴銏＄厱闊洦妫戦懓璺ㄢ偓娈垮枛椤兘骞冮姀顫剨濞达絽婀辨禍鏍⒒娴ｇǹ顥忛柣鎾崇墦瀹曟澘螖閸涱喖浠у銈嗘⒒閺咁偆绮绘ィ鍐╁€甸柣銏☆問閻掗箖鎮介婵嗙厫缂佺粯绋撻幏鐘侯槻妞も晩鍓熼弻鐔肩嵁閸喚浠奸梺瀹犳椤﹀灚鎱ㄩ敓浠嬫煟濡椿鍟忛柛姘嚇濮婄粯鎷呴搹鐟扮闂佸憡姊瑰ú鐔煎箖濞差亜惟闁宠桨鑳堕敍鐔兼煙閸忚偐鏆橀柛銊ㄥ吹缁粯銈ｉ崘鈺佲偓鍨箾閹寸偟鎳愰柣鎺嶇矙閺岋綁顢橀悙鐢靛姱闂佸搫鏈粙鎾绘晸閺傘倗绁烽柛鏂跨焸閺佹捇鎳為妷褏鐣甸梺浼欑到閸㈣尙鍙呭銈呯箰閹冲酣鏁撻悾灞藉幋闁哄本绋戦埞鎴﹀幢濡ゅ﹣鎮ｉ梻浣告憸閸嬫垿宕濆畝鍕ㄢ偓鏃堝礃椤斿槈褔鏌涢埄鍏狀亪寮冲Δ鍛拺闁告縿鍎卞瓭闂備礁搴滅徊浠嬫偩瀹勯偊鐓ラ柛顐亝閺咃綁姊洪棃娑氱畾婵＄嫏鍥х婵炲樊浜濋埛鎴︽煕濞戞﹫鍔熼柍钘夘樀閺屻劑寮村Ο鐚存嫹濡ゅ啫鍨濇い鎾濡嫰姊洪崫鍕拱闁烩晩鍨伴锝夘敆閸屾稑纾梺闈浨归崕鐢稿船閸洘鈷掗柛灞捐壘閿熻姤鎮傚畷鎰暋閹冲﹤缍婂畷鎯邦槾闁哄棴绠撻弻锝夊閵忊晝鍔哥紒鐐劤椤兘寮婚敐澶婄疀妞ゆ棁濮ゅВ鍕⒑濞茶骞楅柣鐔叉櫊閹繝顢曢敃鈧悙濠囨煏婵炑嶆嫹婵℃彃鐗忕槐鎾寸瑹婵犲啫顏跺┑鐘灱閸╂牠宕濋弽顓熷亗婵炲棙鎸哥痪褔鏌涢锝囩畵闁抽攱妫冮弻锝夋晲閸儱鎽靛┑鐐跺椤曆囧煘閹寸媴鎷烽敐搴′簮闁归攱妞介弻锝夋偐閸忓懓鍩呴梺鍛婃煥閼活垶鍩㈠澶婄疀闁绘鐗忛崢鐢告⒑閸涘﹤鐏熼柛濠冪墱閿熻姤鐔幏锟� i
// 		{
// 			i = arp_entry_creat();
// 			g_arp_entry[i].ip_addr = next_ip_addr;
// 			memcpy(g_arp_entry[i].mac_addr, mac_addr_ptr, ANOS_HIGH_MAC_ADDR_MAXLEN);
// 			g_arp_entry[i].time = 0;
// 			// nos_dl_list_head_init(g_arp_entry[i].pending_packet);
// 		}

// 		switch (arp_type)
// 		{
// 		case ARP_TYPE_PENDING:
// 			g_arp_entry[i].state = ARP_STATE_PENDING;
// 			break;

// 		case ARP_TYPE_EMPTY:
// 			g_arp_entry[i].state = ARP_STATE_EMPTY;
// 			break;

// 		case ARP_TYPE_STABLE:
// 			g_arp_entry[i].state = ARP_STATE_STABLE;
// 			break;

// 			// case ARP_TYPE_RESP:
// 			//   g_arp_entry[i].state = ARP_STATE_STABLE;
// 			//   //闂傚倸鍊搁崐鎼佸磹閹间礁纾归柟闂寸绾惧綊鏌ｉ幋锝呅撻柛銈呭閺屾盯顢曢敐鍡欙紭闂佽法鍠愰崹婵嬫倿閿旂偓宕叉繝闈涱儏绾惧吋淇婇妶鍕厡濞存粍鐟︾换婵嬫偨闂堟稐娌梺鍓茬厛閸ㄨ泛鐣烽悷鎳婃椽顢旈崟顓熺叄婵犵數濞€濞佳囶敄閸℃稒鍋傞煫鍥ㄦ惄閻斿棝鎮归崶锝忔嫹瀹曞洣鍝楃紓鍌欑椤﹂亶寮幖浣规櫢闁兼亽鍎存竟妯肩磽瀹ュ拑韬€殿喛顕ч埥澶愬煑閳哄瀚归柨鏇炲€哥粻锝嗙節闂堟稒鍣介柛鎴濇贡缁辨捇宕掑▎鎴犵摌闂佸綊顥撻崗姗€寮诲☉銏犵疀闁靛⿵闄勯悵鏍磽娴ｅ搫孝濠⒀傜矙閹偓妞ゅ繐鐗嗙痪褔鏌涢…鎴濇灓缂佸鍣ｅ缁樼瑹閸パ冨闂佹悶鍔岄悥鐓庮嚕婵犳碍鍋勭痪鎷岄哺閺呪晠姊虹紒妯诲碍缂併劌鐖奸獮鎰板礃閳哄啰顔曢柣搴ｆ暩椤牓顢撻幘鍓佺＜闁绘ǹ娅曠亸顓㈡煟閿濆懎妲绘い顓滃姂瀹曢亶鍩￠崒鍌や簼缁绘繈鎮介棃娑楃捕闂佺粯顨呴敃顏堢嵁閸愵喖纾兼慨妯哄悑缂嶅海绱撻崒娆戝妽閽冨崬鈹戦娑欏唉闁哄本绋戦埥澶婎潨閸繀绱ｉ梻浣告惈濡鎮ч幘鎰佹綎闁惧繐婀辩壕鍏兼叏濡も偓濡瑩鎮惧畡鎵虫斀闁绘劘娉涢惃娲煕閻樺磭澧甸柟顔诲嵆椤㈡瑩鎮惧畝鈧惁鍫ユ⒑閸涘﹤濮€闁哄懏鐩畷婵嬪川鐎涙ǚ鎷洪梻鍌氱墛缁嬫挻鏅堕弴銏＄厱闁绘柨寮跺▍鍛村极閸喍绻嗛柕鍫濇噺閸ｆ椽鏌嶉柨瀣仼缂佽鲸甯為敓鏂ょ秵閸樼晫娑甸崼鏇熺厽闊洦绋愰幉楣冩煛鐏炲墽銆掗柨鐔告灮缂嶅棝宕滃▎鎰浄闂侇剙绉甸悡娆愩亜閺冣偓閸庤櫕绂掗敂鍓х＜缂備焦顭囩粻鎾淬亜椤愶絿绠炴い銏★耿閹晠骞撻幒鎾圭发闂傚倸鍊搁崐鐑芥嚄閸撲礁鍨濇い鏍嚔濞差亜鍐€妞ゆ挾鍋熼敍娆撴⒑闂堚晛鐦滈柛娆忕箻楠炲繐鐣￠柇锔藉兊闂佺粯鍔﹂崜娆擃敂閿燂拷
// 			//   break;

// 		default:
// 			break;
// 		}

// 		break;

// 	default:
// 		break;
// 	}
// }

// need
int16_t arp_entry_creat()
{
	int16_t i = 0;
	int16_t a = 0;
	int16_t time = 0;

	for (i = 0; i < ARP_ENTRY_SIZE; ++i)
	{
		if (ipv6_addr_isany_val(&(g_arp_entry[i].ip_addr)))
		{
			return i;
		}
	}

	for (i = 0; i < ARP_ENTRY_SIZE; ++i)
	{
		if (g_arp_entry[i].time >= time)
		{
			a = i;
			time = g_arp_entry[i].time;
		}
	}
	arp_free_entry(a);

	return a;
}

// need
void arp_free_entry(int16_t i)
{
	// nos_pbuf_t* pbuf_ptr

	memset(g_arp_entry[i].mac_addr, 0x00, ANOS_HIGH_MAC_ADDR_MAXLEN);
	ipv6_addr_set_zero(&g_arp_entry[i].ip_addr);
	//  g_arp_entry[i].ip_addr  = 0;

	// 闂傚倸鍊搁崐鎼佸磹閹间礁纾归柟闂寸绾惧綊鏌ｉ幋锝呅撻柛銈呭閺屾盯顢曢敐鍡欙紭闂佽法鍠愰崹婵嬫倿閿旂偓宕叉繝闈涱儏绾惧吋淇婇妶鍕厡濞存粍鐟︾换婵嬫偨闂堟稐娌梺鍓茬厛閸ㄨ泛鐣烽悷鎳婃椽顢旈崟顓熺叄婵犵數濞€濞佳囶敄閸℃稒鍋傞煫鍥ㄦ惄閻斿棝鎮归崶锝忔嫹瀹曞洣鍝楃紓鍌欑椤﹂亶寮幖浣规櫢闁兼亽鍎存竟妯肩磽瀹ュ拑韬€殿喛顕ч埥澶愬煑閳哄瀚归柨鏇炲€哥粻锝嗙節闂堟稒鍣介柛鎴濇贡缁辨捇宕掑▎鎴犵摌闂佸綊顥撻崗姗€寮诲☉銏犵疀闁靛⿵闄勯悵鏍磽娴ｅ搫孝濠⒀傜矙閹偓妞ゅ繐鐗嗙痪褔鏌涢…鎴濇灓缂佸鍣ｅ缁樼瑹閸パ冨闂佹悶鍔岄悥鐓庮嚕婵犳碍鍋勭痪鎷岄哺閺呪晠姊虹紒妯诲碍缂併劌鐖奸獮鎰板礃閳哄啰顔曢柣搴ｆ暩椤牓顢撻幘鍓佺＜闁绘ǹ娅曠亸顓㈡煟閿濆懎妲绘い顓滃姂瀹曢亶鍩￠崒鍌や簼缁绘繈鎮介棃娑楃捕闂佺粯顨呴敃顏堢嵁閸愵喖纾兼慨妯哄悑缂嶅海绱撻崒娆戝妽閽冨崬鈹戦娑欏唉闁哄本绋戦埥澶婎潨閸繀绱ｉ梻浣告惈濡鎮ч幘鎰佹綎闁惧繐婀辩壕鍏兼叏濡も偓濡瑩鎮惧畡鎵虫斀闁绘劘娉涢惃娲煕閻樺磭澧甸柟顔诲嵆椤㈡瑩鎮惧畝鈧惁鍫ユ⒑缁嬭儻顫﹂柛濠冪墪椤曟瑥煤椤忓應鎷洪柣鐘充航閸斿矂寮稿▎鎰箚妞ゆ劑鍨归顓㈡煙椤旇棄鍔ら柣锝忕節楠炲繘寮敓钘壩涢崘顔兼瀬闁规儳顕々鐑芥倵閿濆懎顣崇紒瀣箰閳规垿鎮╃拠褍浼愰梺缁橆殔閿曨亜顕ｉ懠顒傜煓婵☆偊娼х紞濠囧箖閳轰緡鍟呮い鏃傚帶婢瑰牓姊绘担鑺ヮ棄闁哥喍鍗冲畷浼村冀椤撶偟鐣哄┑顔筋殣閹风兘鏌熼鐣屾噰妤犵偞鎹囬獮鎺楀幢濡櫣妲虹紓鍌氬€搁崐椋庢媼閹绘崹锝夊礋椤栨氨顔嗛梺缁樺灱婵倝鍩涢幒鎳ㄥ綊鏁愰崨顔兼殘闂佸摜鍠撻崑銈夊蓟濞戙垹妫橀悹鎭掑妿椤旀帡鎮楀▓鍨灍鐟滄澘鍟撮垾锕傚Ω閳轰胶顦ㄩ梺鍛婃寙閸愨晜姣勯梻鍌氬€风粈浣革耿闁秴纾块柕鍫濐槶閿熻棄鍟村畷鍗炩槈濡厧骞堥梻浣侯攰閹活亪姊介崟顖涘亗婵炲棙鍨圭壕濂告倵閿濆骸浜滄い鏇熺矒閺岀喖鎯傞崫銉滈梺鍝勮嫰缁夊綊骞愭繝鍐ㄧ窞婵☆垳鍎甸弸鍛存⒒娴ｅ憡鎯堥柣顓烆槺瀵板﹪宕愰悢杞扮胺闂傚倷娴囧▔鏇㈠窗瀹ュ洤鍨濇繛鍡樻尵瀹撲礁鈹戦悩鍙夋悙缂佺姵绋掗妵鍕籍閸屾艾浠橀梺璇茬箰閿曘倝鈥旈崘顔嘉ч柛鈩兠弳妤呮⒑閸濄儱孝婵炴潙鍢查埢搴ㄥ閵堝棗鈧兘鏌ｉ幋鐏活亪鏁撻悾灞炬毈闁哄被鍔岄埞鎴﹀幢濞戞唻鎷峰Δ鈧湁婵犲﹤瀚峰▓鏇㈡煙娓氬灝濡兼い顐ｇ矒瀹曞ジ濮€閵忊剝顔撳┑鐘愁問閸犳牠鏁冮妷銉富濞寸姴顑囧畵渚€鏌″搴″箺闁稿﹦鍏橀弻鐔虹磼濡櫣鐟ㄩ柤鍙夌墬缁绘繈鎮介棃娑楃捕闂佸鏉垮闁告帗甯楅幆鏃堝Ω閵夛拷;闂備胶绮弻銊╁箹椤愶箑鍨傛繝闈涱儐閻撴盯鏌涢弴銊ヤ簽缂佺姷鍋涢湁婵犲﹤鍟扮粔娲煛瀹€鈧崰鏍箖濠婂吘鐔烘嫚閸欏顔傞梻鍌欑閹诧繝鏁冮姀锛勵洸閻犺桨璀﹀鏍ㄧ箾瀹割喕绨奸柛瀣剁節濮婃椽顢橀妸褏鏆犲┑鐐茬墣閸╂牜鎹㈠┑鍡忔灁闁割煈鍠楅悘宥夋⒑閻熺増鍟炲┑鐐诧躬楠炲啫螖閸涱喚鍙嗛柣搴岛閺呮繄绮诲鑸碘拺缂備焦锚婵箑霉濠婂嫮鐭掗柡浣规崌閹崇偤濡烽妷褌绱濋柣搴ゎ潐濞叉粓骞婇幘璺哄疾婵＄偑鍊曠换鎰偓姘煎墴閹顢橀姀鈾€鎷洪梺鍛婄☉閿曘儳浜搁锔界厾闁告劘灏欓崺锝夋煙椤栨碍婀扮€垫澘瀚伴獮鍥敇閻樻彃绠ラ梻鍌欒兌缁垶宕归崼鏇熸櫇闁宠桨璁查弸鏃堟煛閸ャ儱鐏柣鎾寸洴閺屾稑鈽夐崡鐐寸亾闂佸憡鐟遍幏鐑芥⒒娴ｅ憡鎯堥柡鍫墴閹嫰顢涘☉妤冪畾闂佺粯鍨煎Λ鍕綖閸涘瓨鐓冮柍杞扮閺嗙喓鎲搁弶鎸庡殗婵﹦绮幏鍛驳鐎ｎ亝顔勫┑掳鍊楁慨瀵告崲閹烘埈鍤楀┑鐘叉搐缁€鍫㈡喐鎼达紕鏆﹂柛娆忣槺缁♀偓闂傚倸鐗婃笟妤呭磿閹邦厹浜滈柕澶堝劤婢ф稓绱掔紒妯兼创妤犵偛顑夐幃婊堝炊瑜嶈ぐ鍡涙⒒娴ｅ摜绉烘い銉︽崌瀹曟顫滈敓浠嬬嵁閹邦厾绡€闁告劦浜炶ぐ楣冩⒑閸愬弶鎯堥柛濠咁嚙鐓ら悗鐢告交閹烽鎲撮崟顒傤槶闂佸摜濮甸悧鐘诲Υ娴ｇ硶妲堟慨妤€妫欓崓鐢告⒑鐟欏嫬绲绘い鎴濇喘瀹曘儵鎮烽幍铏杸闂佺粯蓱閸撴岸宕箛娑欑厱闁绘ɑ鍓氬▓婊堟煛娴ｇǹ鏆ｉ柛鈺嬬節瀹曘劑顢橀悙韫喚闂傚倷绀侀崥瀣娴犲纾块柟璺侯潟閿熻棄鎳樺濠氬Ψ閿旀儳甯鹃梻浣稿閸嬪懐鎹㈤崘顔㈠鈻庨幋鐘碉紲闁荤姴娲ゅ鍫曀夐悙鐑樼厪闁搞儜鍐句純閻庢鍠曠划娆愪繆濮濆矈妾ㄩ梺鍝勬４缁绘繈寮婚敐澶嬪亹闁告劖褰冭〖缂傚倷鑳剁划顖滄崲閸繍鍤曞┑鐘崇閺呮彃顭跨捄渚剰濞存粍绮撳娲川婵犲嫮绱伴梺绋垮婵炲﹪骞冮崸妤€绀嬫い鏍ㄧ▓閹锋椽鏌ｉ悩鍙夌闁跨喎鈧喐鐝柣蹇撶Т椤啴濡堕崘銊ヮ瀳闂佹寧娲︽禍顏堟偘椤曗偓瀹曟﹢鍩￠崘鐐カ闂佽鍑界紞鍡樼濠婂牊鍊垫い鎾跺剱濞撳鏌曢崼婵囶棞濠殿噯绠撻弻娑氣偓锝庝簻閿熻棄娼￠悰顔锯偓锝庡亽濡插綊骞栨潏鍓ф偧闁挎稒绻堝铏圭矙閹稿孩鎷遍梺鑽ゅ暀閸パ咁槷閻庡箍鍎遍ˇ浼存偂閺囥垺鐓熼柟閭﹀墯閳绘洟鏌ｉ幘鍐叉倯妞ゃ劊鍎甸幃娆撴嚑椤掑偆鍟嬮梻浣芥〃閻掞箓骞戦崶顒€鏋侀柟鍓х帛閺呮悂鏌ㄩ悤鍌涘
	// 濠电姷鏁告慨鐑藉极閸涘﹥鍙忛柣鎴ｆ閺嬩線鏌熼梻瀵割槮缁炬儳顭烽弻锝夊箛椤掍焦鍎撻梺鎼炲妼閸婂潡寮诲☉銏╂晝闁挎繂妫涢ˇ銉х磽娴ｅ搫小闁告濞婂璇测槈濡攱鏂€闂佸憡娲﹂崑鍕叏閵忋倖鈷戞繛鑼额嚙楠炴鏌熼崨濠冨€愰柍銉︽瀹曟﹢顢旀惔銏狀伓闂佹寧绻傜花鑲╄姳缂佹ǜ浜滈柟鍝勵儏閻忣噣鏌ㄩ悢鍑ゆ嫹閻曚焦缍堝┑鐐插级閿曘垽骞冮敓鐘虫櫢闁绘ǹ灏幗鏇炩攽閻愭潙鐏熼柛銊ユ贡缁鈽夐姀鈾€鎷婚梺鍓插亞閸犳捇鍩︽笟鈧弻锝堢疀閹捐泛鈪靛┑顔硷攻濡炶棄鐣烽悜绛嬫晣闁绘棃鏀遍悾顒勬⒒娴ｈ櫣甯涢柣妤佹礋婵″墎绮欏▎鎯ф婵犵數濮甸懝楣冨础閹惰姤鐓熼柡鍐ㄦ处椤忕姵銇勯弮鈧ú鐔奉潖濞差亜绀堥柤纰卞墮鐢儵姊洪崫銉バｉ柣妤侇殜楠炲牓濡搁敂钘夊妳闂侀潧饪甸懙褰掑箯濞差亝鐓熼柣妯哄级缁屽潡鎮樿箛鏃傛噮缂侇喛顕ч～婵嬫嚋閻㈤潧骞愰梻浣告啞娓氭宕归弶璺ㄦ懃濠碉紕鍋戦崐銈夊磻閸曨厽宕查柟瀵稿У瀹曞弶绻濋棃娑欙紞婵炲皷鏅滈妵鍕箳閹存繀绨藉┑鈩冨絻缂嶅﹤顫忕紒妯诲闁告縿鍎查悗顔尖攽閳╁啨浠犻柛鏂块閳诲酣濮€閵堝憘褍顭跨捄鐚村姛妞ゆ柨妫濆铏圭磼濡櫣浼囧┑鈽嗗亜鐎氼喚鍒掔紒妯肩瘈婵﹩鍘鹃崢閬嶆⒑鐟欏嫬绀冮悘蹇旂懇钘濋柨鏃€鎷濋幏椋庢喆閸曨剛锛橀梺绋挎捣閺佽顕ｆ繝姘櫜闁糕剝锚閸斿懘姊洪棃娑氱畾闁瑰啿娲ら‖濠囧Ω閵夘喗瀵岄梺闈涚墕妤犳悂鐛弽銊х鐎瑰壊鍠栧顔锯偓瑙勬礃濡炶姤鎱ㄩ敓浠嬫煏閸繃鍣介柣顐㈠濮婅櫣鎹勯妸銉︾€虹紓渚囧枟閻燂附绌辨繝鍥ㄥ仺缂佸娉曢ˇ鏉款渻閵堝棙鐓ュ褌绮欏鍫曞箹娴ｅ厜鎷洪梺闈╁瘜閸樺吋绂嶉悙顒傜闁稿繗鍋愰幊鍐煃鐠囪尙效濠碘€崇埣瀹曨亝鎷呴悷鎵В闂傚倷绶氬褍霉閸岀偛鍨傛い鏍ㄧ矌閻棗霉閿濆牜鍤夋繛宸簼閺呮繈鏌涚仦鐐殤闁告﹢浜跺娲捶椤撶偛濡哄銈冨妼濡繈骞冮敓鐘插嵆闁靛繆鈧鎷烽崼鏇熺厽闁规壆澧楀☉褍霉濠婂牏鐣洪柡宀嬬秮婵℃悂鏁冮敓浠嬫倶閹绢喗鐓涚€光偓閿熶粙宕伴弽顓炵畺闁告挆鍌涘媰闂佸憡鐟崑鎾跺緤鐠恒劍顫曢柟鐑樻⒒绾惧吋淇婇姘倯闁告帗绋戣灃闁绘﹢娼ф禒锕傛煥濮樿埖鐓熼柨婵嗘搐閸樺鈧娲橀崕濂杆囬幘顔界厱婵☆垰鐏濊缂備胶绮换鍌炲煝閹捐鍨傛い鏃傛櫕娴滎亪姊绘担鐟邦嚋婵炴彃绻樺畷鎰板即閵忊剝娅囬梺闈涚箞閸婃牠鎮為懖鈺嬫嫹楠炲灝鍔氶柟铏姍椤㈡瑦寰勯幇顓涙嫼闂佸憡绋戦敃銉﹀緞閸曨垱鐓曢柕濞у喚鏆梺绋垮瘨閸嬪﹤顫忕紒妯诲闁荤喖鍋婇崵瀣攽椤旂》宸ユい顓炲槻閻ｇ兘骞嬮敃鈧粻濠氭煛閸屾ê鍔滈柣蹇庤兌缁辨挻鎷呯憴鍕弳濡炪倖姊归崬鏌ユ⒒閸屾艾鈧悂宕愰幖浣哥９鐎瑰嫭鍣磋ぐ鎺戠倞鐟滃繘寮抽敃鍌涚厽闁靛繈鍩勯悞鍓х棯閹岀吋闁哄矉缍侀獮鍥敊閼恒儲鐦庨梻浣规た閸樹粙鎮烽埡鍛亗妞ゆ劧绠戦悙濠囨煏婵炑嶆嫹婵℃彃鐗忕槐鎾寸瑹婵犲啫顏跺┑鐘灱閸╂牠宕濋弴鐘典笉闁革富鍘剧壕鍏笺亜閺冣偓椤戞瑥顭囬幇顓滀簻閹肩补鍓濋ˉ銏ゆ煛瀹€瀣？闁跨喐鏋荤紞鍡涘磻閸涙澶愬醇閵夛妇鍘搁悗鐧告嫹闁跨喍绮欏畷浼村箛椤掑鍔烽棅顐㈡处缁嬫垹绮堥崼銏″枑闊洦绋戝Ч鏌ユ煟濡吋鏆╃痪鎹愭闇夐柨婵嗘噺閹牓寮介敓鐘冲€甸柣褍鎲＄€氬綊姊鸿ぐ鎺擄紵缂佲偓娓氣偓閹锋垿鎮㈤崫銉ь啎闂佺懓顕崐鎴濐潩椤戔晪缍佸畷濂稿Ψ閿旀儳骞堟繝寰锋澘鈧洟宕锝囶浄婵犲﹤鎳愮壕濂告煟濡灝鐨虹紒澶屽劋閹便劍绻濋崘鈹夸虎閻庤娲﹂崑濠傜暦閻斿吋顥堟繛鎴灻ˉ宥夋⒒閸屾瑧顦﹂柛姘儏椤啴宕稿Δ鈧崹鍌炴煕椤愶絾绀€闁哄嫨鍎甸弻鏇熷緞濞戞氨鏆犵紓浣稿閸嬨倝寮婚悢鍏肩劷闁挎洩鎷峰褏澧楅妵鍕籍閿熺晫鏁垾鎰佹綎濡わ箒锟ユ禍褰掓煙閻戞绠栨繛鍫涘劤缁辨挻绗熸繝鍐伓濠电偞鎸婚悢顒勫箯妞嬪函鎷风憴鍕缂侇喗鎹囬獮鍐╃鐎ｎ亜绐涙繝鐢靛仧閸嬫挾鈧艾鍚嬬换婵嗏枔閸喗鐏撻梺纭呮珪閹稿摜鍙呴梺闈涚墕濡梻鎹㈤崱娑欑厱鐟滃酣銆冮崱娑欏亗闁哄洢鍨洪悡鐔镐繆椤栨繃顏犻柨娑樼Т椤儻顦查柣蹇斿哺閵嗗啴濡烽埡鍌氣偓鐑芥煙缂佹ê绗氭繛鍫ｅ皺缁辨挻鎷呯粙鍖℃嫹閸︻厽鏆滈柣鎰劋閺呮悂鏌￠崒妯衡偓妤冪矓閻㈠憡鐓ラ柣鏃囨閹藉倿鏌涘Ο缁樺€愮€殿喗鐓￠幃鈺冩嫚閼艰埖鎲伴梻浣告惈濞层劑宕伴幘鍓佷笉闁告挆鍕瀾閻庡箍鍎遍ˇ顖滅不椤栫偞鍊甸柨婵嗛閺嬫盯鏌ｉ妶搴℃珝闁哄本鐩俊鐑藉箣椤栨稑顏堕梻浣哄皑閹峰嘲霉閻樺樊鍎愰柣鎾跺枛閺岀喖鏌囬敃鈧獮妤冪磽瀹ュ棗鐏撮柡宀嬬秬缁犳盯濡疯閺嗐倝姊洪崫鍕伇闁哥姵鎸荤粋宥夊箹娴ｇǹ鍞ㄩ梺闈涒康婵″洩銇愰崱娆戠＝闁稿本鐟чˇ锕傛煕婵犲倹鎲哥紒顔芥閹粙寮堕崱妤佸枠闁诡啫鍥ч唶闁绘柨鍢叉俊鎶芥⒒娓氣偓濞佳呮崲閸℃稑鐤炬繝濠傛噽缁€濠冧繆閵堝嫯鍏岀紒鈽呮嫹闂備焦鐪归崹钘夘焽瑜旈崺銏ゅ醇閻旇櫣顔曟繛杈剧到閸熷灝霉閸岀偛鏋侀柛鏇ㄥ灡閻撴洟鏌嶉埡浣告殶闁冲彞绶氶弻娑欑節閸屾粈铏庨梻鍥ь樀閺岋絽螣閻戞ǚ鏋欓梺绋垮閸旀瑩寮婚敐澶婄闁告鍋涙慨鏇犵磽娴ｈ櫣甯涚紒璇茬墕铻為柛鎰╁妷濡插牊绻涢崱妯曟垿鏁嶆笟鈧缁樼瑹閿熻棄顭囬懡銈呯筏闁兼祴鏅涢崹婵囩箾閸℃ɑ灏紒鐘崇墬娣囧﹪濡堕崨顔兼闂佺ǹ顑戠换婵嗩潖濞差亶鏁囬柕濞炬櫆椤庡秹姊虹€圭媭鍤欓柣妤佹尭椤繘鎼圭憴鍕彴闂佺偨鍎村▍鏇㈡倶閸垻纾介柛灞炬皑瀛濋梺鎸庢磸閸婃繈骞冩ィ鍐╁€婚柦妯侯樀閸炲爼姊洪崫鍕窛闁稿⿵缍佹俊鎼佸煛閸屾粌甯惧┑鐘灱濞夋盯鎮ч崱娑樼婵﹩鍘规禍婊勩亜閹板墎鎮兼い锝堝皺缁辨帞绱掑Ο鑲╃暭闂佸摜濮撮敃銈堢亽闂佸憡绻傜€氀囧箯閵堝鐓熼柣鏂挎憸閻绻濋姀鈽呰€跨€规洦鍨堕獮姗€顢欓幆褏銈﹀┑鐘灱閸╂牠宕濋弽顓炵柧妞ゆ帒瀚悡鏇㈡煛閸ャ儱濡兼鐐达耿閺岋綁骞樼€涙ê闉嶇紓浣虹帛缁诲牊鎱ㄩ敓浠嬫煥濠靛棙顥犻柕鍡樺姇椤啴濡舵惔鈥冲闂佸憡鎸鹃崰搴ㄦ偩閻戣棄唯鐟滄繈骞忛悜鑺ユ櫜閹肩补鍓濋悘宥夋⒑缂佹ɑ灏版繛鍙夘焽閹广垹鈽夐姀鐘殿吅濠电娀娼уΛ婊堝春閻愮儤鈷戦悹鍥ㄧ叀閻涙粎绱掔紒妯肩疄鐎殿喖顭烽幃銏ゆ偂鎼达綆鍞介梻浣烘嚀閹碱偊顢栭崨顔绢浄妞ゆ柨鐨烽弨鑺ャ亜閺冨倶鈧寮ㄧ紒妯圭箚闁绘劘鍩栭ˉ澶愭懚閻愮儤鐓曢柟浼存涧閺嬫盯鏌ｉ幘瀵告创闁哄本鐩鎾Ω閵夈儱顒滄繝纰樺墲瑜板啰绱炴繝鍌ゆ綎缂備焦蓱婵挳鏌涘☉姗堝伐闁哄棗鐗撳娲传閸曨噮娼堕梺鍛婃煥濞寸兘宕氶幒妤€绫嶉柛顐ｇ箘椤旀帒顪冮妶鍡橆梿濠殿喓鍊曢埢宥夊炊椤掍讲鎷洪梻鍌氱墛閻╊垶鎮板⿰鍛＜閺夊牄鍔嶇粈瀣煙椤旂偓鐒块柕鍥ㄥ姍楠炴帡骞樼捄鍝勬辈闂傚倷鑳剁划顖炲蓟閵婏附娅犻幖娣妽閸庢绻涢崱妯诲鞍闁绘挾鍠愮换娑㈠箣濠靛棜鍩炲┑鐐叉噹缁夌敻銆冮妷鈺傚€烽柛娆忣槸閺嬬娀鎮楀▓鍨灈濠⒀冮叄楠炴垿宕熼妤嬫嫹閿曞倸绠抽柡鍌濇硶閸濆骸鈹戦悩鍨毄濠殿喚鍏樺顐﹀川婵犲嫮顔曢梺璺ㄥ枙婵倗鎹㈠☉娆愬闁告劖褰冮獮妯荤箾瀹割喕绨婚幆鐔兼⒑鐎圭姵銆冪紒鑼跺椤︽煡妫佹径鎰厽闁规崘娅曢幑锝夋煙閻ｅ苯鈻堥柡灞界Ч閺屻劎鈧綆浜炴禒鎼佹⒑闁稓鈹掗柛鏃€鍨块獮鍐倻閼恒儱浜遍梺鍓插亞閸犳劙宕愬畡鎵虫斀闁绘ɑ顔栭弳顖炴煥閻旂儤娅曢柛瀣ㄥ姂瀹曟垿濮€閵堝棛鍘靛銈嗘⒒閻℃柨鈻撻弮鈧妵鍕敃閿濆洨鐤勯梺璇″枓閸撴繈骞嗛弮鍫濈叀闁糕剝锕㈤悰搴ㄦ⒒閸屾艾鈧嘲霉閸パ€鏋栭柡鍥ュ灩缁愭鏌￠崶鈺佲偓锝呪槈閵忕姷顦板銈嗙墬缁嬫垿鏁撻崐鐔风厫闁逛究鍔岃灒闁割煈鍠氶崢顐︽⒑閸濆嫭鍣虹紒璇茬墦瀵寮撮敍鍕澑闁诲函缍嗘禍鐑藉箯閻戣棄鍗抽柣妯哄悁缁楀鈹戦绛嬬劸闁糕晜鐗犻幃锟犲即閵忥紕鍘垫繛瀵稿帶閻°劌鈽夎閺岋紕鈧綆鍓欓弸娑㈡煛瀹€瀣瘈鐎规洏鍔戦 娆撴寠婢舵稒瀚归柟鎵閻撴盯鎮橀悙棰濆殭濠殿喖鍊块弻鐔碱敊閸濆嫸鎷峰┑鍡欐殾闁圭儤鍨熷Σ鍫熸叏濡も偓濡梻妲愰敓锟�
	//  if (nos_dl_list_is_empty(&g_arp_entry[i].pending_packet))
	//  {
	//    pbuf_ptr = &g_arp_entry[i].pending_packet->next
	//    pkt_buf_pool_free(pbuf_ptr);
	//  }

	anos_list_init(&g_arp_entry[i].pending_packet);
	g_arp_entry[i].time = 0;
	g_arp_entry[i].state = ARP_STATE_EMPTY;
}

// need
int16_t arp_entry_search_ipaddr(ipv6_addr_t f_ipv6_addr)
{
	int16_t i;

	for (i = 0; i < ARP_ENTRY_SIZE; ++i)
	{
		if (ipv6_addr_is_equal(&f_ipv6_addr, &g_arp_entry[i].ip_addr))
		{
			return i;
		}
	}
	return ANOS_ERROR;
}

anos_bool_t arp_entry_search(ipv6_addr_t next_ip_addr, uint8_t *mac_addr)
{
	uint32_t i;
	for (i = 0; i < ARP_ENTRY_SIZE; ++i)
	{
		if (ipv6_addr_is_equal(&next_ip_addr, &g_arp_entry[i].ip_addr))
		{
			memcpy(mac_addr, g_arp_entry[i].mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			return ANOS_EOK;
		}
	}
	return ANOS_ERROR;
}

// /* 闂傚倸鍊搁崐鎼佸磹閹间礁纾圭€瑰嫭鍣磋ぐ鎺戠倞妞ゆ帒锕︾粙蹇旂節閵忥絾纭炬い鎴濇喘閵嗗懘骞撻幑妤€缍婇幃鈺侇啅椤旂厧澹堢紓浣哄亾閸庡啿顭囬敓鐘茶摕闁挎稑瀚▽顏堟偣閸ャ劌绲诲┑顔奸叄濮婃椽宕崟闈涘壆闂佺厧鍟块悥濂哥嵁婢舵劕绠瑰ù锝囨嚀娴滈亶姊洪崜鎻掍簼缂佽瀚伴幃鐑藉Ω瑜忕壕钘夈€掑顒婃敾閻庢艾缍婂铏瑰寲閺囩偛鈷夌紓浣割儐鐢繝骞冮敓鐘冲亜闁绘垶锚閺嬫垿鎮楅獮鍨姎妞わ富鍨崇划濠氭惞閻у憡瀚归柣鎰嚀閿熻姤鐗滈幑銏ゅ醇濠垫劖缍庣紓鍌欑劍钃卞┑顖涙尦閺屾稑鈽夊鍫濅紣闂佸搫妫楅悧鎾愁潖閾忓湱纾兼慨妤€妫欓悾宄扳攽閻愯泛鐨洪柛鐘崇墵閹即顢欓悾宀€鐦堥梺鍛婂姀閺呮盯宕濋崨瀛樷拺闂傚牊鍐诲銉︺亜閹存繃鍣归悡銈嗐亜閹惧崬鐏╅柡鍕╁劦閺屻劑鎮㈤崫鍕戙垻鈧懓鎲＄换鍐Φ閸曨垰绫嶉柛顐ゅ櫐缁辩敻姊洪崨濠勭畺妞ゃ劌锕ら～蹇曠磼濡顎撻梺鍏间航閸庢娊濡存繝鍥ㄢ拺闂傚牃鏅濈粔鍓佺磼閻樿櫕宕岄柣娑卞枦缁犳稑鈽夊▎鎰仧闂備浇娉曢崳锕傚箯閿燂拷 */
// void arp_input(anos_pktd_t *pbuf_ptr, anos_netdevd_t *netdev_ptr)
// {
// 	int16_t i;
// 	ipv6_addr_t ip_src_addr;
// 	ipv6_addr_t ip_dest_addr;
// 	anos_pktd_t *arp_pbuf_ptr;
// 	anos_pktd_t *ip_pbuf_ptr;

// 	arp_packet_t *arp_packet_ptr;
// 	arp_packet_ptr = (arp_packet_t *)(pbuf_ptr->data_ptr);

// 	ipv6_addr_t *p = &ip_src_addr;
// 	ipv6_addr_t *q = &ip_dest_addr;
// 	memcpy(p, arp_packet_ptr->src_ip_addr, sizeof(ipv6_addr_t)); // src_ip_addr = 168 192
// 	memcpy(q, arp_packet_ptr->dest_ip_addr, sizeof(ipv6_addr_t));
// 	// ip_src_addr = nos_ntohl(ip_src_addr);//192 168
// 	// ip_dest_addr = nos_ntohl(ip_dest_addr);
// 	// ip_dest_addr = nos_ntohl(arp_packet_ptr->dest_ip_addr);//192 168
// 	// ip_src_addr = nos_ntohl(arp_packet_ptr->src_ip_addr);

// 	// if (pbuf_ptr->pkt_type == PACKET_BROADCAST)//濠电姷鏁告慨鎾儉婢舵劕绾ч柛鏍ゅ墲鐎氳淇婇妶鍕妽闁告瑥绻橀弻锝夊箣閿濆棭妫勭紒鐐劤椤兘寮婚敐澶婄疀妞ゆ洖鎳忓▓浼存⒑閸︻厼鍘存い銉︽尵閸掓帡顢橀悙鈺傤潔濠碘槅鍨崇划顖炲箖濞嗘垹纾藉ù锝呮惈灏忛梺鍛婎殔閸熷潡锝炶箛鎾佹椽顢斿鍡樻珜闂備浇娉曢崰鎾诲疾椤愩倕鍨濋柡鍐ㄧ墛閸嬨劎绱掔€ｎ厽纭堕柡灞熷喚娓婚柕鍫濇缁楁帡鏌涚€ｎ亷韬鐐茬箻閹粓鎳為妷銉ュ闂備礁鎲＄粙鎴︽晝閵堝鏁傞柛顐ｆ礃閳锋帒霉閿濆懏鍟為柛鐔哄仱閺屾盯寮敓浠嬫偋閻樿尙鏆﹂柡鍥ュ灩缁€鍐╃箾閺夋埈鍎愰柣蹇庣椤啴濡堕崱娆忊拡闂佺ǹ顑囬崑銈夊春濞戙垹绠ｉ柨鏃傛櫕閸樺崬鈹戦悩缁樻锭婵☆偅顨婇 鏃堝煛閸屾ü绨婚棅顐㈡搐閿曘儱鈻嶆繝鍥ㄧ厵妞ゆ梻鐡斿▓鏃堟煃閽樺妯€妤犵偞甯￠獮妯尖偓鐢登圭徊浠嬫⒒娴ｅ憡鍟炴い銊ヮ槹缁傚秹顢楅崒娑辨綗闂佸湱鍎ら〃鍛涘Ο鑽ょ闁糕剝锚閸斻倝鏌￠崪浣圭彿闂傚倸鍊搁崐鎼佸磹瀹勬噴褰掑炊瑜忛弳锕傛煕椤垵浜濋柛娆忕箻閺屸剝寰勭€ｎ亝顔呭┑鐐叉▕娴滃爼寮崶顒佺厪闊洦娲栧暩闂佸憡绻冮〃濠傤潖缂佹鐟归柛銉戝喚娼荤紓鍌欑椤﹂亶寮拠鑼殾闁哄洢鍨圭粻锝嗙節閵忥紕绠撶紓宥咃工閻ｅ嘲螖閸涱厾顦ч梺鍏肩ゴ閺呮繈鍩㈣箛鏇犵＝闁稿本鐟х粵蹇涙煙閻戠瓔妫戦柨鐔烘櫕濞呫垽骞忛悜鑺ョ厱闁哄洢鍔屾晶浼存煕濞嗗繑顥㈡慨濠呮缁辨帒螣閼姐値妲梻浣呵归敃銈咃耿闁秵鏅搁柤鎭掑劤閸熸煡鏌熼崙銈嗗
// 	// {
// 	//   arp_entry_update(ip_src_addr,arp_packet_ptr->src_mac_addr,ARP_FLAG_TRY,ARP_TYPE_STABLE);//闂傚倸鍊搁崐鎼佸磹瀹勬噴褰掑炊椤掑鏅悷婊冪箻楠炴垿濮€閵堝懐鐤€濡炪倖妫佸Λ鍕償婵犲倵鏀介幒鎶藉磹瑜旈獮蹇涙倻閼恒儲鍤夐梺缁樺姉閸庛倝鎮￠弴銏＄厸闁搞儯鍎辨俊濂告煛鐎ｎ偅鐓ラ棁澶嬬節婵犲倸鏆熺紒澶嬫そ閺屸€崇暆鐎ｎ剛锛熸繛瀵稿婵″洭骞忛悩璇茬闁圭儤鍩堝銉╂⒒閸屾瑧鍔嶉柟顔肩埣瀹曟劙寮撮悪鍛婵﹩鍋勫畵鍡欌偓娈垮枛椤攱淇婇懜闈涚窞濠电姴瀚弳銏ゆ⒒娴ｅ憡璐￠柛搴涘€濆畷褰掑垂椤愶絽寮块梺鍝勬川婵澹曢挊澹濆綊鏁愭径宀€绐楀┑锛勫亾閹倿寮诲☉銏犖╅柕澹啰鍘介柣搴㈩問閸犳牠鈥﹂悜钘夋瀬闁瑰墽绮崑鎰版煠绾板崬澧剧紒杈ㄧ叀濮婄粯鎷呴悷閭﹀殝濠碘槅鍋傜粈浣界亱闂佸憡娲﹂崹濂稿极閸岀偞鐓ラ柣鏇炲€圭€氾拷
// 	//   return;
// 	// }
// 	if (ipv6_addr_is_equal(&netdev_ptr->ipv6_addr, &ip_dest_addr))
// 	{
// 		switch (arp_packet_ptr->hdr.opcode)
// 		{
// 		case nos_htons(ARP_REQUEST):
// 			arp_entry_update(ip_src_addr, arp_packet_ptr->src_mac_addr, ARP_FLAG_MUST, ARP_TYPE_STABLE); // 闂傚倸鍊搁崐宄懊归崶顒夋晪鐟滃繘鏁撻懞銉р枔闁哄懐濞€ 婵炲棙鎸搁崘鈧銈嗘尵閸嬬喖鎮伴妷鈺傗拺闁告繂瀚埢澶愭煕濡灝浜圭紒顔垮吹閹叉挳宕熼埡鈧花濠氭⒑鐟欏嫭绶插褍閰ｉ幃楣冩焼瀹ュ棛鍘搁梺鍛婃磵閺呮盯宕濆⿰鍏﹀酣宕惰闊剙鈹戦垾宕囧煟鐎规洏鍔戦 娆撳礂绾板彉鍝楅梻鍌氬€风粈渚€骞夐敓鐘偓鍐幢濡偐顔曟繝鐢靛Т濞层倗绮婚弽銊ょ箚闁靛牆绻戠€氬綊姊虹€圭姵顥夋い锔诲灦閸┿垹顓兼径瀣劒濡炪倖鍔戦崹缁樺瀹€鍕拺閻犲洠鈧櫕鐝紓浣虹帛缁诲牆顕ｉ锕€绠荤紓浣股戝▍銏ゆ⒑鐠恒劌娅愰柟鍑ゆ嫹
// 			arp_pbuf_ptr = build_arp_resp(netdev_ptr->ipv6_addr, netdev_ptr->hw_mac_addr, ip_src_addr, arp_packet_ptr->src_mac_addr);

// 			switch (netdev_ptr->flags & NETDEV_TYPE_MASK)
// 			{
// 			case NETDEV_TYPE_80211:
// 				mix_access_bss_xmit_data_arp(arp_pbuf_ptr, arp_packet_ptr->src_mac_addr);
// 				break;

// 			case NETDEV_TYPE_ETHERNET:
// 				ethernet_output(arp_pbuf_ptr, arp_packet_ptr->src_mac_addr, ETHTYPE_ARP);
// 				break;

// 			default:
// 				break;
// 			}
// 			pkt_buf_pool_free(arp_pbuf_ptr);
// 			pkt_buf_pool_free(pbuf_ptr);
// 			return;
// 			// switch(netdev_ptr->flags & NETDEV_TYPE_MASK)
// 			// {
// 			//   case NETDEV_TYPE_80211:
// 			//     ieee80211_ibss_xmit_data_ARP(pbuf_ptr, arp_packet_ptr->src_mac_addr,IEEE80211_FRAME_TYPE_DATA_ARP);
// 			//     return;
// 			//     break;

// 			//   case NETDEV_TYPE_ETHERNET:
// 			//     ethernet_output(pbuf_ptr, arp_packet_ptr->src_mac_addr, ETHTYPE_ARP);
// 			//     return;
// 			//     break;

// 			//   default:
// 			//     break;
// 			// }

// 			break;
// 		case nos_htons(ARP_RESPONSE):
// 			缁€鈧梺绋匡工缂嶅﹤顕ｉ崘宸建闁跨喕妫勯～蹇旂節濮橆剛锛滃┑鐐叉鐢帡宕㈤敓鐘斥拺缂佸瀵ч幑锝夋煛娴ｇ瓔鍤欓柣锝囧厴楠炲鏁冮敓鐣岀不婵犳碍鍋ｉ柛銉簻閻ㄧ儤銇勯敂璇叉珝闁诡喗顨婇悰顕€宕归鐓庮潛婵犵妲呴崑鍛潖婵犳艾绠查柕蹇嬪€曢獮銏＄箾閸℃ê鐏╅柨娑欑矒濮婃椽宕崟顐ｇ仌闂佸綊顥撻崗姗€寮婚敐澶嬫櫖闁告洦鍋婇崵瀣⒒閸屾艾鈧悂宕愰幖浣哥９濡炲瀛╅鑺ユ叏濮楀棗澧婚柣鎺曟閳规垿鎮╁畷鍥舵殹闂佹娊鏀卞Λ鍐蓟濞戙垹鍗抽柕濞垮劙閼割亪姊虹紒妯荤叆婵☆偅鐟︾粚杈ㄧ節閸ヨ埖鏅┑鐐叉鐢晠宕濋崨瀛樷拺缂備焦锚缁楀倻绱掗鐣屾噰鐎殿喛顕ч埥澶愬閻樼數鏉搁梻鍌氬€搁悧濠勭矙閹烘鍊堕柛顐犲灮绾捐棄銆掑顒婃敾閻庢俺顫夌换婵嬪閿濆懐鍘梺鍛婃⒐閻楃娀骞冮敓鐘冲亜闂傗偓閹邦喚鐣炬俊鐐€栭悧妤呭传鎼淬垻顩烽柟鐑橆殕閻撴洘鎱ㄥΟ鐓庡付濞存粈鍗抽弻鈥崇暆鐎ｎ剛袦闂佽鍠撻崹鑽ゅ垝濞嗘挸鍨傛い鏇炴噺缂嶆帡姊婚崒娆戭槮闁圭⒈鍋婂鐢割敆閸屾粎鐓撻梺纭呮彧缁叉寧绂嶉懞銉х瘈闁汇垽娼ф禒婊勪繆椤愶絿鎳囩€规洘娲熷畷妯好圭€ｎ偆浜栨俊鐐€栭幐鍫曞垂濞差亜纾归柣銏犳啞閸嬧剝绻涢崱妤冪妞ゅ浚浜幃妯跨疀閿濆懎绠烘繛锝呮搐閿曨亪銆侀弴銏℃櫜闁搞儮鏅濋弳銈夋⒒娴ｉ涓茬紒鎻掓健瀹曟顫滈敓钘夘嚕椤愶箑绠涙い鎾跺仧缁愮偤鏌ｆ惔顖滅У闁稿鎳橀 鏃堟偄閸忓皷鎷绘繛杈剧秬婵倗娑甸崼鏇熺厱闁挎繂绻掗悾鍨殽閻愯尙绠婚柡浣规崌閺佹捇鏁撻敓锟� * /
// 				arp_entry_update(ip_src_addr, arp_packet_ptr->src_mac_addr, ARP_FLAG_MUST, ARP_TYPE_STABLE);
// 			xil_printf("rx a arp resp\n");

// 			i = arp_entry_search_ipaddr(ip_src_addr);
// 			if (i < 0)
// 			{
// 				pkt_buf_pool_free(pbuf_ptr);
// 				return;
// 			}
// 			else
// 			{
// 				do
// 				{
// 					// ip_pbuf_ptr = pkt_buf_dequeue(&g_arp_entry[i].pending_packet);
// 					if (nos_dl_list_is_empty(&g_arp_entry[i].pending_packet))
// 					{
// 						pkt_buf_pool_free(pbuf_ptr);
// 						return;
// 					}
// 					else
// 					{
// 						ip_pbuf_ptr = pkt_buf_dequeue(&g_arp_entry[i].pending_packet);

// 						switch (netdev_ptr->flags & NETDEV_TYPE_MASK)
// 						{
// 						case NETDEV_TYPE_80211:
// 							mix_access_bss_xmit_data(ip_pbuf_ptr, arp_packet_ptr->src_mac_addr);
// 							xil_printf("udp_send 80211 success\n");
// 							break;

// 						case NETDEV_TYPE_ETHERNET:
// 							ethernet_output(ip_pbuf_ptr, arp_packet_ptr->src_mac_addr, ETHTYPE_IP);
// 							xil_printf("udp_send eth success\n");
// 							break;

// 						default:
// 							break;
// 						}
// 						pkt_buf_pool_free(ip_pbuf_ptr);
// 					}

// 				} while (!nos_dl_list_is_empty(&g_arp_entry[i].pending_packet));
// 			}

// 			break;
// 		default:
// 			break;
// 		}
// 	}
// 	else
// 	{
// 		ipv6_addr_t src_ipv6_addr;
// 		for (int i = 0; i < 4; i++)
// 		{
// 			src_ipv6_addr.addr[i] = arp_packet_ptr->src_ip_addr[i];
// 		}
// 		arp_entry_update(src_ipv6_addr, arp_packet_ptr->src_mac_addr, ARP_FLAG_TRY, ARP_TYPE_STABLE);
// 		pkt_buf_pool_free(pbuf_ptr);
// 		return;
// 	}
// }

// anos_pktd_t *arp_output(anos_pktd_t *pbuf_ptr, anos_netdevd_t *netdev_ptr, ipv6_addr_t dest_addr)
// {
// 	int16_t i = 0;
// 	ipv6_hdr_t *ipv6_hdr_ptr;
// 	ipv6_addr_t ip_dest_addr;
// 	ipv6_addr_t ip_src_addr;
// 	anos_pktd_t *arp_pbuf_ptr;

// 	i = arp_entry_search_ipaddr(dest_addr);
// 	if (i == ANOS_ERROR)
// 	{
// 		i = arp_entry_creat();
// 	}

// 	ipv6_hdr_ptr = (ipv6_hdr_t *)pbuf_ptr->data_ptr;

// 	// ip_dest_addr = nos_ntohl(ip_hdr_ptr->dest_addr);
// 	// ip_src_addr = nos_ntohl(ip_hdr_ptr->src_addr);
// 	ip_dest_addr = ipv6_hdr_get_dest_addr(ipv6_hdr_ptr);
// 	ip_src_addr = ipv6_hdr_get_src_addr(ipv6_hdr_ptr);
// 	//  ip_addr = ip_hdr_ptr->dest_addr;
// 	g_arp_entry[i].ip_addr = ip_dest_addr;
// 	g_arp_entry[i].state = ARP_STATE_PENDING;
// 	pkt_buf_enqueue(&g_arp_entry[i].pending_packet, pbuf_ptr);

// 	//  ip_hdr_ptr->src_addr = anos_htonl(src_ip);
// 	arp_pbuf_ptr = build_arp_req(ip_src_addr, netdev_ptr->hw_mac_addr, ip_dest_addr);
// 	//  printf("arp_req\n");
// 	return arp_pbuf_ptr;
// 	// nos_mac_set_broadcast_addr(broadcast_addr);gl_bind_netdev_ptr
// 	// ethernet_output(pbuf_ptr,broadcast_addr,ETHTYPE_ARP);//
// }

// anos_pktd_t *arp_retran_output(anos_pktd_t *pbuf_ptr, anos_netdevd_t *netdev_ptr, ipv6_addr_t dest_ip_addr)
// {
// 	int16_t i = 0;
// 	// ipv4_hdr_t*	  ip_hdr_ptr;
// 	// ip_addr_t       ip_dest_addr;
// 	// ip_addr_t       ip_src_addr;
// 	anos_pktd_t *arp_pbuf_ptr;

// 	i = arp_entry_search_ipaddr(dest_ip_addr);
// 	if (i == ANOS_ERROR)
// 	{
// 		i = arp_entry_creat();
// 	}
// 	// ip_hdr_ptr = (ipv4_hdr_t *)pbuf_ptr->data_ptr;

// 	// dest_ip_addr = nos_ntohl(ip_hdr_ptr->dest_addr);
// 	// ip_src_addr = nos_ntohl(ip_hdr_ptr->src_addr);
// 	//  ip_addr = ip_hdr_ptr->dest_addr;
// 	g_arp_entry[i].ip_addr = dest_ip_addr;
// 	g_arp_entry[i].state = ARP_STATE_PENDING;
// 	pkt_buf_enqueue(&g_arp_entry[i].pending_packet, pbuf_ptr);

// 	//  ip_hdr_ptr->src_addr = anos_htonl(src_ip);
// 	arp_pbuf_ptr = build_arp_req(netdev_ptr->ipv6_addr, netdev_ptr->hw_mac_addr, dest_ip_addr);
// 	//  printf("arp_req\n");
// 	return arp_pbuf_ptr;
// 	// nos_mac_set_broadcast_addr(broadcast_addr);gl_bind_netdev_ptr
// 	// ethernet_output(pbuf_ptr,broadcast_addr,ETHTYPE_ARP);//
// }

// static anos_pktd_t *build_arp_req(ipv6_addr_t src_ip_addr, uint8_t *src_mac_addr, ipv6_addr_t dest_ip_addr)
// {
// 	uint32_t packet_len_bytes;
// 	anos_pktd_t *pbuf_ptr;
// 	arp_packet_t *arp_packet_ptr;
// 	ipv6_addr_t src_addr;
// 	ipv6_addr_t dest_addr;

// 	src_addr = (src_ip_addr);
// 	dest_addr = (dest_ip_addr);

// 	packet_len_bytes = sizeof(arp_packet_t);

// 	pbuf_ptr = pkt_buf_pool_alloc(PBUF_ALLOC_NETWORK, packet_len_bytes);

// 	if (!pbuf_ptr)
// 	{
// 		NOS_DEBUG("build_arp_req: no free space for allocating a pkt buf\n");
// 		return ANOS_NULL;
// 	}

// 	arp_packet_ptr = (arp_packet_t *)(pbuf_ptr->data_ptr);

// 	arp_packet_ptr->hdr.hw_type = nos_htons(1);
// 	arp_packet_ptr->hdr.proto_type = nos_htons(ETHTYPE_IP);
// 	arp_packet_ptr->hdr.hw_addr_len = ANOS_HIGH_MAC_ADDR_MAXLEN;
// 	arp_packet_ptr->hdr.proto_addr_len = NOS_IP_ADDR_LEN;
// 	arp_packet_ptr->hdr.opcode = nos_htons(ARP_REQUEST);

// 	ipv6_addr_t *p = &src_addr;
// 	ipv6_addr_t *q = &dest_addr;
// 	memcpy(arp_packet_ptr->src_mac_addr, src_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);

// 	memcpy(arp_packet_ptr->src_ip_addr, p, sizeof(ipv6_addr_t));
// 	nos_mac_set_zero_addr(arp_packet_ptr->dest_mac_addr);
// 	memcpy(arp_packet_ptr->dest_ip_addr, q, sizeof(ipv6_addr_t));
// 	xil_printf("arp_req\n");

// 	return pbuf_ptr;
// }

// static anos_pktd_t *build_arp_resp(ipv6_addr_t src_ip_addr, uint8_t *src_mac_addr, ipv6_addr_t dest_ip_addr, uint8_t *dest_mac_addr)
// {
// 	uint32_t packet_len_bytes;
// 	arp_packet_t *arp_packet_ptr;
// 	anos_pktd_t *pbuf_ptr;
// 	ipv6_addr_t src_addr;
// 	ipv6_addr_t dest_addr;

// 	src_addr = (src_ip_addr);
// 	dest_addr = (dest_ip_addr);

// 	packet_len_bytes = sizeof(arp_packet_t);
// 	pbuf_ptr = pkt_buf_pool_alloc(PBUF_ALLOC_NETWORK, packet_len_bytes);

// 	if (!pbuf_ptr)
// 	{
// 		NOS_DEBUG("build_arp_req: no free space for allocating a pkt buf\n");
// 		return ANOS_NULL;
// 	}

// 	arp_packet_ptr = (arp_packet_t *)(pbuf_ptr->data_ptr);

// 	arp_packet_ptr->hdr.hw_type = nos_htons(1);
// 	arp_packet_ptr->hdr.proto_type = nos_htons(ETHTYPE_IP);
// 	arp_packet_ptr->hdr.hw_addr_len = ANOS_HIGH_MAC_ADDR_MAXLEN;
// 	arp_packet_ptr->hdr.proto_addr_len = NOS_IP_ADDR_LEN;
// 	arp_packet_ptr->hdr.opcode = nos_htons(ARP_RESPONSE);

// 	ipv6_addr_t *p = &src_addr;
// 	ipv6_addr_t *q = &dest_addr;
// 	memcpy(arp_packet_ptr->src_mac_addr, src_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
// 	memcpy(arp_packet_ptr->src_ip_addr, p, sizeof(ipv6_addr_t));
// 	memcpy(arp_packet_ptr->dest_mac_addr, dest_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
// 	memcpy(arp_packet_ptr->dest_ip_addr, q, sizeof(ipv6_addr_t));

// 	xil_printf("arp_resp");
// 	return pbuf_ptr;
// }

// void arp_ethernet_timer(anos_netdevd_t *netdev_ptr)
// {
// 	int16_t i = 0;
// 	anos_pktd_t *pbuf_ptr;
// 	uint8_t broadcast_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];

// 	for (i = 0; i < ARP_ENTRY_SIZE; ++i)
// 	{
// 		if (g_arp_entry[i].state != ARP_STATE_EMPTY)
// 		{
// 			g_arp_entry[i].time++;

// 			if (g_arp_entry[i].time >= ARP_MAX_TIME ||
// 				((g_arp_entry[i].state == ARP_STATE_PENDING) &&
// 				 (g_arp_entry[i].time >= ARP_MAXPENDING_TIME)))
// 			{
// 				arp_free_entry(i);
// 			}

// 			else if (g_arp_entry[i].state == ARP_STATE_PENDING)
// 			{
// 				pbuf_ptr = build_arp_req(netdev_ptr->ipv6_addr, netdev_ptr->hw_mac_addr, g_arp_entry[i].ip_addr);

// 				nos_mac_set_broadcast_addr(broadcast_addr);
// 				ethernet_output(pbuf_ptr, broadcast_addr, ETHTYPE_ARP); //
// 			}
// 		}
// 	}
// 	return;
// }

// void arp_80211_timer(anos_netdevd_t *netdev_ptr)
// {
// 	int16_t i = 0;
// 	anos_pktd_t *pbuf_ptr;
// 	uint8_t broadcast_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];

// 	for (i = 0; i < ARP_ENTRY_SIZE; ++i)
// 	{
// 		if (g_arp_entry[i].state != ARP_STATE_EMPTY)
// 		{
// 			g_arp_entry[i].time++;

// 			if (g_arp_entry[i].time >= ARP_MAX_TIME ||
// 				((g_arp_entry[i].state == ARP_STATE_PENDING) &&
// 				 (g_arp_entry[i].time >= ARP_MAXPENDING_TIME)))
// 			{
// 				arp_free_entry(i);
// 			}

// 			else if (g_arp_entry[i].state == ARP_STATE_PENDING)
// 			{
// 				pbuf_ptr = build_arp_req(netdev_ptr->ipv6_addr, netdev_ptr->hw_mac_addr, g_arp_entry[i].ip_addr);

// 				nos_mac_set_broadcast_addr(broadcast_addr);
// 				mix_access_bss_xmit_data_arp(pbuf_ptr, broadcast_addr); /////
// 			}
// 		}
// 	}
// 	return;
// }

// need
void nos_mac_map_table()
{
	ipv6_addr_t ip_dest_1, ip_dest_2, ip_dest_3, ip_dest_4;
	ipv6_addr_t ip_dest_5, ip_dest_6, ip_dest_7, ip_dest_8;

	Ipv6_Addr_Aton(IEEE80211_NETDEV_DEST_IPV6_1, &ip_dest_1); // 閸欙缚绔存稉顏嗙矒缁旑垱妫ょ痪璺ㄧ秹閸欙絿娈慽pv6
	Ipv6_Addr_Aton(IEEE80211_NETDEV_DEST_IPV6_2, &ip_dest_2); // 閺堫剛绮撶粩顖涙￥缁捐法缍夐崣锝囨畱ipv6

	Ipv6_Addr_Aton(ETH_NETDEV_DEST_IPV6_3, &ip_dest_3); // 缂佸牏顏惄纾嬬箾pc ipv6
	Ipv6_Addr_Aton(ETH_NETDEV_DEST_IPV6_4, &ip_dest_4); // 閺堫剛绮撶粩顖欎簰婢额亞缍夐崣锝囨畱ipv6

	Ipv6_Addr_Aton("2001:4567:1111::3000:0001", &ip_dest_5);
	Ipv6_Addr_Aton("2001:4567:1111::3000:0002", &ip_dest_6);

	static uint8_t dest_ip_mac_addr_1[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x28, 0xd0, 0x43, 0x92, 0x68, 0x6d}; // 閸欙缚绔存稉顏嗙矒缁旑垱妫ょ痪璺ㄧ秹閸欙絿娈憁ac
	static uint8_t dest_ip_mac_addr_2[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0xbb, 0xbb, 0xbb, 0xff, 0xad, 0x73}; // 閺堫剛绮撶粩顖涙￥缁捐法缍夐崣锝囨畱mac

	static uint8_t dest_ip_mac_addr_3[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x10, 0xff, 0xe0, 0x5f, 0x11, 0x12}; // 閻╃绻沺c mac
	static uint8_t dest_ip_mac_addr_4[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0xff, 0xff, 0xff, 0xaa, 0xaa, 0xaa}; // 閺堫剛绮撶粩顖欎簰婢额亞缍夐崣锝囨畱mac

	static uint8_t dest_ip_mac_addr_5[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x22, 0xcc, 0x25, 0x71, 0x06, 0xbb};
	static uint8_t dest_ip_mac_addr_6[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x22, 0xcc, 0x25, 0x71, 0x06, 0xba};

	arp_mac_entry_create(ip_dest_1, dest_ip_mac_addr_1); // 閸欙缚绔存稉顏嗙矒缁旑垱妫ょ痪璺ㄧ秹閸欙絿娈慳rp
	arp_mac_entry_create(ip_dest_2, dest_ip_mac_addr_2); // 閺堫剛绮撶粩顖涙￥缁捐法缍夐崣锝囨畱arp

	arp_mac_entry_create(ip_dest_3, dest_ip_mac_addr_3); // 缂佸牏顏惄纾嬬箾pc閻ㄥ垷rp
	arp_mac_entry_create(ip_dest_4, dest_ip_mac_addr_4); // 閺堫剛绮撶粩顖欎簰婢额亞缍夐崣锝囨畱arp

	arp_mac_entry_create(ip_dest_5, dest_ip_mac_addr_5);
	arp_mac_entry_create(ip_dest_6, dest_ip_mac_addr_6);
}

// need
void arp_mac_entry_create(ipv6_addr_t dest_ip_addr, uint8_t *dest_mac_addr)
{
	int16_t i, j;

	j = arp_entry_search_ipaddr(dest_ip_addr);
	if (j < 0)
	{
		i = arp_entry_creat();

		memcpy(&g_arp_entry[i].ip_addr, &dest_ip_addr, sizeof(ipv6_addr_t));
		memcpy(&g_arp_entry[i].mac_addr, dest_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
	}
}
