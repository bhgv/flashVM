/* Copyright (c) 2026 bhgv
 * EN: Define AS3 ByteArray error ids and byte fields.
 * RU: Определить коды ошибок и байтовые поля AS3 ByteArray.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_IDS_H
#define FVM_AVM2_BYTE_ARRAY_IDS_H
#define FVM_AVM2_BYTES_NULL_ARGUMENT 1507 /* A required ByteArray or String is null. */
#define FVM_AVM2_BYTES_RANGE_ERROR 1506 /* A binary range cannot be represented. */
#define FVM_AVM2_BYTES_ENDIAN_ERROR 2008 /* Invalid Endian spelling. */
#define FVM_AVM2_BYTES_ALGORITHM_ERROR 2008 /* Invalid compression selector. */
#define FVM_AVM2_BYTES_EOF 2030 /* A read extends beyond available bytes. */
#define FVM_AVM2_BYTES_ZLIB_ERROR 2058 /* A zlib stream is invalid or incomplete. */
#define FVM_AVM2_BYTE_BITS 8U /* Bits in a ByteArray element. */
#define FVM_AVM2_UTF_PREFIX_WIDTH 2U /* UTF-8 length field in bytes / Размер поля длины. */
#define FVM_AVM2_UTF_LENGTH_MAX 65535U /* UTF-8 count stored in an unsigned 16-bit field. */
#define FVM_AVM2_BYTE_WORK_CHUNK 4096U /* Bytes charged per native work unit. */
#endif
