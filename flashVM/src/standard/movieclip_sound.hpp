/* Copyright (c) 2026 bhgv
 * EN: Deliver actual frame-entry audio independently of visual seek reconstruction.
 * RU: Доставлять звук при входе в кадр независимо от восстановления изображения при перемотке.
 */
#ifndef FVM_MOVIECLIP_SOUND_HPP
#define FVM_MOVIECLIP_SOUND_HPP /* Guard the internal frame-to-host bridge. */
#include "../core/runtime.hpp"
#include "../swf/sound_source.hpp"

class FVM_ExecutionWorkScope;


/* [GC:] EN: Own decoded bytes while an operation borrows an independent sound dictionary.
 * RU: Владеть декодированными байтами, пока операция использует отдельный словарь звука. */
class FVM_ClipSoundSource
{
    fvm_detail::vector<unsigned char> decoded_; /* Native bytes, empty for an ordinary root source. */
    FVM_SWFInfo info_;                          /* Header parsed from decoded_. */
    FVM_SWFSoundSource source_;                /* View valid until this owner is destroyed. */

    FVM_ClipSoundSource(const FVM_ClipSoundSource &);
    FVM_ClipSoundSource &operator=(const FVM_ClipSoundSource &);

  public:

    /* EN: Start without a selected dictionary. / RU: Начать без выбранного словаря. */
    FVM_ClipSoundSource();

    /* EN: Validate a rooted frame table against its canonical sound bytes, charging work to the caller.
     * RU: Проверить таблицу кадров по каноническим байтам звука с учётом работы вызывающей стороны. */
    FVM_Result read(FVM_Context *, FVM_Object *frames, FVM_ExecutionWorkScope &);

    /* EN: Borrow an independent dictionary, or null for the context's own SWF.
     * RU: Заимствовать отдельный словарь либо получить null для SWF самого контекста. */
    const FVM_SWFSoundSource *get() const;
};


/* [GC:] EN: Carry the authored sprite binding when one timeline copies another's frame table.
 * RU: Сохранить привязку спрайта при копировании таблицы кадров. */
void fvm_movieclip_sound_copy_binding(FVM_Object *source, FVM_Object *destination);


/* [GC:] EN: Deliver authored sound events while the caller roots the clip and frame graph.
 * RU: Передать звуковые события, пока владелец вызова удерживает клип и граф кадров. */
FVM_Result fvm_movieclip_sound_run(FVM_Context *, FVM_Object *, FVM_Object *frames, unsigned long frame);


/* [GC:] EN: Deliver a PCM block of the actual entered frame while owning the clip graph.
 * RU: Передать блок PCM текущего вошедшего кадра, пока удерживается граф клипа. */
FVM_Result fvm_movieclip_stream_run(FVM_Context *, FVM_Object *, FVM_Object *frames, unsigned long frame);


/* [GC:] EN: Deliver one button transition to the loaded root's sound callback.
 * RU: Доставить звук перехода кнопки в колбэк загруженного корня. */
FVM_Result fvm_movieclip_button_sound(FVM_Context *context, FVM_Object *clip, unsigned int event);
#endif
