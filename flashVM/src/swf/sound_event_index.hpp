/* FlashVM: private canonical timeline-frame sound index, independent of managed timeline metadata. */
#ifndef FVM_SWF_SOUND_EVENT_INDEX_HPP
#define FVM_SWF_SOUND_EVENT_INDEX_HPP /* Internal C++98 event-index guard. */
#include "../core/runtime.hpp"
#include "../core/execution_work_scope.hpp"
#include "button_constants.h"
#include "flashvm/swf_sound.h"


/* EN: Copy one button's optional events and their borrowed envelope spans.
 * RU: Скопировать звуки кнопки и заимствованные диапазоны её огибающих. */
struct FVM_SWFButtonSoundEvents
{
    unsigned int id; /* Button character ID the sound tag refers to. */
    FVM_SWFSoundEvent events[FVM_SWF_BUTTON_SOUND_SLOTS]; /* Zero sound IDs denote empty slots. */
    const unsigned char *envelopes[FVM_SWF_BUTTON_SOUND_SLOTS]; /* Borrowed until source release. */
};


/* EN: Parse the exactly bounded button sound record and all four slots.
 * RU: Разобрать ограниченный тег звуков кнопки и все четыре записи. */
FVM_Result fvm_swf_button_sound_events(const unsigned char *bytes, size_t size,
    FVM_SWFButtonSoundEvents &out, FVM_ExecutionWorkScope &work);


/* EN: Match ordinal to the canonical button/slot before publishing an event.
 * RU: Сверить ordinal с кнопкой и позицией в исходном SWF перед доставкой. */
FVM_Result fvm_swf_check_button_sound(FVM_Context *context, size_t ordinal, unsigned int button, unsigned int slot);


/* Return native global ordinals for one canonical frame; errors preserve the output vector.
 * [GC:] Values are copied indices, not managed pointers. The caller owns context/source lifetime.
 * Work shares the caller's scope; no callbacks, decoding, device output or retained index cache. */
FVM_Result fvm_swf_sound_frame_ordinals(FVM_Context *, unsigned int frame, unsigned int sprite,
    fvm_detail::vector<size_t> &out);
#endif
