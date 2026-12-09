/* Copyright (c) 2026 bhgv
 * EN: Advance an ordinary Test Movie and publish copies into the IDE's display context.
 * RU: Продвигать Test Movie и публиковать копии в контекст отображения IDE.
 */
#include "flashvm/movie_preview.h"
#include "player_movie_guest.hpp"
#include "../../gc/background/background.h"
#include "flashvm/gc_roots.h"
#include "flashvm/swf.h"
#include "flashvm/userdata.h"
#include <cstring>
#include <new>

namespace
{


/* [GC:] EN: Own the Test Movie and its most recently published image.
 * RU: Владеть Test Movie и его последним опубликованным изображением. */
struct Preview
{
    PairedMovieGuest guest;                        /* Private VM, used on the current thread. */
    fvm_detail::vector<unsigned char> previous;   /* Last image copied into the editor context. */
    unsigned long trace_revision;                 /* Last trace shown in the editor. */

    Preview() : trace_revision(0) {}               /* Nothing has been published yet. */
};


/* [GC:] EN: Retire the guest held by the editor's AS object.
 * RU: Освободить гостя, которым владеет объект AS в редакторе. */
void release(void *state)
{
    delete static_cast<Preview *>(state);
}


/* EN: Publish only new pixels and trace text from a completed guest operation.
 * RU: Опубликовать только изменённые пиксели и вывод после вызова гостя. */
bool publish(Preview &preview, FVM_Context *owner, FVM_Object *handle)
{
    PairedMovieGuest &guest = preview.guest;
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    if (fvm_movieclip_get_playback_info(guest.context, guest.root, &playback) != FVM_OK)
    {
        return false;
    }
    FVM_Value frame;
    fvm_value_number(&frame, playback.frame);
    if (fvm_object_set(owner, handle, "frame", &frame) != FVM_OK || guest.render() != FVM_OK)
    {
        return false;
    }
    if (preview.previous.size() != guest.pixels.size() ||
        std::memcmp(preview.previous.begin(), guest.pixels.begin(), guest.pixels.size()) != 0)
    {
        if (fvm_paired_movie_pixels(owner, handle, guest.surface.width, guest.surface.height, guest.pixels) != FVM_OK)
        {
            return false;
        }
        preview.previous.swap(guest.pixels);
    }
    if (preview.trace_revision != guest.trace_revision)
    {
        if (fvm_paired_movie_text(owner, handle, "output", guest.trace, guest.trace_size) != FVM_OK)
        {
            return false;
        }
        preview.trace_revision = guest.trace_revision;
    }
    return fvm_gc_background_step(guest.context, 0) == FVM_OK;
}


/* [GC:] EN: Advance the guest on its thread and return false on startup, execution or copy failure.
 * RU: Продвинуть гостя в его потоке. Вернуть false при ошибке запуска, исполнения или копирования. */
FVM_Result tick(FVM_Context *owner, FVM_Object *handle, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *state)
{
    Preview &preview = *static_cast<Preview *>(state);
    bool ok = false;
    if (!argc && preview.guest.context)
    {
        try
        {
            const FVM_Result status = preview.guest.advance();
            /* Preserve a final trace even when the action batch reports an error. */
            if (status != FVM_OK && preview.trace_revision != preview.guest.trace_revision)
            {
                fvm_paired_movie_text(owner, handle, "output", preview.guest.trace, preview.guest.trace_size);
            }
            ok = status == FVM_OK && publish(preview, owner, handle);
        }
        catch (const std::bad_alloc &)
        {
            ok = false;
        }
    }
    fvm_value_boolean(out, ok);
    return FVM_OK;
}


/* EN: Deliver a validated primary pointer transition in displayed stage coordinates.
 * RU: Передать проверенное событие основной кнопки в координатах показанной сцены. */
FVM_Result pointer(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    PairedMovieGuest &guest = static_cast<Preview *>(state)->guest;
    bool ok = false;
    if (guest.context && argc == 3 && args[0].type == FVM_VALUE_NUMBER &&
        args[1].type == FVM_VALUE_NUMBER && args[2].type == FVM_VALUE_NUMBER)
    {
        const double phase = args[0].number;
        if (phase == FVM_MOUSE_EVENT_MOVE || phase == FVM_MOUSE_EVENT_DOWN || phase == FVM_MOUSE_EVENT_UP)
        {
            ok = guest.pointer(static_cast<FVM_MouseEventType>(phase), args[1].number, args[2].number);
        }
    }
    fvm_value_boolean(out, ok);
    return FVM_OK;
}


/* EN: Close this exact preview. A repeated close is harmless.
 * RU: Закрыть данный предпросмотр. Повторный вызов безопасен. */
FVM_Result close(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *, FVM_Value *out, void *state)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    static_cast<Preview *>(state)->guest.close();
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [GC:] EN: Construct one rooted handle from a copied FWS snapshot and adopt
 * the guest on success. Extracted methods retain the exact original handle.
 * RU: Создать удержанный дескриптор из копии FWS и при успехе передать ему
 * гостя. Извлечённые методы сохраняют исходный дескриптор. */
FVM_Result open(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (argc != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Preview *preview = new (std::nothrow) Preview;
    bool ready = false;
    try
    {
        fvm_detail::vector<unsigned char> bytes;
        FVM_ExecutionOptions execution;
        execution.struct_size = sizeof(execution);
        ready = preview && fvm_execution_get_options(owner, &execution) == FVM_OK &&
            fvm_paired_preview_bytes(args[0], bytes) && preview->guest.open(bytes, execution.mode);
    }
    catch (const std::bad_alloc &)
    {
        ready = false;
    }
    if (!ready)
    {
        delete preview;
        return FVM_OK;
    }
    FVM_GCRootScope *roots;
    FVM_Result result = fvm_gc_roots_begin(owner, &roots);
    if (result != FVM_OK)
    {
        delete preview;
        return result;
    }
    FVM_Value handle;
    fvm_value_undefined(&handle);
    result = fvm_object_create(owner, &handle.object);
    if (result == FVM_OK)
    {
        handle.type = FVM_VALUE_OBJECT;
        result = fvm_gc_roots_add(roots, &handle);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "tick", tick, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "pointer", pointer, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "close", close, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        result = fvm_swf_info(preview->guest.context, &info);
        if (result == FVM_OK)
        {
            FVM_Value rate;
            fvm_value_number(&rate, info.frame_rate_fixed8 / 256.0);
            result = fvm_object_set(owner, handle.object, "rate", &rate);
        }
    }
    if (result == FVM_OK)
    {
        result = fvm_userdata_attach(owner, handle.object, preview, release);
    }
    if (result == FVM_OK)
    {
        *out = handle;
    }
    else
    {
        delete preview;
    }
    fvm_gc_roots_end(roots);
    return result;
}
}


/* EN/RU: See player_preview.h. / См. player_preview.h. */
extern "C" FVM_Result fvm_paired_preview_install(FVM_Context *context, FVM_Object *input)
{
    FVM_Result result = fvm_object_define_method_rooted(context, input, "openMoviePreview", open, 0, 0);
    return result == FVM_OK ? fvm_paired_debug_movie_install(context, input) : result;
}
