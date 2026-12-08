/* Copyright (c) 2026 bhgv
 * EN: Publish copied asset requests and return editor VFS replies to the debug guest.
 * RU: Публиковать скопированные запросы ресурсов и возвращать гостю ответы VFS редактора.
 */
#include "player_preview_debug_state.hpp"
#include "../source_debug_constants.h"
#include <cstring>
#include <new>

namespace
{


/* EN: Validate a matching reply and transfer only detached buffers under the latch.
 * RU: Проверить соответствующий ответ и передать под блокировкой независимые буферы. */
FVM_Result asset_reply(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args, FVM_Value *out, void *borrowed)
{
    fvm_value_boolean(out, false);
    if (argc != 3 || args[0].type != FVM_VALUE_NUMBER || args[0].number < 1 ||
        args[0].number > 4294967295.0 || args[1].type != FVM_VALUE_STRING || args[2].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<unsigned char> swf, swd;
    try
    {
        if (fvm_paired_preview_bytes(args[1], swf))
        {
            if (!fvm_paired_hex_bytes(args[2], FVM_SWD_MAX_BYTES, swd))
            {
                swd.clear();
            }
        }
        else
        {
            swf.clear();
        }
    }
    catch (const std::bad_alloc &)
    {
        swf.clear();
        swd.clear();
    }
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    DebugAssetMailbox &pipe = movie.assets;
    fvm_port_sync_lock(movie.sync);
    const bool accepted = !movie.cancel && !movie.failed && pipe.path_size && !pipe.answered &&
        args[0].number == pipe.ticket;
    if (accepted)
    {
        pipe.swf.swap(swf);
        pipe.swd.swap(swd);
        pipe.answered = true;
        fvm_port_sync_signal_all(movie.sync);
    }
    fvm_port_sync_unlock(movie.sync);
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}
}


/* EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_Result fvm_debug_asset_reply_install(FVM_Context *owner, FVM_Object *handle, MovieDebug *movie)
{
    return fvm_object_define_method_rooted(owner, handle, "assetReply", asset_reply, movie, handle);
}


/* EN/RU: See player_debug_assets.hpp. / См. player_debug_assets.hpp. */
FVM_Result fvm_debug_asset_poll(FVM_Context *owner, FVM_Object *handle, MovieDebug &movie)
{
    DebugAssetMailbox &pipe = movie.assets;
    char path[debug_asset_path_limit + 1];
    size_t length = 0;
    unsigned long ticket = 0;
    fvm_detail::vector<char> sources;
    fvm_port_sync_lock(movie.sync);
    if (pipe.path_size && pipe.ticket != pipe.seen)
    {
        ticket = pipe.ticket;
        length = pipe.path_size;
        std::memcpy(path, pipe.path, length);
    }
    pipe.sources.swap(sources);
    fvm_port_sync_unlock(movie.sync);
    FVM_Result result = FVM_OK;
    if (length)
    {
        result = fvm_paired_movie_text(owner, handle, "assetPath", path, length);
        if (result == FVM_OK)
        {
            FVM_Value token;
            fvm_value_number(&token, ticket);
            result = fvm_object_set(owner, handle, "assetTicket", &token);
            pipe.seen = ticket;
        }
    }
    if (result == FVM_OK && !sources.empty())
    {
        result = fvm_paired_movie_text(owner, handle, "assetSources", sources.begin(), sources.size());
    }
    return result;
}
