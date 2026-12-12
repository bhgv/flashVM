/* Copyright (c) 2026 bhgv
 * EN: Import a validated SWF into the context or a standalone MovieClip.
 * RU: Импорт проверенного SWF в контекст или отдельный MovieClip.
 */
#include "timeline.hpp"
#include "../core/source_origin.hpp"
#include "../standard/text_constants.h"
#include "sound_source.hpp"
#include "decode.hpp"
#include "font.hpp"
#include "../avm2/domain_resource.hpp"
#include "../standard/movieclip_content.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/swf_stream_sound.h"
#include "flashvm/movieclip.h"
#include <cstring>
#include <new>

using namespace fvm_swf;

namespace
{


/* [GC:] EN: Keep the resolved libraries and byte budget of one import operation.
 * RU: Удерживать разрешённые библиотеки и общий бюджет байтов одного импорта. */
struct ImportSession
{
    FVM_Context *context;                              /* Borrowed context on the VM owner thread. */
    size_t remaining;                                 /* Budget for SWF bytes, ABC plans and prepared assets. */
    fvm_detail::vector<fvm_detail::string> active;     /* Canonical dependency stack for cycle detection. */
    fvm_detail::map<fvm_detail::string, FVM_Object *> libraries; /* Borrowed graphs under the import barrier. */
    FVM_SWFSharedFonts shared_fonts;                     /* Original wire for imported static glyph runs. */


    /* EN: Prepare an owner-thread import for context c. / RU: Начать импорт в потоке владельца c. */
    explicit ImportSession(FVM_Context *c) : context(c),
        remaining(c->runtime->config.memory_limit_bytes ? (size_t)c->runtime->config.memory_limit_bytes :
            (size_t)FVM_SWF_DEFAULT_LIMIT)
    {
        context->swf_importing = true;
    }


    /* EN: Restore the context's entry state. / RU: Восстановить возможность входа в контекст. */
    ~ImportSession()
    {
        context->swf_importing = false;
    }
};


/* EN: Own a reader result through decode and release it even on a failed fetch.
 * RU: Удерживать результат чтения до декодирования и освобождать также при ошибке. */
struct LibrarySource
{
    FVM_SWFLibrarySource value; /* Borrowed bytes and optional cleanup returned by the reader. */


    /* EN: Start with no owned resource. / RU: Начать без ресурса. */
    LibrarySource()
    {
        std::memset(&value, 0, sizeof(value));
    }


