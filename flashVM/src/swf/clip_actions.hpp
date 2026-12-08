/* FlashVM: strict bounded ClipAction decoding; native state contains no managed pointers. */
#ifndef FVM_SWF_CLIP_ACTIONS_HPP
#define FVM_SWF_CLIP_ACTIONS_HPP /* Guard decoded ClipAction records and parser. */
#include "reader.hpp"
#include "clip_action_policy.hpp"
#include "../standard/movieclip_constants.h"
#include "../avm1/block.hpp"
#include "flashvm/clip_actions.h"
#include "../details/vector.hpp"


/* EN: Describe a validated action range in the canonical SWF.
 * RU: Описать проверенный диапазон действий в каноническом SWF. */
struct FVM_SWFClipAction
{
    unsigned long events; /* Nonzero supported source event mask. */
    unsigned int key;     /* Raw selector used only when KEY_PRESS is present. */
    size_t offset;        /* Canonical offset of the first AVM1 byte after the selector. */
    size_t size;          /* Validated byte count, including an explicit End if present. */


    /* EN: Prepare an empty record before decoding. / RU: Подготовить пустую запись к разбору. */
    FVM_SWFClipAction() : events(0), key(0), offset(0), size(0)
    {
    }
};


/* EN: Decode the final field inside the bounded placement reader. offset is
 * the placement payload's position in source. Append only validated records.
 * RU: Прочитать последнее поле через ограниченный reader. offset указывает
 * положение содержимого PlaceObject в source. Добавить проверенные записи. */
inline FVM_Result fvm_swf_read_clip_actions(FVM_SWFReader &reader,
                                            const unsigned char *source,
                                            size_t offset,
                                            unsigned int version,
                                            fvm_detail::vector<FVM_SWFClipAction> &out)
{
    if (version < FVM_SWF_CLIP_ACTION_MIN_VERSION)
    {
        return FVM_UNSUPPORTED;
    }
    if (reader.integer(2) || !reader.good())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int width = version < FVM_SWF_CLIP_ACTION_SHORT_FLAGS_VERSION ? FVM_SWF_CLIP_ACTION_SHORT_FLAG_BYTES
                                                                                 : FVM_SWF_CLIP_ACTION_LONG_FLAG_BYTES;
    const unsigned long all = reader.integer(width), allowed = fvm_swf_clip_action_mask(version);
    if (!reader.good() || (all & ~FVM_SWF_CLIP_ACTION_KNOWN_MASK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (all & ~allowed)
    {
        return FVM_UNSUPPORTED;
    }
    unsigned long seen = 0, total = 0;
    for (;;)
    {
        FVM_SWFClipAction action;
        action.events = reader.integer(width);
        if (!reader.good())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!action.events)
        {
            return seen == all ? FVM_OK : FVM_INVALID_ARGUMENT;
        }
        if ((action.events & ~all) || out.size() >= FVM_SWF_CLIP_ACTION_MAX_RECORDS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned long length = reader.integer(4);
        if (action.events & FVM_CLIP_EVENT_KEY_PRESS)
        {
            if (!length)
            {
                return FVM_INVALID_ARGUMENT;
            }
            action.key = (unsigned int)reader.integer(1);
            --length;
        }
        if (!reader.good() || length > FVM_MOVIECLIP_MAX_FRAME_ACTION_BYTES ||
            length > FVM_SWF_CLIP_ACTION_MAX_BYTES - total)
        {
            return FVM_INVALID_ARGUMENT;
        }
        action.offset = offset + reader.position();
        action.size = (size_t)length;
        if (!reader.skip(action.size))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_AVM1Info info;
        info.struct_size = sizeof(info);
        const FVM_Result result = fvm_avm1_inspect_block(source + action.offset, action.size, &info);
        if (result != FVM_OK)
        {
            return result;
        }
        total += length;
        seen |= action.events;
        out.push_back(action);
    }
}
#endif
