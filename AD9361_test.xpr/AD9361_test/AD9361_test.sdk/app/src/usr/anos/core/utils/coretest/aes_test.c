//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-21 20:42:47
 * File Name: anossta_test.c
 * Module Name: ANSO STA 测试
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-21
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
            Include
\*---------------------------*/
#include "aes_test.h"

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

    void print_hex(const char *label, const u8 *data, size_t len)
    {
        printf("%s: ", label);
        for (size_t i = 0; i < len; i++)
            printf("%02x ", data[i]);
        printf("\n");
    }

    void aes_test_encrypted()
    {
        u8 key[16] = {
            0, 1, 2, 3, 4, 5, 6, 7,
            8, 9, 10, 11, 12, 13, 14, 15};

        u8 buf[50] = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
            10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
            20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
            30, 31, 32, 33, 34, 35, 36, 37, 38, 39,
            40, 41, 42, 43, 44, 45, 46, 47, 48, 49};
        u8 iv[AES_BLOCK_SIZE] = {
            0, 1, 2, 3, 4, 5, 6, 7,
            8, 9, 10, 11, 12, 13, 14, 15};

        u8 plain[50] = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
            10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
            20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
            30, 31, 32, 33, 34, 35, 36, 37, 38, 39,
            40, 41, 42, 43, 44, 45, 46, 47, 48, 49};
        u8 aad[] = "AdditionalData";

        size_t aad_len = sizeof(aad) - 1;

        u8 crypt[50];
        u8 decrypt[50];
        u8 tag[AES_BLOCK_SIZE];

        aes_gcm_ae(key, 16, iv, 16,
                   plain, 50,
                   aad, aad_len, crypt, tag);

        print_hex("Ciphertext", crypt, 50);
        print_hex("Tag", tag, AES_BLOCK_SIZE);

        aes_gcm_ad(key, 16, iv, 16,
                   crypt, 50,
                   aad, aad_len, tag, decrypt);

        print_hex("Deciphertext", decrypt, 50);
        print_hex("Tag", tag, AES_BLOCK_SIZE);

        if (memcmp(decrypt, plain, 50) == 0)
        {
            printf("Decryption successful: decrypt matches original plaintext\n");
        }
        else
        {
            printf("Decryption failed: decrypt does not match original plaintext\n");
        }
    }

    void aes_test_decrypted()
    {
        u8 key[16] = {
            0, 1, 2, 3, 4, 5, 6, 7,
            8, 9, 10, 11, 12, 13, 14, 15};

        u8 buf[50] = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
            10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
            20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
            30, 31, 32, 33, 34, 35, 36, 37, 38, 39,
            40, 41, 42, 43, 44, 45, 46, 47, 48, 49};
        u8 iv[AES_BLOCK_SIZE] = {
            0, 1, 2, 3, 4, 5, 6, 7,
            8, 9, 10, 11, 12, 13, 14, 15};

        u8 plain[] = {
            0xaa, 0xa9, 0x91, 0x9d, 0x9d, 0x87, 0xcf, 0xc4,
            0xf9, 0xb1, 0x1d, 0x65, 0x88, 0x72, 0xa6, 0xf0,
            0x54, 0xf0, 0xae, 0xb0, 0xdd, 0x4c, 0xdb, 0x77,
            0x3f, 0x38, 0xca, 0xfe, 0xf9, 0x88, 0xf5, 0x6f,
            0x6e, 0xa0, 0x92, 0xe2, 0xa9, 0xfe, 0x86, 0x47,
            0x6e, 0x95, 0x66, 0x25, 0x9d, 0x97, 0xe8, 0x01,
            0x5f, 0x33};

        u8 tag[16] = {
            0x98, 0x3d, 0xaf, 0x93, 0xbb, 0x03, 0x88, 0xb8,
            0x8d, 0xcd, 0xc0, 0x95, 0x1a, 0xde, 0x45, 0x9a};

        u8 aad[] = "AdditionalData";
        size_t plain_len = 50;
        size_t aad_len = sizeof(aad) - 1;

        u8 crypt[50];

        aes_gcm_ad(key, 16, iv, 16,
                   plain, plain_len,
                   aad, aad_len, tag, crypt);

        print_hex("Deciphertext", crypt, 50);
        print_hex("Tag", tag, AES_BLOCK_SIZE);
    }

#ifdef __cplusplus
}
#endif // Compatible C++