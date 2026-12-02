/* Copyright (c) 2026 bhgv
 * EN: Import a validated SWF into the context or a standalone MovieClip.
 * RU: Импорт проверенного SWF в контекст или отдельный MovieClip.
 */
#include "timeline.hpp"
#include "decode.hpp"
#include "font.hpp"
#include "../standard/movieclip_content.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/swf_stream_sound.h"
#include "flashvm/movieclip.h"
#include <cstring>
#include <new>

using namespace fvm_swf;


/* EN: Validate all timelines and exports before creating out. A null input
 * selects c's canonical SWF. Otherwise borrow size source bytes for one decode.
 * RU: Проверить шкалы и экспорты до создания out. Пустой input выбирает
 * канонический SWF контекста. Иначе декодировать size заимствованных байтов. */
static FVM_Result import_movie(FVM_Context *c, const void *input, size_t size,
    const char *name, unsigned long flags, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    /* [GC:] Reject terminal/collector entry before even temporary decoder allocation. */
    if (!c || c->destroying || c->gc_collecting || c->gc_releasing || !name ||
        (flags & ~FVM_SWF_IMPORT_MUTE_ROOT_STREAMS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::vector<unsigned char> decoded;
        FVM_SWFInfo info = c->swf_info;
        info.struct_size = sizeof(info);
        unsigned long configured = c->runtime->config.memory_limit_bytes;
        size_t limit = configured ? (size_t)configured : (size_t)FVM_SWF_DEFAULT_LIMIT;
        FVM_Result r = FVM_OK;
        if (input)
        {
            r = fvm_swf_decode(input, size, limit, decoded, &info);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        const fvm_detail::vector<unsigned char> &bytes = input ? decoded : c->swf_bytes;
        if (bytes.size() != info.declared_length)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (flags & FVM_SWF_IMPORT_MUTE_ROOT_STREAMS)
        { /* [GC:] Inspection borrows canonical bytes without publishing managed state. */
            if (!c->swf_loaded || bytes.size() != c->swf_bytes.size() ||
                std::memcmp(bytes.begin(), c->swf_bytes.begin(), bytes.size()))
            {
                return FVM_INVALID_ARGUMENT;
            }
            size_t stream_count = 0;
            r = fvm_swf_stream_sound_count(c, &stream_count);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        Timeline main_timeline;
        main_timeline.frames = info.frame_count;
        fvm_detail::vector<Timeline> sprites;
        fvm_detail::vector<Export> exports;
        fvm_detail::vector<FVM_SWFShape> shapes;
        fvm_detail::vector<FVM_SWFBitmap> bitmaps;
        size_t start = 8 + (5 + 4 * (bytes[8] >> 3) + 7) / 8 + 4;
        fvm_detail::map<unsigned long, bool> known;
        FVM_SWFTextResources text;
        FVM_SWFVideos videos;
        FVM_SWFMorphs morphs;
        FVM_SWFButtonResources buttons;
        r = inspect_timeline(c,
                             bytes,
                             start,
                             bytes.size(),
                             info.version,
                             main_timeline,
                             &sprites,
                             &exports,
                             &shapes,
                             &bitmaps,
                             limit,
                             known,
                             &text,
                             videos,
                             morphs,
                             buttons,
                             (flags & FVM_SWF_IMPORT_MUTE_ROOT_STREAMS) != 0);
        if (r != FVM_OK)
        {
            return r;
        }


        /* [GC:] Hold a native-call barrier until the unpublished clip owns its entire library. */
        FVM_NativeCallGuard guard(c);
        FVM_Object *clip = 0, *frames = 0;
        r = fvm_movieclip_create(c, name, info.frame_count, &clip);
        if (r != FVM_OK)
        {
            return r;
        }
        r = build_library(c, bytes, info.version, sprites, exports, shapes, bitmaps, text, videos, morphs, buttons, clip);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] The root frame controls refer to the same dictionary identities as sprites. */
        /* [GC:] Store initializer bytecode in the library graph before publication.
         * Execution waits for first advance, after the host can install standard objects. */
        FVM_Object *initializers = 0;
        r = fvm_object_create(c, &initializers);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Object *library = clip->resource_result.object->properties["library"].object;
        library->properties["initializers"] = managed(initializers);
        for (size_t i = 0; i < main_timeline.initializers.size(); ++i)
        {
            const ActionRange &range = main_timeline.initializers[i];
            r = store_block(c, initializers, (unsigned long)i, bytes.begin() + range.offset, range.size);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        FVM_Object *definitions =
            clip->resource_result.object->properties["library"].object->properties["sprites"].object;
        r = build_frames(c, bytes, main_timeline, definitions, &frames);
        if (r != FVM_OK)
        {
            return r;
        }
        /* [GC:] Replace the initially empty frame table with fully linked managed definitions. */
        clip->resource_result.object->properties["frames"] = managed(frames);
        r = fvm_movieclip_record_content(
            c, clip->resource_result.object, FVM_MOVIECLIP_CONTENT_SWF, size, bytes.size(), info.version, 0, 0);
        if (r != FVM_OK)
        {
            return r;
        }
        *out = clip;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See decode.hpp. / См. decode.hpp. */
FVM_Result fvm_movieclip_import_loaded(FVM_Context *c, FVM_Object **out)
{
    return import_movie(c, 0, c->swf_source_size, "_root", 0, out);
}


/* EN: Import a separate movie from borrowed input, with optional import flags.
 * RU: Импортировать отдельный фильм из заимствованного input с флагами импорта. */
extern "C" FVM_Result fvm_movieclip_load_swf_ex(
    FVM_Context *c, const void *input, size_t size, const char *name, unsigned long flags, FVM_Object **out)
{
    if (!input)
    {
        if (out)
        {
            *out = 0;
        }
        return FVM_INVALID_ARGUMENT;
    }
    return import_movie(c, input, size, name, flags, out);
}


/* Preserve the strict default import contract for every existing embedding client. */
extern "C" FVM_Result
fvm_movieclip_load_swf(FVM_Context *c, const void *input, size_t size, const char *name, FVM_Object **out)
{
    return fvm_movieclip_load_swf_ex(c, input, size, name, 0, out);
}


/* Read neutral document records from private frame storage, without invoking script getters. */
extern "C" FVM_Result fvm_movieclip_swf_document_info(FVM_Context *c, FVM_Object *clip, FVM_SWFDocumentInfo *out)
{
    if (!c || !clip || clip->owner != c || clip->resource_kind != FVM_RESOURCE_MOVIECLIP ||
        !clip->resource_result_valid || clip->resource_result.type != FVM_VALUE_OBJECT ||
        !clip->resource_result.object || clip->resource_result.object->owner != c || !out ||
        out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Object *state = clip->resource_result.object;
        fvm_detail::map<fvm_detail::string, FVM_Value>::iterator found = state->properties.find("frames");
        if (found == state->properties.end() || found->second.type != FVM_VALUE_OBJECT || !found->second.object ||
            found->second.object->owner != c)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *frames = found->second.object;
        FVM_SWFDocumentInfo result;
        result.struct_size = sizeof(result);
        result.file_attributes_present = 0;
        result.file_attributes = 0;
        fvm_value_undefined(&result.metadata);
        found = frames->properties.find("swf_file_attributes");
        if (found != frames->properties.end())
        {
            const double flags = found->second.number;
            if (found->second.type != FVM_VALUE_NUMBER ||
                (flags != 0 && flags != FVM_SWF_FILE_ATTRIBUTES_METADATA && flags != FVM_SWF_FILE_ATTRIBUTES_NETWORK &&
                 flags != FVM_SWF_FILE_ATTRIBUTES_PLAYBACK_FLAGS))
            {
                return FVM_INVALID_ARGUMENT;
            }
            result.file_attributes_present = 1;
            result.file_attributes = (unsigned long)found->second.number;
        }
        found = frames->properties.find("swf_metadata");
        if (found != frames->properties.end())
        {
            if (found->second.type != FVM_VALUE_STRING || !(result.file_attributes & FVM_SWF_FILE_ATTRIBUTES_METADATA) ||
                fvm_validate_value(c, &found->second) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] The owning frame graph retains this counted string until its host root is released. */
            result.metadata = found->second;
        }
        else if (result.file_attributes & FVM_SWF_FILE_ATTRIBUTES_METADATA)
        {
            return FVM_INVALID_ARGUMENT;
        }
        *out = result;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
