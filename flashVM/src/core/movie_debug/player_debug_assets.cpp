/* Copyright (c) 2026 bhgv
 * EN: Request SWFs from the owning editor and import them at the guest's safe points.
 * RU: Запрашивать SWF у редактора и импортировать в безопасных точках гостя.
 */
#include "player_preview_debug_state.hpp"
#include "../source_origin.hpp"
#include "flashvm/avm1.h"
#include "flashvm/avm1_movie_loader.h"
#include "flashvm/execution.h"
#include "flashvm/gc.h"
#include "../source_debug_view.h"
#include <cstdio>
#include <cstring>

namespace
{
#include "player_debug_asset_bindings.inc"

const size_t source_transfer_limit = 2097152; /* Bound the pending embedded source text on the editor. */


/* EN: Encode added SWD sources with exact local selectors and one hex body per line.
 * RU: Кодировать добавленные исходники SWD с точными номерами и телами в hex. */
void append_sources(FVM_Context *context, size_t before, fvm_detail::vector<char> &rows)
{
    size_t after = 0;
    fvm_debug_source_count(context, &after);
    for (size_t i = before; i < after; ++i)
    {
        unsigned long unit = 0;
        const char *path = 0, *text = 0;
        size_t path_size = 0, text_size = 0;
        if (fvm_debug_source_at(context, i, &unit, &path, &path_size, &text, &text_size) != FVM_OK ||
            rows.size() + 40 + path_size + 2 * text_size > source_transfer_limit)
        {
            continue;
        }
        char prefix[40];
        const size_t length = (size_t)std::sprintf(prefix, "%lu ", unit);
        for (size_t j = 0; j < length; ++j)
        {
            rows.push_back(prefix[j]);
        }
        for (size_t j = 0; j < text_size; ++j)
        {
            const char *digits = "0123456789abcdef";
            const unsigned char value = (unsigned char)text[j];
            rows.push_back(digits[value >> 4]);
            rows.push_back(digits[value & 15]);
        }
        rows.push_back('\t');
        for (size_t j = 0; j < path_size; ++j)
        {
            rows.push_back((unsigned char)path[j] < 32 ? ' ' : path[j]);
        }
        rows.push_back('\n');
    }
}
}


/* EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_PlayerDebugAssets::FVM_PlayerDebugAssets(PairedMovieGuest &guest, MovieDebug &movie)
    : guest_(guest), movie_(movie), queue_(), front_(0), count_(0), ticket_(0)
{
}


/* [GC:] EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_PlayerDebugAssets::~FVM_PlayerDebugAssets()
{
    while (count_)
    {
        pop();
    }
}


/* [GC:] EN: Remove the completed request and release its registered roots.
 * RU: Удалить завершённый запрос и освободить закреплённые корни. */
void FVM_PlayerDebugAssets::pop()
{
    const Load &load = queue_[front_];
    fvm_gc_unpin(guest_.context, load.target);
    if (load.observer)
    {
        fvm_gc_unpin(guest_.context, load.observer);
    }
    front_ = (front_ + 1) % debug_asset_slots;
    --count_;
}


/* EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_Result FVM_PlayerDebugAssets::bind()
{
    FVM_Context *context = guest_.context;
    FVM_Value constructor, prototype;
    FVM_Result result = fvm_get_global(context, "MovieClip", &constructor);
    if (result != FVM_OK || constructor.type != FVM_VALUE_OBJECT)
    {
        return FVM_ERROR;
    }
    result = fvm_object_get(context, constructor.object, "prototype", &prototype);
    if (result != FVM_OK || prototype.type != FVM_VALUE_OBJECT)
    {
        return FVM_ERROR;
    }
    result = fvm_object_define_method_rooted(context, prototype.object, "loadMovie", load_method, this, 0);
    if (result == FVM_OK)
    {
        result = fvm_register_function(context, "loadMovie", load_global, this);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_url_rooted(context, load_url, this, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_movie_request(context, observe_load, this);
    }
    return result;
}


/* [GC:] EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_Result FVM_PlayerDebugAssets::push(FVM_Object *target, const FVM_Value &url)
{
    if (url.type != FVM_VALUE_STRING || !fvm_value_string_size(&url))
    {
        return FVM_OK;
    }
    const FVM_Result result = queue(target, 0, url.string, fvm_value_string_size(&url));
    return result == FVM_UNSUPPORTED ? FVM_OK : result;
}


/* [GC:] EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_Result FVM_PlayerDebugAssets::queue(FVM_Object *target, FVM_Object *observer, const char *path, size_t length)
{
    if (length > debug_asset_path_limit || count_ == debug_asset_slots)
    {
        return FVM_UNSUPPORTED;
    }
    for (size_t i = 0; i < length; ++i)
    {
        const unsigned char ch = (unsigned char)path[i];
        if (ch < 32 || ch == ':' || ch == '?' || ch == '#' || ch == '\\')
        {
            return FVM_UNSUPPORTED;
        }
    }
    FVM_Context *context = guest_.context;
    FVM_Value base;
    size_t prefix = 0;
    FVM_AVM1TargetInfo info;
    info.struct_size = sizeof(info);
    if (length && *path != '/' && fvm_avm1_get_target_info(context, &info) == FVM_OK && info.base_clip &&
        fvm_movieclip_get_source(context, info.base_clip, &base) == FVM_OK)
    {
        prefix = fvm_value_string_size(&base);
        while (prefix && base.string[prefix - 1] != '/')
        {
            --prefix;
        }
    }
    if (prefix + length > debug_asset_path_limit)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result result = fvm_gc_pin(context, target);
    if (result == FVM_OK && observer)
    {
        result = fvm_gc_pin(context, observer);
        if (result != FVM_OK)
        {
            fvm_gc_unpin(context, target);
        }
    }
    if (result == FVM_OK)
    {
        Load &load = queue_[(front_ + count_) % debug_asset_slots];
        load.target = target;
        load.observer = observer;
        if (prefix)
        {
            std::memcpy(load.path, base.string, prefix);
        }
        if (length)
        {
            std::memcpy(load.path + prefix, path, length);
        }
        load.length = prefix + length;
        load.path[load.length] = '\0';
        ++count_;
    }
    return result;
}


/* [GC:] EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_Result FVM_PlayerDebugAssets::cycle(bool &changed)
{
    changed = false;
    if (!count_)
    {
        return FVM_OK;
    }
    FVM_Context *context = guest_.context;
    const Load &load = queue_[front_];
    if (!load.length)
    {
        const FVM_Result result = fvm_movieclip_unload(context, load.target);
        pop();
        changed = result == FVM_OK;
        return result;
    }
    DebugAssetMailbox &pipe = movie_.assets;
    fvm_detail::vector<unsigned char> swf, swd;
    fvm_port_sync_lock(movie_.sync);
    const bool ready = pipe.answered;
    if (ready)
    {
        swf.swap(pipe.swf);
        swd.swap(pipe.swd);
        pipe.answered = false;
        pipe.path_size = 0;
    }
    const bool start = !ready && !pipe.path_size;
    if (start)
    {
        std::memcpy(pipe.path, load.path, load.length + 1);
        pipe.path_size = load.length;
        pipe.ticket = ++ticket_;
        fvm_paired_debug_notice(movie_);
    }
    fvm_port_sync_unlock(movie_.sync);
    if (!ready)
    {
        return start && load.observer ? fvm_avm1_movie_load_event(context, load.observer, load.target,
            FVM_AVM1_MOVIE_LOAD_START, 0, 0, 0, 0) : FVM_OK;
    }
    int attached = 0;
    const bool imported = !swf.empty() &&
        fvm_movieclip_stage_attached(context, load.target, guest_.root, &attached) == FVM_OK && attached &&
        fvm_movieclip_replace_swf(context, load.target, swf.begin(), swf.size(), load.path, load.length) == FVM_OK;
    if (imported && !swd.empty())
    {
        size_t before = 0;
        fvm_debug_source_count(context, &before);
        if (fvm_debug_add_swd(context, swf.begin(), swf.size(), swd.begin(), swd.size()) == FVM_OK)
        {
            fvm_debug_tasks_refresh_sources(movie_.tasks, context);
            fvm_detail::vector<char> rows;
            append_sources(context, before, rows);
            if (!rows.empty())
            {
                fvm_port_sync_lock(movie_.sync);
                pipe.sources.swap(rows);
                fvm_paired_debug_notice(movie_);
                fvm_port_sync_unlock(movie_.sync);
            }
        }
    }
    FVM_Result result = FVM_OK;
    if (load.observer)
    {
        if (imported)
        {
            result = fvm_avm1_movie_load_event(context, load.observer, load.target,
                FVM_AVM1_MOVIE_LOAD_PROGRESS, swf.size(), swf.size(), 0, 0);
            if (result == FVM_OK &&
                fvm_movieclip_stage_attached(context, load.target, guest_.root, &attached) == FVM_OK && attached)
            {
                result = fvm_avm1_movie_load_event(context, load.observer, load.target,
                    FVM_AVM1_MOVIE_LOAD_COMPLETE, swf.size(), swf.size(), 0, 0);
            }
        }
        else
        {
            result = fvm_avm1_movie_load_event(context, load.observer, load.target,
                FVM_AVM1_MOVIE_LOAD_ERROR, 0, 0, swf.empty() ? "URLNotFound" : "LoadNeverCompleted", 0);
        }
    }
    pop();
    changed = imported;
    return result;
}
