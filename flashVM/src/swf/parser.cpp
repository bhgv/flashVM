/* FlashVM: SWF file parsing and model access: parser.
 * File: src/swf/parser.cpp.
 */

#include "../swf/air_profile.hpp"
#include "format_constants.h"
#include "decode.hpp"
#include "document.hpp"
#include "avm2_profile.hpp"
#include "geometry.hpp"
#include <cstring>
#include <climits>
#include "zlib.h"
#include "../../external/lzma/decode.h"

namespace
{


/* Compute and return read16. */
unsigned int read16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}


/* Compute and return read32. */
unsigned long read32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}


/* EN: Recognize the supported SWF 10 extension in a bounded Shape4 header.
 * RU: Найти поддерживаемое расширение SWF 10 в пределах заголовка Shape4. */
bool winding_shape(const unsigned char *data, size_t size)
{
    FVM_SWFReader reader(data, size);
    FVM_PathBounds bounds;
    return reader.integer(2) != 0 && fvm_swf_read_rect(reader, bounds) &&
        fvm_swf_read_rect(reader, bounds) && (reader.integer(1) & FVM_SWF_SHAPE4_WINDING) &&
        reader.good();
}


/* Compute and return inspect fws. */
FVM_Result inspect_fws(const unsigned char *p, size_t size, FVM_SWFInfo *info, FVM_AVM2Movie *avm2, size_t limit,
                       FVM_Object *scope)
{
    size_t rect_size = (5 + 4 * (p[8] >> 3) + 7) / 8;
    if ((p[8] >> 3) == 0 || rect_size > size - 8 || size - 8 - rect_size < 4)
    {
        return FVM_INVALID_ARGUMENT;
    }

    FVM_SWFInfo parsed;

    /* Computation / Вычисление и обновление состояния. */
    std::memset(&parsed, 0, sizeof(parsed));
    parsed.struct_size = sizeof(parsed);
    parsed.version = p[3];
    parsed.declared_length = read32(p + 4);
    size_t pos = 8 + rect_size;

    /* Computation / Вычисление и обновление состояния. */
    parsed.frame_rate_fixed8 = read16(p + pos);
    parsed.frame_count = read16(p + pos + 2);
    pos += 4;

    FVM_SWFDocument document;
    fvm_detail::vector<FVM_AVM2BlockSource> scripts;
    unsigned int frame = 1;
    FVM_SWFAVM2Profile profile;
    FVM_Result admission = FVM_OK;
    bool has_winding = false;
    while (pos < size)
    {
        if (size - pos < 2)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned int header = read16(p + pos);
        unsigned int code = header >> FVM_SWF_TAG_CODE_SHIFT;
        unsigned long length = header & FVM_SWF_TAG_LENGTH_MASK;
        pos += 2;
        if (length == FVM_SWF_TAG_LENGTH_MASK)
        {
            if (size - pos < 4)
            {
                return FVM_INVALID_ARGUMENT;
            }
            length = read32(p + pos);
            pos += 4;
        }
        if (length > size - pos)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if ((code == FVM_SWF_TAG_DEFINE_BITS_JPEG4 || code == FVM_SWF_TAG_DEFINE_FONT4) &&
            parsed.version < FVM_SWF_VERSION_10)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_SWFABC abc;
        abc.data = 0;
        FVM_Result document_status =
            fvm_swf_document_tag(code, parsed.version, p + pos, (size_t)length, parsed.tag_count == 0, document, &abc,
                                 parsed.frame_count);
        if (document_status != FVM_OK)
        {
            return document_status;
        }
        if (parsed.version == FVM_SWF_VERSION_10 && code == FVM_SWF_TAG_DEFINE_SHAPE4 &&
            winding_shape(p + pos, length))
        {
            has_winding = true;
        }
        if (avm2 && (document.attributes & FVM_SWF_FILE_ATTRIBUTES_AS3))
        {
            avm2->swf_version = parsed.version;
            avm2->enabled = true;
            if ((abc.data || code == FVM_SWF_TAG_SYMBOL_CLASS) && frame > parsed.frame_count)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (admission == FVM_OK)
            {
                admission = (parsed.version >= FVM_SWF_ABC_MIN_VERSION &&
                             (parsed.version <= FVM_SWF_AVM2_PLAYBACK_MAX_VERSION || fvm_air::retained(parsed.version))) ?
                    profile.accept(code, p + pos, length, frame, scripts.size(), limit) : FVM_UNSUPPORTED;
                if (admission != FVM_OK && admission != FVM_UNSUPPORTED)
                {
                    return admission;
                }
            }
            if (abc.data && admission == FVM_OK)
            {
                if (limit < sizeof(FVM_AVM2BlockSource))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                const FVM_AVM2BlockSource source = {abc.data, abc.size, abc.layout, frame, abc.lazy};
                scripts.push_back(source);
                limit -= sizeof(FVM_AVM2BlockSource);
            }
        }
        ++parsed.tag_count;
        if (code == FVM_SWF_TAG_DO_ACTION)
        {
            ++parsed.action_tag_count;
        }
        pos += (size_t)length;
        if (code == FVM_SWF_TAG_END)
        { /* End is a zero-length tag and must terminate the file. */
            if (length != 0 || pos != size)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Result document_status = fvm_swf_document_finish(document, avm2 && avm2->enabled);
            if (document_status != FVM_OK)
            {
                return document_status;
            }
            /* EN: The AVM2 profile has its own admission boundary; do not require a Shape4
             * winding flag in an otherwise valid AVM2 movie.
             * RU: У AVM2 отдельная граница допуска; обычному фильму AVM2 не нужен флаг Shape4. */
            if (parsed.version > FVM_SWF_AVM1_PLAYBACK_MAX_VERSION &&
                (!has_winding || parsed.version > FVM_SWF_VERSION_13) &&
                !(avm2 && avm2->enabled))
            {
                return FVM_UNSUPPORTED;
            }
            if (avm2 && avm2->enabled && (!parsed.frame_count || frame != parsed.frame_count + 1U))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (avm2 && avm2->enabled && admission == FVM_OK)
            {
                admission = fvm_avm2_prepare(*avm2, scripts, profile.symbols, limit, scope);
            }
            if (admission == FVM_OK)
            {
                *info = parsed;
            }
            return admission;
        }
        if (code == FVM_SWF_TAG_SHOW_FRAME)
        {
            if (length)
            {
                return FVM_INVALID_ARGUMENT;
            }
            ++frame;
        }
    }
    return FVM_INVALID_ARGUMENT;
}
} // namespace


