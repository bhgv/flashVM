/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share native dictionary frames between timeline placements and script-created clips.
 * RU: Переиспользовать кадры словаря в размещённых и созданных скриптом клипах.
 */
#include "movieclip_construction.hpp"
#include "movieclip_button.hpp"
#include "movieclip_sound.hpp"
#include "movieclip_storage.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/movieclip.h"

using namespace fvm_movieclip_storage;


/* EN/RU: See movieclip_construction.hpp. / См. movieclip_construction.hpp. */
FVM_Result fvm_movieclip_copy_symbol_frames(FVM_Object *clip, FVM_Object *source)
{
    FVM_Object *data = 0, *frames = 0;
    FVM_Result result = state(clip, data);
    if (result == FVM_OK)
    {
        result = private_object(data, "frames", frames);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    frames->indexed = source->indexed;
    fvm_movieclip_sound_copy_binding(source, frames);
    return FVM_OK;
}


/* EN/RU: See movieclip_construction.hpp. / См. movieclip_construction.hpp. */
FVM_Result fvm_movieclip_create_symbol(FVM_Context *context, FVM_Object *library, unsigned long id, FVM_Object **out)
{
    *out = 0;
    FVM_Object *prototype = 0, *definitions = 0, *frames = 0;
    if (!library || library->owner != context || private_object(library, "prototype", prototype) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *symbol = 0;
    unsigned long count = 1;
    if (id)
    {
        if (private_object(library, "sprites", definitions) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Slots::const_iterator definition = definitions->indexed.find(id);
        if (definition == definitions->indexed.end() || definition->second.type != FVM_VALUE_OBJECT ||
            !definition->second.object)
        {
            return FVM_NOT_FOUND;
        }
        symbol = definition->second.object;
        if (integer_field(symbol, "total", FVM_MOVIECLIP_MAX_FRAMES, count) != FVM_OK ||
            private_object(symbol, "frames", frames) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_NativeCallGuard guard(context);
    FVM_Object *artwork = library;
    FVM_Value origin;
    fvm_value_undefined(&origin);
    if (symbol && symbol->properties.find("import_library") != symbol->properties.end())
    {
        FVM_Object *provider = 0;
        if (private_object(symbol, "import_library", artwork) != FVM_OK ||
            private_object(artwork, "root", provider) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result source = fvm_movieclip_get_source(context, provider, &origin);
        if (source != FVM_OK && source != FVM_NOT_FOUND)
        {
            return source;
        }
    }
    FVM_Object *clip = 0;
    FVM_Result result = fvm_movieclip_make_intrinsic(context, "", count ? static_cast<unsigned int>(count) : 1, prototype, &clip);
    if (result == FVM_OK && frames)
    {
        result = fvm_movieclip_copy_symbol_frames(clip, frames);
    }
    if (result == FVM_OK)
    {
        FVM_Object *data = clip->resource_result.object;
        data->properties.set("library", object(artwork));
        if (origin.type == FVM_VALUE_STRING)
        {
            data->properties.set("source_base", origin);
        }
        const bool button = symbol && symbol->properties.find("button_actions") != symbol->properties.end();
        if (artwork != library || button)
        {
            data->properties.set("scene_symbol", object(symbol));
        }
        if (button)
        {
            fvm_movieclip_init_button(clip, data, symbol);
        }
        *out = clip;
    }
    return result;
}
