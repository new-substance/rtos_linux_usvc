/*---------------------------*\
		   Include
\*---------------------------*/
#include "elio.h"
#include "elbufgets_cmd_test.h"

/*---------------------------*\
		   Defines
\*---------------------------*/

/*---------------------------*\
		 Static Variables
\*---------------------------*/
static uint32_t test_passed = 0;
static uint32_t test_failed = 0;

/*---------------------------*\
		 Static Functions
\*---------------------------*/

/**
 * @brief Run a single test case
 * @param test_id Test case ID
 * @param buf Input buffer
 * @param buf_len Buffer length
 * @param exp_len Expected command length
 * @param exp_ptr Expected start pointer (relative to buf or EL_NULL)
 */
static void run_test(uint32_t test_id, const uint8_t *buf, uint32_t buf_len,
					 uint32_t exp_len, const uint8_t *exp_ptr)
{
	int failed = 0;
	char *soc_ptr = EL_NULL;
	uint32_t len = elbufgets_cmd((uint8_t *)buf, buf_len, &soc_ptr);

	if (len != exp_len)
	{
		elprintf("Test case %d: Failed (Length mismatch, expected %d, got %d)\n\r",
				 test_id, exp_len, len);
		failed = 1;
	}
	else if (exp_len == 0 && soc_ptr != EL_NULL)
	{
		elprintf("Test case %d: Failed (Pointer should be EL_NULL, got non-null)\n\r",
				 test_id);
		failed = 1;
	}
	else if (exp_len > 0 && soc_ptr != (char *)exp_ptr)
	{
		elprintf("Test case %d: Failed (Pointer mismatch, expected 0x%p, got 0x%p)\n\r",
				 test_id, exp_ptr, soc_ptr);
		failed = 1;
	}

	if (!failed)
	{
		elprintf("Test case %d: Passed\n\r", test_id);
		test_passed++;
	}
	else
	{
		test_failed++;
	}
}

/*---------------------------*\
		 Extern Functions
\*---------------------------*/

/**
 * @brief Run all test cases
 * @return None
 */