/* EN/RU: See decode.hpp. / См. decode.hpp. */
FVM_Result fvm_swf_inspect_canonical(const unsigned char *data, size_t size, FVM_SWFInfo *info)
{
    if (!data || size < 14 || !info || info->struct_size != sizeof(*info) ||
        data[0] != 'F' || data[1] != 'W' || data[2] != 'S' ||
        data[3] < FVM_SWF_VERSION_1 || (data[3] > FVM_SWF_SCENE_PLAYBACK_MAX_VERSION && !fvm_air::retained(data[3])) ||
        read32(data + 4) != size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return inspect_fws(data, size, info, 0, 0, 0);
}


/* Decode swf. */
FVM_Result
fvm_swf_decode(const void *data, size_t size, size_t limit, fvm_detail::vector<unsigned char> &bytes, FVM_SWFInfo *info,
               FVM_AVM2Movie *avm2, FVM_Object *scope, unsigned int air_version)
{
    const unsigned char *p = (const unsigned char *)data;
    if (!info || info->struct_size != sizeof(*info) || !p || size < 8)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (p[1] != 'W' || p[2] != 'S' || (p[0] != 'F' && p[0] != 'C' && p[0] != 'Z') || p[3] < FVM_SWF_VERSION_1 ||
        (air_version ? !avm2 || !fvm_air::retained(air_version) || p[3] != air_version :
            p[3] > FVM_SWF_SCENE_PLAYBACK_MAX_VERSION))
    {
        return FVM_UNSUPPORTED;
    }
    /* EN: Flash Player 7 and 8 also accept zlib-compressed SWF 5 movies.
     * RU: Flash Player 7 и 8 читают и фильмы SWF 5, сжатые zlib. */
    if (p[0] == 'C' && p[3] < FVM_SWF_VERSION_5)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* EN: ZWS stores a compressed length (excluding the five property
     * bytes) and one raw LZMA1 stream. Check the header before allocation.
     * RU: ZWS хранит длину сжатого потока (без пяти байтов свойств) и
     * один сырой поток LZMA1. Проверить заголовок до выделения. */
    if (p[0] == 'Z' && (p[3] < FVM_SWF_VERSION_13 || size < 22 ||
        read32(p + 8) != size - 17))
    {
        return FVM_INVALID_ARGUMENT;
    }

    unsigned long declared = read32(p + 4);
    if (declared < 14)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (declared > limit || declared > (size_t)-1 || ((air_version || p[0] == 'Z') && size > limit))
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (p[0] == 'F' && declared != size)
    {
        return FVM_INVALID_ARGUMENT;
    }

    try
    {
        fvm_detail::vector<unsigned char> decoded;
        decoded.resize((size_t)declared);
        if (p[0] == 'F')
        {
            std::memcpy(&decoded[0], p, size);
        }
        else if (p[0] == 'Z')
        {
            std::memcpy(&decoded[0], p, 8);
            decoded[0] = 'F';
            const FVM_Result status = fvm_lzma_decode(p + 12, p + 17, size - 17,
                &decoded[8], decoded.size() - 8, limit - decoded.size());
            if (status != FVM_OK)
            {
                return status;
            }
        }
        else
        {
            /* A bounded single zlib stream: reject truncation, extra streams,
             * trailing garbage and disagreement with SWF FileLength. */
            if (size - 8 > UINT_MAX || declared - 8 > UINT_MAX)
            {
                return FVM_UNSUPPORTED;
            }
            std::memcpy(&decoded[0], p, 8);
            decoded[0] = 'F';
            z_stream stream;
            std::memset(&stream, 0, sizeof(stream));
            stream.next_in = (Bytef *)(p + 8);
            stream.avail_in = (uInt)(size - 8);
            stream.next_out = &decoded[8];
            stream.avail_out = (uInt)(declared - 8);
            int status = inflateInit(&stream);
            if (status != Z_OK)
            {
                return status == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_ERROR;
            }
            status = inflate(&stream, Z_FINISH);
            bool complete = status == Z_STREAM_END && stream.avail_in == 0 && stream.total_out == declared - 8;
            inflateEnd(&stream);
            if (!complete)
            {
                return status == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
            }
        }
        FVM_Result result = inspect_fws(&decoded[0], decoded.size(), info, avm2, limit - decoded.size(), scope);
        if (result == FVM_OK)
        {
            bytes.swap(decoded);
        }
        return result;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Compute and return swf inspect. */
extern "C" FVM_Result fvm_swf_inspect(const void *data, size_t size, FVM_SWFInfo *info)
{
    fvm_detail::vector<unsigned char> bytes;
    FVM_AVM2Movie plan;
    return fvm_swf_decode(data, size, FVM_SWF_DEFAULT_LIMIT, bytes, info, &plan);
}


/* EN/RU: See flashvm/air.h / См. flashvm/air.h. */
extern "C" FVM_Result fvm_air_inspect(FVM_AIRProfile profile, const void *data, size_t size,
    size_t limit, FVM_SWFInfo *info)
{
    const unsigned int version = fvm_air::header(profile);
    if (!version || !limit || limit > FVM_SWF_DEFAULT_LIMIT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<unsigned char> bytes;
    FVM_AVM2Movie plan;
    return fvm_swf_decode(data, size, limit, bytes, info, &plan, 0, version);
}
