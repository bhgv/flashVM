/* Copyright (c) 2026 bhgv
 * EN: Deliver authored sound events at real frame entry and button transitions.
 * RU: Доставка авторского звука при входе в кадр и переходах кнопки.
 */
#include "movieclip_sound.hpp"
#include "movieclip_sound_constants.h"
#include "movieclip_storage.hpp"
#include "scene_constants.h"
#include "movieclip_constants.h"
#include "../core/execution_work_scope.hpp"
#include "../swf/sound_event_constants.h"
#include "../swf/sound_event_index.hpp"
#include "../swf/sound_source.hpp"
#include "../swf/decode.hpp"
#include <cmath>
#include <cstring>
#include <new>

namespace
{ /* Clear busy state even when a C++ host callback throws across the C ABI. */


struct DeliveryScope
{
    FVM_Context *context; /* Borrow the context protected by the advance native-call barrier. */


    /* Reject recursive advance/registration/source replacement until this delivery ends. */
    explicit DeliveryScope(FVM_Context *owner) : context(owner)
    {
        context->movieclip_sound_busy = true;
    }


    /* Restore ordinary host access on success, VM error or exception. */
    ~DeliveryScope()
    {
        context->movieclip_sound_busy = false;
    }
};
/* EN: Convert one hex digit stored in the movie graph.
 * RU: Преобразовать шестнадцатеричную цифру из графа фильма. */
int nibble(char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    return value >= 'a' && value <= 'f' ? value - 'a' + 10 : -1;
}
} // namespace


/* EN/RU: See movieclip_sound.hpp. / См. movieclip_sound.hpp. */
FVM_ClipSoundSource::FVM_ClipSoundSource()
{
    source_.bytes = 0;
    source_.info = 0;
    source_.button = 0;
    source_.root = 0;
}


/* EN/RU: See movieclip_sound.hpp. / См. movieclip_sound.hpp. */
const FVM_SWFSoundSource *FVM_ClipSoundSource::get() const
{
    return source_.bytes ? &source_ : 0;
}


