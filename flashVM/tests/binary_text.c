/* Copyright (c) 2026 bhgv
 * EN: RFC vectors, all byte values, canonical validation and atomic output tests.
 * RU: Векторы RFC, все значения байтов, каноничность и атомарность вывода.
 */
#include "flashvm/binary_text.h"
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "binary_text:%d: %s\n", __LINE__, #condition); return 0; } } while (0) /* Report and fail / Сообщить и завершить. */


/* EN: Compare query, exact write, sentinel and reverse decoding to known strings.
 * RU: Сравнить запрос размера, запись, маркер и обратное преобразование с эталоном. */
static int vector_case(FVM_BinaryTextFormat format, const char *input, size_t n, const char *encoded)
{
    char text[64];
    unsigned char result[64];
    size_t count = 99;
    size_t length = strlen(encoded);
    memset(text, 17, sizeof(text));
    memset(result, 17, sizeof(result));
    CHECK(fvm_binary_text_encode(format, input, n, NULL, 0, &count) == FVM_OK && count == length);
    CHECK(fvm_binary_text_encode(format, input, n, text, length, &count) == FVM_OK &&
        count == length && !memcmp(text, encoded, length) && text[length] == 17);
    CHECK(fvm_binary_text_decode(format, text, length, NULL, 0, &count) == FVM_OK && count == n);
    CHECK(fvm_binary_text_decode(format, text, length, result, n, &count) == FVM_OK &&
        count == n && !memcmp(result, input, n) && result[n] == 17);
    return 1;
}


/* EN: RFC 4648 standard examples, binary payload and lowercase hex acceptance.
 * RU: Стандартные примеры RFC 4648, бинарные данные и hex в нижнем регистре. */
