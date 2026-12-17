/* Copyright (c) 2026 bhgv
 * EN: Select immutable SWF sound bytes during source validation and delivery.
 * RU: Выбор неизменяемых байтов звука SWF при проверке и доставке.
 */
#ifndef FVM_SWF_SOUND_SOURCE_HPP
#define FVM_SWF_SOUND_SOURCE_HPP /* Private owner-thread audio source scope. */
#include "../core/runtime.hpp"


/* EN: Borrow one canonical audio source for a synchronous owner operation.
 * RU: Заимствовать канонический источник звука для синхронной операции владельца. */
struct FVM_SWFSoundSource
{
    const fvm_detail::vector<unsigned char> *bytes; /* Canonical FWS bytes owned by the caller. */
    FVM_Object *button; /* [GC:] Borrowed transition owner for the duration of a button callback. */
    FVM_Object *root;   /* [GC:] Dictionary root passed to the public callback for that button. */
    const FVM_SWFInfo *info;                        /* Validated header matching bytes. */
};


/* EN: Temporarily select a source for sound queries without replacing the context movie.
 * RU: Временно выбрать источник звука, сохраняя загруженный фильм контекста. */
class FVM_SWFSoundSourceScope
{
    FVM_Context *context_;                  /* Borrowed owner protected by the caller's lifetime. */
    const FVM_SWFSoundSource *previous_;    /* Active audio source to restore on scope exit. */

    FVM_SWFSoundSourceScope(const FVM_SWFSoundSourceScope &);
    FVM_SWFSoundSourceScope &operator=(const FVM_SWFSoundSourceScope &);

public:

    /* EN: Bind source for this owner scope when supplied.
     * RU: Установить source на время операции владельца, если он задан. */
    FVM_SWFSoundSourceScope(FVM_Context *context, const FVM_SWFSoundSource *source)
        : context_(context), previous_(context->swf_sound_source)
    {
        if (source)
        {
            context_->swf_sound_source = source;
        }
    }


    /* EN: Restore the previous audio source. / RU: Восстановить предыдущий источник звука. */
    ~FVM_SWFSoundSourceScope()
    {
        context_->swf_sound_source = previous_;
    }
};


/* EN: Borrow the selected canonical bytes. / RU: Получить выбранные канонические байты. */
inline const fvm_detail::vector<unsigned char> &fvm_swf_sound_source_bytes(FVM_Context *context)
{
    return context->swf_sound_source ? *context->swf_sound_source->bytes : context->swf_bytes;
}


/* EN: Borrow metadata of the selected bytes. / RU: Получить заголовок выбранного источника. */
inline const FVM_SWFInfo &fvm_swf_sound_source_info(FVM_Context *context)
{
    return context->swf_sound_source ? *context->swf_sound_source->info : context->swf_info;
}
#endif
