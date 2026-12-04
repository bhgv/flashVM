/* FlashVM: actual frame-entry sound delivery, kept separate from visual seek reconstruction. */
#ifndef FVM_MOVIECLIP_SOUND_HPP
#define FVM_MOVIECLIP_SOUND_HPP /* Guard the internal frame-to-host bridge. */
#include "../core/runtime.hpp"


/* [GC:] EN: Carry the authored sprite binding when one timeline copies another's frame table.
 * RU: Сохранить привязку спрайта при копировании таблицы кадров. */
void fvm_movieclip_sound_copy_binding(FVM_Object *source, FVM_Object *destination);


/* [GC:] EN: Deliver authored sound events while the caller roots the clip and frame graph.
 * RU: Передать звуковые события, пока владелец вызова удерживает клип и граф кадров. */
FVM_Result fvm_movieclip_sound_run(FVM_Context *, FVM_Object *, FVM_Object *frames, unsigned long frame);


/* [GC:] EN: Deliver one button transition to the loaded root's sound callback.
 * RU: Доставить звук перехода кнопки в колбэк загруженного корня. */
FVM_Result fvm_movieclip_button_sound(FVM_Context *context, FVM_Object *data, unsigned int event);
#endif
