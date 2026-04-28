/*---------------------------*\
			Include
\*---------------------------*/
#include "ipv6.h"
#include "anospktgen.h"
#include "anosnetdev.h"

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

	/**
	 * 检查 "cp" 是否是一个有效的 IPv6 地址的 ASCII 表示形式,
	 * 并将其转换为二进制地址.
	 * 如果地址有效,返回 1;如果无效,返回 0.
	 *
	 * @param cp IPv6 地址的 ASCII 表示形式(例如 "FF01::1")
	 * @param addr 指向保存网络字节序 IP 地址的指针
	 * @return 如果 cp 能成功转换为 addr 返回 1,失败时返回 0
	 */
	// anos_err_t Ipv6_Addr_Aton(const char *f_cp_ptr, ipv6_addr_t *f_addr_ptr)
	// {
	// 	uint32_t addr_index, zero_blocks, current_block_index, current_block_value;
	// 	const char *s;

	// 	// 计算冒号数量,以确定 "::" 序列中的块数
	// 	zero_blocks = 8; // IPv6 地址有 8 个 16 位块
	// 	for (s = f_cp_ptr; *s != 0; s++)
	// 	{
	// 		if (*s == ':')
	// 		{
	// 			zero_blocks--;
	// 		}
	// 		else if (!isxdigit(*s))
	// 		{
	// 			break;
	// 		}
	// 	}

	// 	// 初始化索引和值
	// 	addr_index = 0;			 // 字节数组的索引
	// 	current_block_index = 0; // 当前处理的 16 位块索引(0-7)
	// 	current_block_value = 0; // 当前块的 16 位值

	// 	for (s = f_cp_ptr; *s != 0; s++)
	// 	{
	// 		if (*s == ':')
	// 		{
	// 			// 将当前块值写入目标地址(每块 2 字节)
	// 			if (f_addr_ptr)
	// 			{
	// 				f_addr_ptr->addr[addr_index++] = (current_block_value >> 8) & 0xFF; // 高字节
	// 				f_addr_ptr->addr[addr_index++] = current_block_value & 0xFF;		// 低字节
	// 			}
	// 			current_block_index++;
	// 			current_block_value = 0;

	// 			if (current_block_index > 7)
	// 			{
	// 				// 地址太长
	// 				return 0;
	// 			}

	// 			// 处理 "::" 压缩格式
	// 			if (s[1] == ':')
	// 			{
	// 				if (s[2] == ':')
	// 				{
	// 					// 无效格式:连续三个冒号 ":::"
	// 					return 0;
	// 				}
	// 				s++; // 跳过第二个冒号
	// 				// 填充零块
	// 				while (zero_blocks > 0)
	// 				{
	// 					zero_blocks--;
	// 					if (f_addr_ptr)
	// 					{
	// 						f_addr_ptr->addr[addr_index++] = 0;
	// 						f_addr_ptr->addr[addr_index++] = 0;
	// 					}
	// 					current_block_index++;
	// 					if (current_block_index > 7)
	// 					{
	// 						// 地址太长
	// 						return 0;
	// 					}
	// 				}
	// 			}
	// 		}
	// 		else if (isxdigit(*s))
	// 		{
	// 			// 累加当前数字到 16 位块值
	// 			current_block_value = (current_block_value << 4) +
	// 								  (isdigit(*s) ? (uint32_t)(*s - '0') : (uint32_t)(10 + (islower(*s) ? *s - 'a' : *s - 'A')));
	// 		}
	// 		else
	// 		{
	// 			// 意外字符,退出循环
	// 			break;
	// 		}
	// 	}

	// 	// 处理最后一个块
	// 	if (f_addr_ptr)
	// 	{
	// 		f_addr_ptr->addr[addr_index++] = (current_block_value >> 8) & 0xFF; // 高字节
	// 		f_addr_ptr->addr[addr_index++] = current_block_value & 0xFF;		// 低字节
	// 	}
	// 	current_block_index++;

	// 	// 检查地址长度是否正确(必须正好 8 个块)
	// 	if (current_block_index != 8 || addr_index != 16)
	// 	{
	// 		return 0;
	// 	}

	// 	// IPv6 地址已经是网络字节序(大端),无需额外转换
	// 	return 1;
	// }

	anos_err_t Ipv6_Addr_Aton(const char *cp, ipv6_addr_t *addr)
	{
		uint32_t addr_index, zero_blocks, current_block_index, current_block_value;
		const char *s;

		/* Count the number of colons, to count the number of blocks in a "::" sequence
		   zero_blocks may be 1 even if there are no :: sequences */
		zero_blocks = 8;
		for (s = cp; *s != 0; s++)
		{
			if (*s == ':')
			{
				zero_blocks--;
			}
			else if (!isxdigit(*s))
			{
				break;
			}
		}

		/* parse each block */
		addr_index = 0;
		current_block_index = 0;
		current_block_value = 0;
		for (s = cp; *s != 0; s++)
		{
			if (*s == ':')
			{
				if (addr)
				{
					if (current_block_index & 0x1)
					{
						addr->addr[addr_index++] |= current_block_value;
					}
					else
					{
						addr->addr[addr_index] = current_block_value << 16;
					}
				}
				current_block_index++;
				current_block_value = 0;
				if (current_block_index > 7)
				{
					/* address too long! */
					return 0;
				}
				if (s[1] == ':')
				{
					if (s[2] == ':')
					{
						/* invalid format: three successive colons */
						return 0;
					}
					s++;
					/* "::" found, set zeros */
					while (zero_blocks > 0)
					{
						zero_blocks--;
						if (current_block_index & 0x1)
						{
							addr_index++;
						}
						else
						{
							if (addr)
							{
								addr->addr[addr_index] = 0;
							}
						}
						current_block_index++;
						if (current_block_index > 7)
						{
							/* address too long! */
							return 0;
						}
					}
				}
			}
			else if (isxdigit(*s))
			{
				/* add current digit */
				current_block_value = (current_block_value << 4) +
									  (isdigit(*s) ? (uint32_t)(*s - '0') : (uint32_t)(10 + (islower(*s) ? *s - 'a' : *s - 'A')));
			}
			else
			{
				/* unexpected digit, space? CRLF? */
				break;
			}
		}

		if (addr)
		{
			if (current_block_index & 0x1)
			{
				addr->addr[addr_index++] |= current_block_value;
			}
			else
			{
				addr->addr[addr_index] = current_block_value << 16;
			}
		}

		/* convert to network byte order. */
		if (addr)
		{
			for (addr_index = 0; addr_index < 4; addr_index++)
			{
				addr->addr[addr_index] = anos_htonl(addr->addr[addr_index]);
			}
		}

		if (current_block_index != 7)
		{
			return 0;
		}

		return 1;
	}

	/**
	 * 将二进制IPv6 地址转换为 ASCII 表示形式.
	 * 返回指向静态缓冲区的指针;不可重入！因为缓冲去str是静态的,存储在全局段,为所有线程共享
	 *
	 * @param addr 要转换的网络字节序的 IPv6 地址
	 * @return 指向全局静态(！)缓冲区的指针,该缓冲区存储了 addr 的 ASCII 表示形式
	 */
	uint8_t *Ipv6_Addr_Ntoa_Unsafe(const ipv6_addr_t *f_addr_ptr)
	{
		static char str[40];
		return Ipv6_Addr_Ntoa_Safe(f_addr_ptr, str, 40);
	}

	/**
	 * 与 ipaddr_ntoa 功能相同,但具有可重入性,因为使用的是用户提供的缓冲区.
	 * 使用的buf是局部缓冲区,为每个线程栈内所独有的,多线程中不会被覆盖
	 *
	 * @param f_addr_ptr 要转换的网络字节序的 IPv6 地址
	 * @param buf 目标缓冲区,用于存储字符串,用户在调用该函数时,自己定义一个局部非static缓冲区
	 * @param buflen 缓冲区的长度
	 * @return 如果成功,返回指向 buf 的指针,此时 buf 中存储了 addr 的 ASCII 表示形式;
	 *         如果缓冲区太小,则返回 NULL
	 *
	 * eg. {
	 *       .....
	 *     uint8_t * ascll_addr_ptr;
	 *     char addrbuf[40]={""};//buf缓冲区使用的是局部缓冲区,线程安全
	 *     ascll_addr_ptr=Ipv6_Addr_Ntoa_Safe(f_addr_ptr,addrbuf,40);
	 *       .....
	 *     }
	 */
	uint8_t *Ipv6_Addr_Ntoa_Safe(const ipv6_addr_t *f_addr_ptr, uint8_t *buf, uint32_t buflen)
	{
		uint32_t current_block_index, current_block_value, next_block_value;
		int32_t i;
		uint8_t zero_flag, empty_block_flag;

		i = 0;
		empty_block_flag = 0; /* used to indicate a zero chain for "::' */

		for (current_block_index = 0; current_block_index < 8; current_block_index++)
		{
			/* get the current 16-bit block */
			current_block_value = anos_htonl(f_addr_ptr->addr[current_block_index >> 1]);
			if ((current_block_index & 0x1) == 0)
			{
				current_block_value = current_block_value >> 16;
			}
			current_block_value &= 0xffff;

			/* Check for empty block. */
			if (current_block_value == 0)
			{
				if (current_block_index == 7 && empty_block_flag == 1)
				{
					/* special case, we must render a ':' for the last block. */
					buf[i++] = ':';
					if (i >= buflen)
					{
						return NULL;
					}
					break;
				}
				if (empty_block_flag == 0)
				{
					/* generate empty block "::", but only if more than one contiguous zero block,
					 * according to current formatting suggestions RFC 5952. */
					next_block_value = anos_htonl(f_addr_ptr->addr[(current_block_index + 1) >> 1]);
					if ((current_block_index & 0x1) == 0x01)
					{
						next_block_value = next_block_value >> 16;
					}
					next_block_value &= 0xffff;
					if (next_block_value == 0)
					{
						empty_block_flag = 1;
						buf[i++] = ':';
						if (i >= buflen)
						{
							return NULL;
						}
						continue; /* move on to next block. */
					}
				}
				else if (empty_block_flag == 1)
				{
					/* move on to next block. */
					continue;
				}
			}
			else if (empty_block_flag == 1)
			{
				/* Set this flag value so we don't produce multiple empty blocks. */
				empty_block_flag = 2;
			}

			if (current_block_index > 0)
			{
				buf[i++] = ':';
				if (i >= buflen)
				{
					return NULL;
				}
			}

			if ((current_block_value & 0xf000) == 0)
			{
				zero_flag = 1;
			}
			else
			{
				buf[i++] = xchar(((current_block_value & 0xf000) >> 12));
				zero_flag = 0;
				if (i >= buflen)
				{
					return NULL;
				}
			}

			if (((current_block_value & 0xf00) == 0) && (zero_flag))
			{
				/* do nothing */
			}
			else
			{
				buf[i++] = xchar(((current_block_value & 0xf00) >> 8));
				zero_flag = 0;
				if (i >= buflen)
				{
					return NULL;
				}
			}

			if (((current_block_value & 0xf0) == 0) && (zero_flag))
			{
				/* do nothing */
			}
			else
			{
				buf[i++] = xchar(((current_block_value & 0xf0) >> 4));
				zero_flag = 0;
				if (i >= buflen)
				{
					return NULL;
				}
			}

			buf[i++] = xchar((current_block_value & 0xf));
			if (i >= buflen)
			{
				return NULL;
			}
		}

		buf[i] = 0;

		return buf;
	}

#ifdef __cplusplus
}
#endif // Compatible C++