static int known_vectors(void)
{
    static const char *const Text[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    static const char *const Encoded[] = {"", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy"};
    static const char *const Hex[] = {"", "66", "666F", "666F6F", "666F6F62", "666F6F6261", "666F6F626172"};
    const char payload[] = {(char)0, (char)0xff, (char)0x80, (char)0x01};
    unsigned char lower[2] = {0, 0};
    size_t count = 0;
    size_t i;
    for (i = 0; i < sizeof(Text) / sizeof(Text[0]); ++i)
    {
        CHECK(vector_case(FVM_BINARY_TEXT_BASE64, Text[i], i, Encoded[i]));
        CHECK(vector_case(FVM_BINARY_TEXT_HEX, Text[i], i, Hex[i]));
    }
    CHECK(vector_case(FVM_BINARY_TEXT_BASE64, payload, sizeof(payload), "AP+AAQ=="));
    CHECK(vector_case(FVM_BINARY_TEXT_HEX, payload, sizeof(payload), "00FF8001"));
    CHECK(fvm_binary_text_decode(FVM_BINARY_TEXT_HEX, "aBcd", 4, lower, sizeof(lower), &count) == FVM_OK &&
        count == 2 && lower[0] == 0xab && lower[1] == 0xcd);
    return 1;
}


/* EN: Exhaustively round-trip all byte values with every possible byte length.
 * RU: Полный обратный проход всех значений байтов при каждой длине. */
static int round_trip(void)
{
    unsigned char source[256];
    unsigned char copy[256];
    char text[512];
    size_t i;
    size_t n;
    size_t encoded;
    size_t decoded;
    FVM_BinaryTextFormat format;
    for (i = 0; i < sizeof(source); ++i)
    {
        source[i] = (unsigned char)i;
    }
    for (format = FVM_BINARY_TEXT_BASE64; format <= FVM_BINARY_TEXT_HEX;
        format = (FVM_BinaryTextFormat)(format + 1))
    {
        for (n = 0; n <= sizeof(source); ++n)
        {
            CHECK(fvm_binary_text_encode(format, source, n, text, sizeof(text), &encoded) == FVM_OK);
            CHECK(encoded == (format == FVM_BINARY_TEXT_HEX ? n * 2U : ((n + 2U) / 3U) * 4U));
            CHECK(fvm_binary_text_decode(format, text, encoded, copy, sizeof(copy), &decoded) == FVM_OK);
            CHECK(decoded == n && !memcmp(copy, source, n));
        }
    }
    return 1;
}


/* EN: Check both size-query and actual decode errors without partial writes.
 * RU: Проверить ошибки запроса длины и декодирования без частичной записи. */
static int invalid_decode(FVM_BinaryTextFormat format, const char *input, size_t n)
{
    unsigned char data[8];
    unsigned char sentinel[8];
    size_t count = 77;
    memset(data, 0xa5, sizeof(data));
    memset(sentinel, 0xa5, sizeof(sentinel));
    CHECK(fvm_binary_text_decode(format, input, n, NULL, 0, &count) == FVM_INVALID_ARGUMENT && count == 77);
    CHECK(fvm_binary_text_decode(format, input, n, data, sizeof(data), &count) == FVM_INVALID_ARGUMENT &&
        count == 77 && !memcmp(data, sentinel, sizeof(data)));
    return 1;
}


/* EN: Malformed suffixes, padding bits and counted bytes must fail transactionally.
 * RU: Неверный хвост, pad bits и байты заданной длины отклоняются атомарно. */
static int invalid_inputs(void)
{
    static const char *const Bad64[] = {
        "a", "AAA", "Zg=", "=AAA", "Zg=A", "Zg==AAAA", "AAAAZg=A",
        "Zh==", "Zm9=", "AA-A", "AA_A", "AA A", "AA\nA", "A===", "===="
    };
    static const char *const BadHex[] = {"a", "gg", "00xz", "01 2", "0x12", "001"};
    const char embedded[] = {'A', 'A', '\0', 'A'};
    const char nonascii[] = {'0', (char)0xff};
    size_t i;
    for (i = 0; i < sizeof(Bad64) / sizeof(Bad64[0]); ++i)
    {
        CHECK(invalid_decode(FVM_BINARY_TEXT_BASE64, Bad64[i], strlen(Bad64[i])));
    }
    for (i = 0; i < sizeof(BadHex) / sizeof(BadHex[0]); ++i)
    {
        CHECK(invalid_decode(FVM_BINARY_TEXT_HEX, BadHex[i], strlen(BadHex[i])));
    }
    CHECK(invalid_decode(FVM_BINARY_TEXT_BASE64, embedded, sizeof(embedded)));
    CHECK(invalid_decode(FVM_BINARY_TEXT_HEX, embedded, sizeof(embedded)));
    CHECK(invalid_decode(FVM_BINARY_TEXT_HEX, nonascii, sizeof(nonascii)));
    return 1;
}


/* EN: Empty buffers, invalid format/pointers, small output and size overflow.
 * RU: Пустые буферы, неверные формат/указатели, малая ёмкость и переполнение. */
static int bounds(void)
{
    char data[8];
    char sentinel[8];
    size_t count = 5;
    memset(data, 19, sizeof(data));
    memset(sentinel, 19, sizeof(sentinel));
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, NULL, 0, NULL, 0, &count) == FVM_OK && !count);
    CHECK(fvm_binary_text_decode(FVM_BINARY_TEXT_HEX, NULL, 0, NULL, 0, &count) == FVM_OK && !count);
    count = 5;
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_HEX, "f", 1, data, 1, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, "f", 1, data, 3, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64, "Zm9v", 4, data, 2, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_decode(FVM_BINARY_TEXT_HEX, "0102", 4, data, 1, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_HEX, "f", (size_t)-1, NULL, 0, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_BASE64, "f", (size_t)-1, NULL, 0, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_encode((FVM_BinaryTextFormat)0, NULL, 0, data, 8, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_decode((FVM_BinaryTextFormat)0, NULL, 0, data, 8, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_HEX, NULL, 1, data, 8, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_decode(FVM_BINARY_TEXT_HEX, NULL, 2, data, 8, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_HEX, "f", 1, NULL, 2, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_decode(FVM_BINARY_TEXT_HEX, "66", 2, NULL, 1, &count) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_encode(FVM_BINARY_TEXT_HEX, "f", 1, data, 8, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_binary_text_decode(FVM_BINARY_TEXT_HEX, "66", 2, data, 8, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(count == 5 && !memcmp(data, sentinel, sizeof(data)));
    return 1;
}


/* EN: Run independent expected vectors and transactional buffer checks.
 * RU: Запустить независимые эталоны и атомарные проверки буферов. */
int main(void)
{
    if (!known_vectors() || !round_trip() || !invalid_inputs() || !bounds())
    {
        return 1;
    }
    puts("BinaryText RFC vectors, all byte values, bounds and rollback: PASS");
    return 0;
}
