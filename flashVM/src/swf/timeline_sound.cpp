/* Copyright (c) 2026 bhgv
 * EN: Bind root sound resources, timeline events and button transitions to the loaded source.
 * RU: Привязка звуковых ресурсов, кадровых событий и переходов кнопок к загруженному источнику.
 */
#include "timeline.hpp"
#include "sound_constants.h"
#include "sound_event_index.hpp"
#include "sound_source.hpp"
#include "sound_event_constants.h"
#include "format_constants.h"
#include <cstring>

namespace fvm_swf
{
namespace
{


/* EN: Validate a DefineButtonSound against known sounds and assign its root ordinals.
 * RU: Проверить ссылки DefineButtonSound на известные звуки и назначить номера событий. */
FVM_Result assign_button_sound(FVM_Context *context, const unsigned char *bytes, size_t size,
    const fvm_detail::map<unsigned long, bool> &known, FVM_SWFButtonResources &buttons, size_t &sound_events)
{
    FVM_ExecutionWorkScope work(context);
    FVM_SWFButtonSoundEvents record;
    FVM_Result result = fvm_swf_button_sound_events(bytes, size, record, work);
    if (result != FVM_OK)
    {
        return result;
    }
    const fvm_detail::map<unsigned long, FVM_SWFButton>::iterator found = buttons.buttons.find(record.id);
    if (found == buttons.buttons.end() || found->second.authored_sounds)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFButton &button = found->second;
    for (unsigned int i = 0; i < FVM_SWF_BUTTON_SOUND_SLOTS; ++i)
    {
        const unsigned int id = record.events[i].sound_id;
        if (!id)
        {
            continue;
        }
        const fvm_detail::map<unsigned long, bool>::const_iterator sound = known.find(id);
        if (sound == known.end() || sound->second)
        {
            return FVM_INVALID_ARGUMENT;
        }
        button.sounds[i] = sound_events++;
    }
    button.authored_sounds = true;
    return FVM_OK;
}
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result read_timeline_sound(FVM_Context *context, const fvm_detail::vector<unsigned char> &bytes,
    size_t offset, size_t size, unsigned int tag, unsigned int version, unsigned int frame, Timeline &timeline, size_t &sound_events,
    fvm_detail::map<unsigned long, bool> &known, FVM_SWFButtonResources &buttons)
{
    if (timeline.id && tag != FVM_SWF_SOUND_EVENT_TAG)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_detail::vector<unsigned char> &selected = fvm_swf_sound_source_bytes(context);
    if (!timeline.sound_source && (!fvm_swf_sound_source_info(context).declared_length ||
        (selected.begin() != bytes.begin() &&
         (selected.size() != bytes.size() || std::memcmp(selected.begin(), bytes.begin(), bytes.size())))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    timeline.sound_source = true;
    if (tag == FVM_SWF_DEFINE_BUTTON_SOUND)
    {
        return version >= FVM_SWF_VERSION_2 ?
            assign_button_sound(context, bytes.begin() + offset, size, known, buttons, sound_events) :
            FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_TAG_DEFINE_SOUND)
    {
        FVM_SWFReader reader(bytes.begin() + offset, size);
        const unsigned int id = (unsigned int)reader.integer(FVM_SWF_SOUND_UI16_BYTES);
        if (!reader.good() || !id || known.find(id) != known.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_SWFSoundInfo sound;
        sound.struct_size = sizeof(sound);
        const FVM_Result result = fvm_swf_sound_info(context, id, &sound);
        if (result == FVM_OK)
        {
            known[id] = false;
            timeline.sound_ids[id] = true;
        }
        return result;
    }
    FVM_SWFSoundEvent event;
    event.struct_size = sizeof(event);
    const FVM_Result result = fvm_swf_sound_event_at(context, sound_events, &event);
    if (result != FVM_OK || event.frame != frame)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    const SoundRange range = {frame, (unsigned long)sound_events++};
    timeline.sounds.push_back(range);
    return FVM_OK;
}
}