/* [GC:] EN/RU: See movieclip_sound.hpp. / См. movieclip_sound.hpp. */
FVM_Result FVM_ClipSoundSource::read(FVM_Context *context, FVM_Object *frames, FVM_ExecutionWorkScope &work)
{
    using namespace fvm_movieclip_storage;
    source_.bytes = 0;
    FVM_Value encoded;
    if (!frames || frames->owner != context || field(frames, "sound_source", encoded) != FVM_OK ||
        encoded.type != FVM_VALUE_STRING || !encoded.string ||
        fvm_string_size(encoded) % FVM_MOVIECLIP_SOUND_HEX_PER_BYTE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = fvm_string_size(encoded) / FVM_MOVIECLIP_SOUND_HEX_PER_BYTE;
    const Properties::const_iterator separate = frames->properties.find("detached_sound_source");
    if (separate != frames->properties.end())
    {
        if (separate->second.type != FVM_VALUE_NUMBER || separate->second.number != 1)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t limit = context->runtime->config.memory_limit_bytes ? context->runtime->config.memory_limit_bytes :
            FVM_SWF_DEFAULT_LIMIT;
        if (size > limit)
        {
            return FVM_OUT_OF_MEMORY;
        }
        decoded_.resize(size);
        for (size_t i = 0; i < size; ++i)
        {
            const FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }
            const int high = nibble(encoded.string[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE]);
            const int low = nibble(encoded.string[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE + 1]);
            if (high < 0 || low < 0)
            {
                return FVM_INVALID_ARGUMENT;
            }
            decoded_[i] = static_cast<unsigned char>((high << FVM_MOVIECLIP_SOUND_NIBBLE_SHIFT) | low);
        }
        info_.struct_size = sizeof(info_);
        const FVM_Result result = fvm_swf_inspect_canonical(decoded_.begin(), size, &info_);
        if (result == FVM_OK)
        {
            source_.bytes = &decoded_;
            source_.info = &info_;
        }
        return result;
    }
    if (!context->swf_loaded || size != context->swf_bytes.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *digits = "0123456789abcdef";
    for (size_t i = 0; i < size; ++i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        const unsigned char byte = context->swf_bytes[i];
        if (encoded.string[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE] !=
                digits[byte >> FVM_MOVIECLIP_SOUND_NIBBLE_SHIFT] ||
            encoded.string[i * FVM_MOVIECLIP_SOUND_HEX_PER_BYTE + 1] !=
                digits[byte & FVM_MOVIECLIP_SOUND_NIBBLE_MASK])
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* Register borrowed host state; never place process pointers in a transferable MovieClip graph. */
extern "C" FVM_Result
fvm_movieclip_set_sound_callback(FVM_Context *context, FVM_MovieClipSoundCallback callback, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        context->movieclip_sound_busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->movieclip_sound_callback = callback;
    context->movieclip_sound_userdata = callback ? userdata : 0;
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_sound.hpp. / См. movieclip_sound.hpp. */
void fvm_movieclip_sound_copy_binding(FVM_Object *source, FVM_Object *destination)
{
    using namespace fvm_movieclip_storage;
    const Properties::const_iterator found = source->properties.find("sound_timeline");
    if (found != source->properties.end())
    {
        destination->properties["sound_timeline"] = found->second;
    }
    const Properties::const_iterator stream = source->properties.find("pcm_stream");
    if (stream != source->properties.end())
    {
        destination->properties["pcm_stream"] = stream->second;
    }
}


/* EN: Dispatch the current frame's canonical event ordinals with clip identity.
 * RU: Передать исходные номера событий текущего кадра с идентификатором clip. */
FVM_Result fvm_movieclip_sound_run(FVM_Context *context, FVM_Object *clip, FVM_Object *frames, unsigned long frame)
{
    typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties;
    typedef fvm_detail::map<unsigned long, FVM_Value> Slots;
    if (!context || !clip || clip->owner != context || !frames || frames->owner != context || frame < 1 ||
        frame > FVM_MOVIECLIP_MAX_FRAMES)
    {
        return FVM_INVALID_ARGUMENT;
    }


    FVM_ExecutionWorkScope work(context);
    if (context->movieclip_sound_busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *list = 0;
    Slots::iterator selected = frames->indexed.find(frame);
    if (selected != frames->indexed.end())
    {
        if (selected->second.type != FVM_VALUE_OBJECT || !selected->second.object ||
            selected->second.object->owner != context)
        {
            return FVM_INVALID_ARGUMENT;
        }
        Properties::iterator sounds = selected->second.object->properties.find("sounds");
        if (sounds != selected->second.object->properties.end())
        {
            if (sounds->second.type != FVM_VALUE_OBJECT || !sounds->second.object ||
                sounds->second.object->owner != context)
            {
                return FVM_INVALID_ARGUMENT;
            }
            list = sounds->second.object;
        }
    }
    FVM_Object *source_frames = frames;
    unsigned long sprite = 0;
    if (frames->properties.find("sound_timeline") != frames->properties.end())
    {
        using namespace fvm_movieclip_storage;
        FVM_Object *data = 0, *library = 0, *root = 0, *root_data = 0;
        if (integer_field(frames, "sound_timeline", FVM_SCENE_MAX_CHARACTER_ID, sprite) != FVM_OK || !sprite ||
            state(clip, data) != FVM_OK || private_object(data, "library", library) != FVM_OK || !library ||
            private_object(library, "root", root) != FVM_OK || !root || root->owner != context ||
            state(root, root_data) != FVM_OK || private_object(root_data, "frames", source_frames) != FVM_OK ||
            !source_frames || source_frames->owner != context)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (data->properties.find("scene_symbol") != data->properties.end())
        {
            FVM_Object *definition = 0;
            unsigned long definition_id = 0;
            if (private_object(data, "scene_symbol", definition) != FVM_OK || !definition ||
                integer_field(definition, "id", FVM_SCENE_MAX_CHARACTER_ID, definition_id) != FVM_OK ||
                definition_id != sprite)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    if (source_frames->properties.find("sound_source") == source_frames->properties.end())
    {
        return list ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    try
    {
        FVM_ClipSoundSource source;
        const FVM_Result selected_source = source.read(context, source_frames, work);
        if (selected_source != FVM_OK)
        {
            return selected_source;
        }
        FVM_SWFSoundSourceScope audio(context, source.get());
        const size_t source_size = fvm_swf_sound_source_bytes(context).size();
        /* [GC:] The caller's native barrier retains source values through host callbacks.
         * Capture by ordinal rather than map insertion order and validate the entire batch
         * before publishing its first external effect. */
        if (list && list->indexed.size() > FVM_MOVIECLIP_SOUND_MAX_FRAME_EVENTS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t count = list ? list->indexed.size() : 0;
        fvm_detail::vector<size_t> ordinals;
        for (size_t index = 0; index < count; ++index)
        {
            FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }
            Slots::const_iterator event = list->indexed.find((unsigned long)index);
            if (event == list->indexed.end() || event->second.type != FVM_VALUE_NUMBER ||
                !(event->second.number >= 0 &&
                  event->second.number < source_size / FVM_SWF_SOUND_EVENT_MIN_BYTES) ||
                event->second.number != std::floor(event->second.number))
            {
                return FVM_INVALID_ARGUMENT;
            }
            ordinals.push_back((size_t)event->second.number);
        }
        /* Validate membership, order and completeness for this timeline in one canonical scan. */
        fvm_detail::vector<size_t> canonical;
        FVM_Result checked = fvm_swf_sound_frame_ordinals(context, (unsigned int)frame, (unsigned int)sprite, canonical);
        if (checked != FVM_OK)
        {
            return checked;
        }
        if (canonical.size() != ordinals.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t index = 0; index < ordinals.size(); ++index)
        {
            checked = work.step();
            if (checked != FVM_OK)
            {
                return checked;
            }
            if (ordinals[index] != canonical[index])
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if (ordinals.empty())
        {
            return FVM_OK;
        }
        if (!context->movieclip_sound_callback)
        {
            return FVM_UNSUPPORTED;
        }
        for (size_t index = 0; index < ordinals.size(); ++index)
        {
            FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }


            DeliveryScope scope(context);
            FVM_Result result =
                context->movieclip_sound_callback(context, clip, ordinals[index], context->movieclip_sound_userdata);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}


/* [GC:] EN/RU: See movieclip_sound.hpp. / См. movieclip_sound.hpp. */
FVM_Result fvm_movieclip_button_sound(FVM_Context *context, FVM_Object *clip, unsigned int event)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *data = clip->resource_result.object;
    const unsigned int transitions[] = {FVM_SWF_BUTTON_OVER_IDLE, FVM_SWF_BUTTON_IDLE_OVER,
        FVM_SWF_BUTTON_PRESS, FVM_SWF_BUTTON_RELEASE};
    size_t slot = 0;
    while (slot < FVM_SWF_BUTTON_SOUND_SLOTS && transitions[slot] != event)
    {
        ++slot;
    }
    if (slot == FVM_SWF_BUTTON_SOUND_SLOTS)
    {
        return FVM_OK;
    }
    FVM_Object *definition = 0, *sounds = 0;
    FVM_Result result = private_object(data, "scene_symbol", definition);
    if (result != FVM_OK || !definition || definition->properties.find("button_sounds") == definition->properties.end())
    {
        return FVM_OK;
    }
    result = private_object(definition, "button_sounds", sounds);
    if (result != FVM_OK || !sounds || sounds->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Slots::const_iterator found = sounds->indexed.find((unsigned long)slot);
    if (found == sounds->indexed.end())
    {
        return FVM_OK;
    }
    FVM_Object *library = 0, *root = 0, *root_data = 0, *frames = 0;
    result = private_object(data, "library", library);
    if (result != FVM_OK || !library || private_object(library, "root", root) != FVM_OK || !root ||
        root->owner != context || context->movieclip_sound_busy || state(root, root_data) != FVM_OK ||
        private_object(root_data, "frames", frames) != FVM_OK || !frames || frames->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        FVM_ClipSoundSource source;
        result = source.read(context, frames, work);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_SWFSoundSourceScope audio(context, source.get());
        const FVM_Value &value = found->second;
        unsigned long button = 0;
        if (value.type != FVM_VALUE_NUMBER ||
            !(value.number >= 0 && value.number <
                fvm_swf_sound_source_bytes(context).size() / FVM_SWF_SOUND_EVENT_MIN_BYTES) ||
            value.number != std::floor(value.number) ||
            integer_field(definition, "id", FVM_SCENE_MAX_CHARACTER_ID, button) != FVM_OK || !button)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const size_t ordinal = static_cast<size_t>(value.number);
        result = fvm_swf_check_button_sound(context, ordinal, static_cast<unsigned int>(button),
            static_cast<unsigned int>(slot));
        if (result != FVM_OK || !context->movieclip_sound_callback)
        {
            return result == FVM_OK ? FVM_UNSUPPORTED : result;
        }
        const FVM_SWFSoundSource route = {&fvm_swf_sound_source_bytes(context), clip, root,
            &fvm_swf_sound_source_info(context)};
        FVM_SWFSoundSourceScope routing(context, &route);
        DeliveryScope scope(context);
        return context->movieclip_sound_callback(context, root, ordinal, context->movieclip_sound_userdata);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