    /* EN: Release the reader lease on the same thread. / RU: Завершить заимствование в том же потоке. */
    ~LibrarySource()
    {
        if (value.release)
        {
            value.release(value.release_userdata);
        }
    }
};


/* [GC:] EN: See the import_movie definition below. / RU: См. определение import_movie ниже. */
FVM_Result import_movie(ImportSession &session, const void *input, size_t size, const char *name,
    unsigned long flags, const char *location, FVM_Object **out, bool detached_audio = false,
    bool library_only = false);


/* [GC:] EN: Resolve one library relative to base and return its private dictionary.
 * Release the source before returning. Reuse a previously imported canonical location.
 * RU: Разрешить библиотеку относительно base и вернуть её словарь. Освободить
 * источник перед возвратом. Повторно использовать словарь по каноническому пути. */
FVM_Result resolve_library(ImportSession &session, const char *base, const fvm_detail::string &reference,
    FVM_Object *&library)
{
    FVM_Context *c = session.context;
    if (!c->swf_library_reader)
    {
        return FVM_UNSUPPORTED;
    }
    if (session.active.size() >= FVM_SWF_IMPORT_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }
    LibrarySource source;
    FVM_Result result = c->swf_library_reader(base, reference.c_str(), &source.value, c->swf_library_userdata);
    if (result != FVM_OK)
    {
        return result;
    }
    const char *location = source.value.location;
    if (!source.value.bytes || !source.value.size || !location || !*location ||
        std::strlen(location) > FVM_SWF_IMPORT_LOCATION_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_detail::string canonical(location);
    for (size_t i = 0; i < session.active.size(); ++i)
    {
        if (session.active[i] == canonical)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const fvm_detail::map<fvm_detail::string, FVM_Object *>::const_iterator cached = session.libraries.find(canonical);
    if (cached != session.libraries.end())
    {
        library = cached->second;
        return FVM_OK;
    }
    FVM_Object *root = 0;
    session.active.push_back(canonical);
    result = import_movie(session, source.value.bytes, source.value.size, "_root", 0, location, &root, false, true);
    session.active.pop_back();
    if (result == FVM_OK)
    {
        library = root->resource_result.object->properties["library"].object;
        session.libraries[canonical] = library;
    }
    return result;
}


/* [GC:] EN: Bind the importer's requested names under its import barrier.
 * RU: Связать запрошенные имена под барьером импорта текущего фильма. */
FVM_Result resolve_names(ImportSession &session, const char *base, const fvm_detail::vector<ImportBatch> &requests,
    fvm_detail::vector<ImportedSymbol> &symbols)
{
    fvm_detail::map<fvm_detail::string, FVM_Object *> by_reference;
    for (size_t i = 0; i < requests.size(); ++i)
    {
        const ImportBatch &request = requests[i];
        FVM_Object *&library = by_reference[request.reference];
        if (!library)
        {
            const FVM_Result result = resolve_library(session, base, request.reference, library);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties;
        FVM_Object *names = library->properties["exports"].object;
        const Properties::const_iterator font_names = library->properties.find(FVM_TEXT_LIBRARY_FONT_EXPORTS_KEY);
        for (size_t j = 0; j < request.names.size(); ++j)
        {
            const fvm_detail::string &name = request.names[j].name;
            const Properties::const_iterator visual = names->properties.find(name);
            FVM_Object *definition = visual != names->properties.end() ? visual->second.object : 0;
            const bool font = !definition;
            if (font && font_names != library->properties.end())
            {
                const Properties &fonts = font_names->second.object->properties;
                const Properties::const_iterator match = fonts.find(name);
                if (match != fonts.end())
                {
                    definition = match->second.object;
                }
            }
            if (!definition)
            {
                return FVM_NOT_FOUND;
            }
            ImportedSymbol symbol;
            symbol.local = request.names[j];
            symbol.definition = definition;
            symbol.library = library;
            symbol.font = font;
            symbols.push_back(symbol);
        }
    }
    return FVM_OK;
}


/* EN: Validate timelines and resolve dependencies of location before publishing out.
 * input borrows size bytes. Null input uses the context's canonical movie.
 * detached_audio retains this root's streams. library_only imports a dictionary without ABC execution.
 * RU: Проверить шкалы и разрешить зависимости location до публикации out.
 * input заимствует size байтов, нулевой input берёт фильм контекста.
 * detached_audio удерживает собственные потоки звука. library_only импортирует словарь без исполнения ABC. */
FVM_Result import_movie(ImportSession &session, const void *input, size_t size, const char *name,
    unsigned long flags, const char *location, FVM_Object **out, bool detached_audio, bool library_only)
{
    FVM_Context *c = session.context;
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
        const size_t limit = session.remaining;
        FVM_Result r = FVM_OK;
        FVM_AVM2Movie plan;
        FVM_Object *domain = input ? 0 : c->avm2_pending;
        if (input)
        {
            r = fvm_swf_decode(input, size, limit, decoded, &info, library_only ? 0 : &plan);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        const fvm_detail::vector<unsigned char> &parsed = input ? decoded : c->swf_bytes;
        if (parsed.size() != info.declared_length)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (parsed.size() > session.remaining)
        {
            return FVM_OUT_OF_MEMORY;
        }
        session.remaining -= parsed.size();
        const FVM_AVM2Movie *retained = domain ? fvm_avm2_domain_plan(domain) : &plan;
        const size_t domain_bytes = fvm_avm2_domain_bytes(*retained);
        if (domain_bytes > session.remaining)
        {
            return FVM_OUT_OF_MEMORY;
        }
        session.remaining -= domain_bytes;
        if (flags & FVM_SWF_IMPORT_MUTE_ROOT_STREAMS)
        { /* [GC:] Inspection borrows canonical bytes without publishing managed state. */
            if (!c->swf_loaded || !fvm_debug_same_movie(parsed, c->swf_bytes))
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
        size_t start = 8 + (5 + 4 * (parsed[8] >> 3) + 7) / 8 + 4;
        fvm_detail::map<unsigned long, bool> known;
        FVM_SWFTextResources text;
        FVM_SWFVideos videos;
        FVM_SWFMorphs morphs;
        FVM_SWFButtonResources buttons;
        {
            const FVM_SWFSoundSource source = {&parsed, &info};
            FVM_SWFSoundSourceScope sound(c, detached_audio ? &source : 0);
            r = inspect_timeline(c,
                                 parsed,
                                 start,
                                 parsed.size(),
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
                                 (flags & FVM_SWF_IMPORT_MUTE_ROOT_STREAMS) != 0, 0, detached_audio,
                                 retained->enabled);
        }
        if (r != FVM_OK)
        {
            return r;
        }


        /* [GC:] Hold a native-call barrier until the unpublished clip owns its entire library. */
        FVM_NativeCallGuard guard(c);
        fvm_detail::vector<ImportedSymbol> resolved;
        r = resolve_names(session, location, main_timeline.imports, resolved);
        if (r != FVM_OK)
        {
            return r;
        }
        r = fvm_swf_finish_static_text(resolved, session.shared_fonts, text, shapes);
        if (r != FVM_OK)
        {
            return r;
        }
        FVM_Object *clip = 0, *frames = 0;
        r = fvm_movieclip_create(c, name, info.frame_count, &clip);
        if (r != FVM_OK)
        {
            return r;
        }
        const FVM_DebugMovie debug(c, input ? &decoded : 0, main_timeline.document.debug_id != 0);
        const fvm_detail::vector<unsigned char> &bytes = debug.bytes();
        const unsigned long debug_image = debug.image();
        r = build_library(c, bytes, info.version, sprites, exports, shapes, bitmaps, text, videos, morphs, buttons,
            resolved, clip, &session.remaining, debug_image);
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
        /* Context and independently loaded SWFs can reuse the same character numbers. */
        fvm_value_number(&library->properties["context_movie"], !input);
        fvm_swf_keep_shared_fonts(library, exports, text, session.shared_fonts);
        library->properties["initializers"] = managed(initializers);
        for (size_t i = 0; i < main_timeline.initializers.size(); ++i)
        {
            const ActionRange &range = main_timeline.initializers[i];
            const FVM_DebugOrigin origin = {debug_image, range.offset, range.size};
            r = store_block(c, initializers, (unsigned long)i, bytes.begin() + range.offset, range.size, &origin);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        FVM_Object *definitions =
            clip->resource_result.object->properties["library"].object->properties["sprites"].object;
        r = build_frames(c, bytes, main_timeline, definitions, &frames, &session.remaining, debug_image);
        if (r != FVM_OK)
        {
            return r;
        }
        if (detached_audio && main_timeline.sound_source)
        {
            FVM_Value separate;
            fvm_value_number(&separate, 1);
            frames->properties["detached_sound_source"] = separate;
        }
        /* [GC:] Replace the initially empty frame table with fully linked managed definitions. */
        clip->resource_result.object->properties["frames"] = managed(frames);
        r = fvm_movieclip_record_content(
            c, clip->resource_result.object, FVM_MOVIECLIP_CONTENT_SWF, size, bytes.size(), info.version, 0, 0);
        if (r != FVM_OK)
        {
            return r;
        }
        if (*location)
        {
            r = fvm_movieclip_set_source(c, clip, location, std::strlen(location));
            if (r != FVM_OK)
            {
                return r;
            }
        }
        if (plan.enabled)
        {
            r = fvm_avm2_make_domain(c, plan, &domain);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        if (domain)
        {
            fvm_avm2_bind_domain(clip->resource_result.object, library, domain);
        }
        *out = clip;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
}


/* [GC:] EN/RU: See import_assets.hpp. / См. import_assets.hpp. */
FVM_Result fvm_swf::import_from(FVM_Context *context, const void *bytes, size_t size, const char *name,
    unsigned long flags, const char *location, FVM_Object **out, bool detached_audio)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!context || context->swf_importing || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        ImportSession session(context);
        const char *base = location ? location : context->swf_library_base.c_str();
        if (*base)
        {
            session.active.push_back(fvm_detail::string(base));
        }
        return import_movie(session, bytes, size, name, flags, base, out, detached_audio);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See decode.hpp. / См. decode.hpp. */
FVM_Result fvm_movieclip_import_loaded(FVM_Context *c, unsigned long flags, FVM_Object **out)
{
    return import_from(c, 0, c->swf_source_size, "_root", flags, 0, out);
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
    return import_from(c, input, size, name, flags, 0, out);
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
                !(flags >= 0 && flags <= FVM_SWF_FILE_ATTRIBUTES_VALID_FLAGS) ||
                flags != (unsigned long)flags ||
                ((unsigned long)flags & ~(FVM_SWF_FILE_ATTRIBUTES_PLAYBACK_FLAGS | FVM_SWF_FILE_ATTRIBUTES_AS3)))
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
