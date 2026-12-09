/* FlashVM: SWF file parsing and model access: parser.
 * File: src/swf/parser.cpp.
 */

#include "format_constants.h"
#include "decode.hpp"
#include "document.hpp"
#include "clip_action_constants.h"
#include "../avm2/initializer.hpp"
#include <cstring>
#include <climits>
#include "zlib.h"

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


/* EN: Allow static display and metadata tags that cannot attach AVM1 code.
 * RU: Разрешить статические ресурсы и метаданные без возможности подключения AVM1. */
bool avm2_tag(unsigned int tag, const unsigned char *data, size_t size)
{
    switch (tag)
    {
    case FVM_SWF_TAG_END:
    case FVM_SWF_TAG_SHOW_FRAME:
    case FVM_SWF_TAG_FILE_ATTRIBUTES:
    case FVM_SWF_TAG_DO_ABC:
    case FVM_SWF_TAG_DO_ABC_DEFINE:
    case FVM_SWF_TAG_SYMBOL_CLASS:
    case FVM_SWF_TAG_PRODUCT_INFO:
    case FVM_SWF_TAG_DEFINE_SHAPE:
    case FVM_SWF_TAG_DEFINE_SHAPE2:
    case FVM_SWF_TAG_DEFINE_SHAPE3:
    case FVM_SWF_TAG_DEFINE_SHAPE4:
    case FVM_SWF_TAG_PLACE_OBJECT:
    case FVM_SWF_TAG_REMOVE_OBJECT:
    case FVM_SWF_TAG_REMOVE_OBJECT2:
    case FVM_SWF_TAG_SET_BACKGROUND_COLOR:
    case FVM_SWF_TAG_FRAME_LABEL:
    case FVM_SWF_TAG_SCRIPT_LIMITS:
    case FVM_SWF_TAG_METADATA:
    case FVM_SWF_TAG_DEBUG_ID:
    case FVM_SWF_TAG_ENABLE_DEBUGGER2:
    case FVM_SWF_TAG_PROTECT:
        return true;
    case FVM_SWF_TAG_PLACE_OBJECT2:
    case FVM_SWF_TAG_PLACE_OBJECT3:
        return size && !(data[0] & FVM_SWF_PLACE_HAS_CLIP_ACTIONS);
    default:
        return false;
    }
}


/* EN: Defer linking until SymbolClass is read. The loader owns the borrowed ABC bytes.
 * RU: Отложить связывание до чтения SymbolClass. Байты ABC принадлежат загрузчику. */
struct FrameABC
{
    unsigned int frame; /* Frame that declares the block. */
    FVM_SWFABC abc;     /* Parsed table offsets and bounded borrowed data. */
};


/* EN: Verify all eligible blocks within limit and require a first-frame document class.
 * RU: Проверить блоки с лимитом limit и потребовать класс документа в первом кадре. */
FVM_Result link_avm2(FVM_AVM2Movie &movie, const FVM_SWFDocument &document,
                    const fvm_detail::vector<FrameABC> &scripts, size_t limit)
{
    if (document.character_classes)
    {
        return FVM_UNSUPPORTED;
    }
    for (size_t i = 0; i < scripts.size(); ++i)
    {
        const FrameABC &source = scripts[i];
        const FVM_SWFABC &abc = source.abc;
        const FVM_Result result = fvm_avm2_prepare(movie, source.frame, abc.data, abc.size, abc.layout,
                                                 abc.lazy, document.root_class, limit);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (document.root_class && movie.document_class.entry == (size_t)-1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* Compute and return inspect fws. */
FVM_Result inspect_fws(const unsigned char *p, size_t size, FVM_SWFInfo *info, FVM_AVM2Movie *avm2, size_t limit)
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
    fvm_detail::vector<FrameABC> scripts;
    unsigned int frame = 1;
    FVM_Result profile = FVM_OK;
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
        FVM_SWFABC abc;
        abc.data = 0;
        FVM_Result document_status =
            fvm_swf_document_tag(code, parsed.version, p + pos, (size_t)length, parsed.tag_count == 0, document, &abc);
        if (document_status != FVM_OK)
        {
            return document_status;
        }
        if (avm2 && (document.attributes & FVM_SWF_FILE_ATTRIBUTES_AS3))
        {
            avm2->enabled = true;
            if (abc.data && frame > parsed.frame_count)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (parsed.version != FVM_SWF_VERSION_9 || !avm2_tag(code, p + pos, (size_t)length))
            {
                profile = FVM_UNSUPPORTED;
            }
            if (abc.data && profile == FVM_OK)
            {
                if (limit < sizeof(FrameABC))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                const FrameABC source = {frame, abc};
                scripts.push_back(source);
                limit -= sizeof(FrameABC);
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
            if (parsed.version > FVM_SWF_AVM1_PLAYBACK_MAX_VERSION)
            {
                return FVM_UNSUPPORTED;
            }
            if (avm2 && avm2->enabled && (!parsed.frame_count || frame != parsed.frame_count + 1U))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (avm2 && avm2->enabled && profile == FVM_OK)
            {
                profile = link_avm2(*avm2, document, scripts, limit);
            }
            if (profile == FVM_OK)
            {
                *info = parsed;
            }
            return profile;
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
        data[3] < FVM_SWF_VERSION_1 || data[3] > FVM_SWF_AVM1_PLAYBACK_MAX_VERSION ||
        read32(data + 4) != size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return inspect_fws(data, size, info, 0, 0);
}


/* Decode swf. */
FVM_Result
fvm_swf_decode(const void *data, size_t size, size_t limit, fvm_detail::vector<unsigned char> &bytes, FVM_SWFInfo *info,
               FVM_AVM2Movie *avm2)
{
    const unsigned char *p = (const unsigned char *)data;
    if (!info || info->struct_size != sizeof(*info) || !p || size < 8)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (p[1] != 'W' || p[2] != 'S' || (p[0] != 'F' && p[0] != 'C') || p[3] < 1)
    {
        return FVM_UNSUPPORTED;
    }
    /* EN: Flash Player 7 and 8 also accept zlib-compressed SWF 5 movies.
     * RU: Flash Player 7 и 8 читают и фильмы SWF 5, сжатые zlib. */
    if (p[0] == 'C' && p[3] < FVM_SWF_VERSION_5)
    {
        return FVM_INVALID_ARGUMENT;
    }

    unsigned long declared = read32(p + 4);
    if (declared < 14)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (declared > limit || declared > (size_t)-1)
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
        FVM_Result result = inspect_fws(&decoded[0], decoded.size(), info, avm2, limit - decoded.size());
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