void elbufgets_cmd_test_all(void)
{
	test_passed = 0;
	test_failed = 0;

	elprintf("=== Starting elbufgets_cmd Tests ===\n\r");

	// Test case 1: Command without parameters
	{
#if (ES_C_LBOOC != '\0')
		uint8_t buf[] = "/cmd\n\r";
		run_test(1, buf, sizeof(buf), 6, buf);
#else
		uint8_t buf[] = "/cmd\r";
		run_test(1, buf, sizeof(buf), 6 - 1, buf);
#endif
	}

	// Test case 2: Single parameter (bool)
	{
#if (ES_C_LBOOC != '\0')
		uint8_t buf[] = "/help -b 1\n\r";
		run_test(2, buf, sizeof(buf), 12, buf);
#else
		uint8_t buf[] = "/help -b 1\r";
		run_test(2, buf, sizeof(buf), 12 - 1, buf);
#endif
	}

	// Test case 3: Multiple parameters (b8, x16, f)
	{
#if (ES_C_LBOOC != '\0')
		uint8_t buf[] = "/test -b8 00101100 -x16 abcd -f 1.23\n\r";
		run_test(3, buf, sizeof(buf), 38, buf);
#else
		uint8_t buf[] = "/test -b8 00101100 -x16 abcd -f 1.23\r";
		run_test(3, buf, sizeof(buf), 38 - 1, buf);
#endif
	}

	// Test case 4: String parameter
	{
#if (ES_C_LBOOC != '\0')
		uint8_t buf[] = "/print -s hello\n\r";
		run_test(4, buf, sizeof(buf), 17, buf);
#else
		uint8_t buf[] = "/print -s hello\r";
		run_test(4, buf, sizeof(buf), 17 - 1, buf);
#endif
	}

	// Test case 5: Direct [EOC] mode
	{
#if (ES_C_LBOOC != '\0')
		uint8_t buf[] = "/cmd -d8 123\n\r";
		run_test(5, buf, sizeof(buf), 14, buf);
#else
		uint8_t buf[] = "/cmd -d8 123\r";
		run_test(5, buf, sizeof(buf), 14 - 1, buf);
#endif
	}

	// Test case 6: Null buf_ptr
	{
		int failed = 0;
		char *soc_ptr = EL_NULL;
		uint32_t len = elbufgets_cmd(EL_NULL, 10, &soc_ptr);
		if (len != 0 || soc_ptr != EL_NULL)
		{
			elprintf("Test case 6: Failed (Null buf_ptr not handled correctly)\n\r");
			test_failed++;
		}
		else
		{
			elprintf("Test case 6: Passed\n\r");
			test_passed++;
		}
	}

	// Test case 7: Null fr_soc_ptr
	{
		int failed = 0;
		uint8_t buf[] = "/cmd\n\r";
		uint32_t len = elbufgets_cmd(buf, sizeof(buf), EL_NULL);
		if (len != 0)
		{
			elprintf("Test case 7: Failed (Null fr_soc_ptr not handled correctly)\n\r");
			test_failed++;
		}
		else
		{
			elprintf("Test case 7: Passed\n\r");
			test_passed++;
		}
	}

	// Test case 8: No [SOC]
	{
		uint8_t buf[] = "cmd\n\r";
		run_test(8, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 9: Empty [CMD]
	{
		uint8_t buf[] = "/\n\r";
		run_test(9, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 10: Invalid command character
	{
		uint8_t buf[] = "/cmd#1\n\r";
		run_test(10, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 11: Invalid [PF]
	{
		uint8_t buf[] = "/cmd -z 1\n\r";
		run_test(11, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 12: Empty parameter
	{
		uint8_t buf[] = "/cmd -b \n\r";
		run_test(12, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 13: Invalid bool parameter
	{
		uint8_t buf[] = "/cmd -b 2\n\r";
		run_test(13, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 14: Invalid b8 parameter
	{
		uint8_t buf[] = "/cmd -b8 0010110a\n\r";
		run_test(14, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 15: Missing [LBOOC]
	{
#if (ES_C_LBOOC != '\0')
		uint8_t buf[] = "/cmd -b 1\r";
		run_test(15, buf, sizeof(buf), 0, EL_NULL);
#else
		uint8_t buf[] = "/cmd -b 1\n";
		run_test(15, buf, sizeof(buf), 0, EL_NULL);
#endif
	}

	// Test case 16: Missing [EOC]
	{
		uint8_t buf[] = "/cmd -b 1\n";
		run_test(16, buf, sizeof(buf), 0, EL_NULL);
	}

	// Test case 17: Buffer too short
	{
		uint8_t buf[] = "/cmd -b 1\n\r";
		run_test(17, buf, 5, 0, EL_NULL);
	}

	// Test case 18: All parameter types
	{
#if (ES_C_LBOOC != '\0')
		uint8_t buf[] = "/all -b8 10101010 -x8 ff -d8 255 -b16 1111000011110000 "
						"-x16 abcd -d16 65535 -b32 11110000111100001111000011110000 "
						"-x32 deadbeef -d32 4294967295 -f 3.14 -s test -b 1\n\r";
		run_test(18, buf, sizeof(buf), sizeof(buf)-1, buf);
#else
		uint8_t buf[] = "/all -b8 10101010 -x8 ff -d8 255 -b16 1111000011110000 "
						"-x16 abcd -d16 65535 -b32 11110000111100001111000011110000 "
						"-x32 deadbeef -d32 4294967295 -f 3.14 -s test -b 1\r";
		run_test(18, buf, sizeof(buf), sizeof(buf)-1, buf);
#endif
	}

	// Output test summary
	elprintf("=== Testing completed: Total %d, Passed %d, Failed %d ===\n\r",
			 test_passed + test_failed, test_passed, test_failed);
}
