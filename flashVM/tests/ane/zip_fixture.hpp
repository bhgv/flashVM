/* Copyright (c) 2026 bhgv
 * EN: Assemble small multi-member ZIP32 archives from source-built inputs.
 * RU: Собирать небольшие архивы ZIP32 из данных, созданных из исходников.
 */
#ifndef FVM_ANE_ZIP_FIXTURE_HPP
#define FVM_ANE_ZIP_FIXTURE_HPP /* Test-only builder / Сборка для тестов. */
#include "../avm2_fixture.hpp"
#include "zlib.h"

namespace ane_test
{
using avm2_test::Bytes;


/* EN: Append word to bytes in ZIP little-endian order.
 * RU: Добавить word в bytes в порядке little-endian ZIP. */
inline void put16(Bytes &bytes, size_t word)
{
    bytes.push_back(static_cast<unsigned char>(word));
    bytes.push_back(static_cast<unsigned char>(word >> 8));
}


/* EN: Append a low 32-bit field to bytes.
 * RU: Добавить младшие 32 бита поля в bytes. */
inline void put32(Bytes &bytes, unsigned long word)
{
    put16(bytes, word);
    put16(bytes, word >> 16);
}


/* EN: Encode one short fixture with raw DEFLATE, returning empty on error.
 * RU: Сжать непустой образец raw DEFLATE, вернуть пустой буфер при ошибке. */
inline Bytes pack(const Bytes &plain)
{
    Bytes result(compressBound(plain.size()));
    z_stream stream;
    std::memset(&stream, 0, sizeof(stream));
    if (deflateInit2(&stream, Z_BEST_SPEED, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY) != Z_OK)
    {
        return Bytes();
    }
    stream.next_in = const_cast<Bytef *>(&plain[0]);
    stream.avail_in = static_cast<uInt>(plain.size());
    stream.next_out = &result[0];
    stream.avail_out = static_cast<uInt>(result.size());
    int status = deflate(&stream, Z_FINISH);
    result.resize(stream.total_out);
    deflateEnd(&stream);
    return status == Z_STREAM_END ? result : Bytes();
}


/* EN: Accumulate separate local and central records for controlled test edits.
 * RU: Накапливать отдельно записи и каталог для управляемых изменений в тесте. */
struct Archive
{
    Bytes local;      /* Headers, payloads, trailers / Заголовки, данные, хвосты. */
    Bytes central;    /* Central records / Записи каталога. */
    size_t count;     /* Member count / Число записей. */


    /* EN: Start an empty archive. RU: Начать пустой архив. */
    Archive() : count(0)
    {
    }


    /* EN: Append named plain bytes, optionally deflated with a signatureless
     * stream trailer. Reject empty fixture inputs and compression failure.
     * RU: Добавить именованные данные с необязательным сжатием и потоковым
     * хвостом без сигнатуры. Отказ при пустом вводе или ошибке сжатия. */
    bool add(const std::string &name, const Bytes &plain, bool compressed)
    {
        if (plain.empty())
        {
            return false;
        }
        const Bytes bytes = compressed ? pack(plain) : plain;
        if (bytes.empty())
        {
            return false;
        }
        const unsigned long crc = crc32(0, &plain[0], static_cast<uInt>(plain.size()));
        const size_t offset = local.size();
        put32(local, 0x04034b50UL);
        put32(central, 0x02014b50UL);
        put16(central, 20);
        for (int i = 0; i < 2; ++i)
        {
            Bytes &part = i ? central : local;
            put16(part, 20);
            put16(part, compressed ? 8 : 0);
            put16(part, compressed ? 8 : 0);
            put32(part, 0);
            put32(part, compressed && !i ? 0 : crc);
            put32(part, compressed && !i ? 0 : bytes.size());
            put32(part, compressed && !i ? 0 : plain.size());
            put16(part, name.size());
            put16(part, 0);
            if (i)
            {
                part.insert(part.end(), 10, 0);
                put32(part, offset);
            }
            part.insert(part.end(), name.begin(), name.end());
        }
        local.insert(local.end(), bytes.begin(), bytes.end());
        if (compressed)
        {
            put32(local, crc);
            put32(local, bytes.size());
            put32(local, plain.size());
        }
        ++count;
        return true;
    }


    /* EN: Return an independent archive with a complete central directory.
     * RU: Вернуть независимый архив с полным каталогом. */
    Bytes finish() const
    {
        Bytes result(local);
        result.insert(result.end(), central.begin(), central.end());
        put32(result, 0x06054b50UL);
        put32(result, 0);
        put16(result, count);
        put16(result, count);
        put32(result, central.size());
        put32(result, local.size());
        put16(result, 0);
        return result;
    }
};
}
#endif
