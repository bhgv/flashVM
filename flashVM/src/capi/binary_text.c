/* Copyright (c) 2026 bhgv
 * EN: Checked, canonical RFC 4648 conversions without VM or host dependencies.
 * RU: Проверенные канонические преобразования RFC 4648 без зависимостей VM или хоста.
 */
#include "flashvm/binary_text.h"

static const char Base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; /* Sextets / Секстеты. */
static const char Hex[] = "0123456789ABCDEF"; /* Uppercase digits / Цифры верхнего регистра. */


/* EN: Map ASCII byte to base64 sextet; return -1 for any non-alphabet byte.
 * RU: Преобразовать байт ASCII в секстет base64; -1 для любого чужого байта. */
static int sextet(unsigned char value)
{
    if (value >= 'A' && value <= 'Z')
    {
        return value - 'A';
    }
    if (value >= 'a' && value <= 'z')
    {
        return value - 'a' + 26;
    }
    if (value >= '0' && value <= '9')
    {
        return value - '0' + 52;
    }
    if (value == '+')
    {
        return 62;
    }
    if (value == '/')
    {
        return 63;
    }
    return -1;
}


/* EN: Map one hex digit in either case to a nibble; -1 if invalid.
 * RU: Преобразовать hex-цифру любого регистра в полубайт; -1 при ошибке. */
static int nibble(unsigned char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    if (value >= 'A' && value <= 'F')
    {
        return value - 'A' + 10;
    }
    if (value >= 'a' && value <= 'f')
    {
        return value - 'a' + 10;
    }
    return -1;
}


/* EN: Encode n bytes into an already size-checked base64 destination.
 * RU: Кодировать n байтов в уже проверенное по размеру место для base64. */
static void encode_base64(const unsigned char *input, size_t n, char *out)
{
    size_t at = 0;
    size_t pos = 0;
    while (at < n)
    {
        unsigned int a = input[at++];
        int second = at < n;
        unsigned int b = second ? input[at++] : 0U;
        int third = at < n;
        unsigned int c = third ? input[at++] : 0U;
        out[pos++] = Base64[a >> 2];
        out[pos++] = Base64[((a & 3U) << 4) | (b >> 4)];
        out[pos++] = second ? Base64[((b & 15U) << 2) | (c >> 6)] : '=';
        out[pos++] = third ? Base64[c & 63U] : '=';
    }
}


/* EN: Validate a complete base64 input of length n; return output size.
 * The output count is assigned only on success. No dereference for n=0.
 * RU: Проверить весь base64 длины n; вернуть длину результата через size
 * только при успехе. При n=0 нет чтения по указателю. */
static int base64_size(const char *input, size_t n, size_t *size)
{
    size_t at;
    size_t result;
    if (n % 4U != 0U)
    {
        return 0;
    }
    result = n / 4U * 3U;
    for (at = 0; at < n; at += 4U)
    {
        int a = sextet((unsigned char)input[at]);
        int b = sextet((unsigned char)input[at + 1U]);
        int pad_c = input[at + 2U] == '=';
        int pad_d = input[at + 3U] == '=';
        int c = pad_c ? 0 : sextet((unsigned char)input[at + 2U]);
        int d = pad_d ? 0 : sextet((unsigned char)input[at + 3U]);
        if (a < 0 || b < 0 || c < 0 || d < 0 ||
            ((pad_c || pad_d) && at + 4U != n) ||
            (pad_c && (!pad_d || (b & 15))) || (pad_d && (c & 3)))
        {
            return 0;
        }
        if (pad_c)
        {
            --result;
        }
        if (pad_d)
        {
            --result;
        }
    }
    *size = result;
    return 1;
}


/* EN: Decode n previously validated base64 characters into an adequate buffer.
 * RU: Декодировать n ранее проверенных символов base64 в достаточный буфер. */
static void decode_base64(const char *input, size_t n, unsigned char *out)
{
    size_t at;
    size_t pos = 0;
    for (at = 0; at < n; at += 4U)
    {
        unsigned int a = (unsigned int)sextet((unsigned char)input[at]);
        unsigned int b = (unsigned int)sextet((unsigned char)input[at + 1U]);
        out[pos++] = (unsigned char)((a << 2) | (b >> 4));
        if (input[at + 2U] != '=')
        {
            unsigned int c = (unsigned int)sextet((unsigned char)input[at + 2U]);
            out[pos++] = (unsigned char)(((b & 15U) << 4) | (c >> 2));
            if (input[at + 3U] != '=')
            {
                unsigned int d = (unsigned int)sextet((unsigned char)input[at + 3U]);
                out[pos++] = (unsigned char)(((c & 3U) << 6) | d);
            }
        }
    }
}


/* EN/RU: Public contract in binary_text.h. / Публичный договор в binary_text.h. */
FVM_Result fvm_binary_text_encode(FVM_BinaryTextFormat format,
    const void *input, size_t input_bytes, char *output,
    size_t output_capacity, size_t *written)
{
    size_t size;
    size_t groups;
    size_t i;
    const unsigned char *bytes = (const unsigned char *)input;
    if (!written || (!input && input_bytes) || (!output && output_capacity))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (format == FVM_BINARY_TEXT_BASE64)
    {
        groups = input_bytes / 3U + (input_bytes % 3U != 0U);
        if (groups > (size_t)-1 / 4U)
        {
            return FVM_INVALID_ARGUMENT;
        }
        size = groups * 4U;
    }
    else if (format == FVM_BINARY_TEXT_HEX)
    {
        if (input_bytes > (size_t)-1 / 2U)
        {
            return FVM_INVALID_ARGUMENT;
        }
        size = input_bytes * 2U;
    }
    else
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (output)
    {
        if (output_capacity < size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (format == FVM_BINARY_TEXT_BASE64)
        {
            encode_base64(bytes, input_bytes, output);
        }
        else
        {
            for (i = 0; i < input_bytes; ++i)
            {
                output[i * 2U] = Hex[bytes[i] >> 4];
                output[i * 2U + 1U] = Hex[bytes[i] & 15U];
            }
        }
    }
    *written = size;
    return FVM_OK;
}


/* EN/RU: Public contract in binary_text.h. / Публичный договор в binary_text.h. */
FVM_Result fvm_binary_text_decode(FVM_BinaryTextFormat format,
    const char *input, size_t text_bytes, void *output,
    size_t output_capacity, size_t *written)
{
    size_t size;
    size_t i;
    unsigned char *bytes = (unsigned char *)output;
    if (!written || (!input && text_bytes) || (!output && output_capacity))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (format == FVM_BINARY_TEXT_BASE64)
    {
        if (!base64_size(input, text_bytes, &size))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else if (format == FVM_BINARY_TEXT_HEX)
    {
        if (text_bytes % 2U != 0U)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (i = 0; i < text_bytes; ++i)
        {
            if (nibble((unsigned char)input[i]) < 0)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        size = text_bytes / 2U;
    }
    else
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (output)
    {
        if (output_capacity < size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (format == FVM_BINARY_TEXT_BASE64)
        {
            decode_base64(input, text_bytes, bytes);
        }
        else
        {
            for (i = 0; i < size; ++i)
            {
                bytes[i] = (unsigned char)((nibble((unsigned char)input[i * 2U]) << 4) |
                    nibble((unsigned char)input[i * 2U + 1U]));
            }
        }
    }
    *written = size;
    return FVM_OK;
}
