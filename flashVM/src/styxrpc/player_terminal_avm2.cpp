/* Copyright (c) 2026 bhgv
 * EN: Deliver a credited terminal wakeup on the AVM2 movie owner.
 * RU: Доставлять уведомление терминала с кредитами владельцу фильма AVM2.
 */
#include "player_terminal.h"
#include "../avm2/bound_method.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/runtime.hpp"
#include "../avm2/movie_security.hpp"
#include "../capi/model_preview_private.hpp"
#include "../avm2/bitmap_skin_import.hpp"
#include "flashvm/binary_text.h"
#include "flashvm/model_preview.h"
#include <new>
#include <cmath>
#include <cstring>


/* EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" int fvm_styxrpc_player_avm2_callback(FVM_Context *context, const FVM_Value *callback)
{
    return callback && callback->type == FVM_VALUE_OBJECT && callback->object &&
        callback->object->owner == context && callback->object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION;
}


/* [GC:] EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" FVM_Result fvm_styxrpc_player_avm2_turn(FVM_Context *context, const FVM_Value *callback, FVM_Value *out)
{
    if (!fvm_styxrpc_player_avm2_callback(context, callback) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        fvm_value_undefined(out);
        return fvm_avm2::deliver_function(callback->object, 0, 0, work, 0, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


enum PreviewFormat { PreviewGlb, PreviewStl, PreviewPly, PreviewModelGlb, PreviewMotionGlb };


/* [GC:] EN: Validate the paired root and decode two arguments into out on
 * the movie owner. Select the decoder by format. No external I/O.
 * RU: Проверить корневой фильм и декодировать два аргумента в out в потоке
 * фильма. Выбрать декодер по формату. Без ввода-вывода. */
static FVM_Result preview(FVM_Context *context, unsigned argc, const FVM_Value *args,
    FVM_Value *out, PreviewFormat format)
{
    fvm_value_number(out, 0);
    if (argc != (format == PreviewMotionGlb ? 3U : 2U) ||
        (format == PreviewMotionGlb && (args[2].type != FVM_VALUE_NUMBER ||
         !(args[2].number >= 0 && args[2].number <= 2147483647.0) ||
         args[2].number != std::floor(args[2].number))) || args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        args[0].object->owner != context || args[1].type != FVM_VALUE_STRING ||
        !context->avm2_calling_movie ||
        context->avm2_calling_movie != fvm_avm2::display_security_movie(context->swf_root))
    {
        return FVM_OK;
    }
    const fvm_avm2::MovieSandbox origin = fvm_avm2::movie_sandbox(context);
    if (origin != fvm_avm2::LegacyLocal && origin != fvm_avm2::LocalTrusted)
    {
        return FVM_OK;
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(args[0].object);
    const size_t length = fvm_value_string_size(args+1);
    if (!bitmap || bitmap->disposed || bitmap->deferred || !length)
    {
        return FVM_OK;
    }
    const size_t limit = context->runtime->config.memory_limit_bytes;
    const size_t budget = limit ? limit : static_cast<size_t>(-1);
    FVM_ExecutionWorkScope work(context);
    FVM_Result charged = work.step(length);
    if (charged != FVM_OK)
    {
        return charged;
    }
    /* EN: '!' cannot start Base64. Borrow a validated text snapshot
     * without a second copy, file operation or binary autodetection.
     * RU: Base64 не начинается с '!'. Заимствовать проверенный текст
     * без второй копии, работы с файлами и автоматического выбора формата. */
    static const char ascii[] = "!ASCII!";
    const size_t prefix = sizeof(ascii)-1U;
    if (format == PreviewStl && length > prefix && !std::memcmp(args[1].string,ascii,prefix))
    {
        const size_t bytes = length-prefix;
        if (bytes < budget &&
            fvm_preview_import_stl(*context,*bitmap,args[1].string+prefix,bytes,0x7dc7d4UL,budget-bytes,true) == FVM_OK)
        {
            fvm_value_number(out,static_cast<double>(bitmap->preview_vertices.size()/3U));
        }
        return FVM_OK;
    }
    try
    {
        FVM_PreviewDocument document;
        const char *text = args[1].string;
        size_t first = 0;
        while (first < length && (text[first] == ' ' || text[first] == '\t' || text[first] == '\r' || text[first] == '\n'))
        {
            ++first;
        }
        const bool json = first < length && text[first] == '{' &&
            (format == PreviewGlb || format == PreviewModelGlb || format == PreviewMotionGlb);
        size_t size = 0;
        if (json)
        {
            if (!document.load(text,length,budget))
            {
                return FVM_OK;
            }
            size = document.size;
        }
        else if (fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64,text,length,0,0,&size) != FVM_OK ||
            size < 12U || size >= budget)
        {
            return FVM_OK;
        }
        fvm_detail::vector<unsigned char> data(json ? 0 : size);
        if (!json && fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64,text,length,
            data.begin(),data.size(),&size) != FVM_OK)
        {
            return FVM_OK;
        }
        const void *input = json ? document.bytes : data.begin();
        if (format == PreviewMotionGlb)
        {
            return fvm_avm2::import_glb_motion(*context,input,size,
                static_cast<size_t>(args[2].number),budget-size,work,*out);
        }
        const FVM_Result status = format == PreviewStl ?
            fvm_preview_import_stl(*context,*bitmap,input,size,0x55c6cbUL,budget-size) :
            format == PreviewPly ?
            fvm_preview_import_ply(*context,*bitmap,input,size,0x55c6cbUL,budget-size) :
            fvm_preview_import_glb(*context,*bitmap,input,size,
                FVM_MODEL_PREVIEW_DEFAULT_SCENE,0x55c6cbUL,budget-size,false,true);
        if (status == FVM_OK)
        {
            fvm_value_number(out,static_cast<double>(bitmap->preview_vertices.size()/3U));
        }
        else if (format == PreviewModelGlb && status == FVM_UNSUPPORTED)
        {
            return fvm_avm2::import_glb_skin(*context, *bitmap, input, size,
                budget-size, work, *out);
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" FVM_Result fvm_styxrpc_player_preview_glb(FVM_Context *context, FVM_Object *,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    return preview(context,argc,args,out,PreviewGlb);
}


/* [GC:] EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" FVM_Result fvm_styxrpc_player_preview_stl(FVM_Context *context, FVM_Object *,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    return preview(context,argc,args,out,PreviewStl);
}


/* [GC:] EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" FVM_Result fvm_styxrpc_player_preview_ply(FVM_Context *context, FVM_Object *,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    return preview(context,argc,args,out,PreviewPly);
}


/* [GC:] EN/RU: See player_terminal.h. / См. player_terminal.h. */
extern "C" FVM_Result fvm_styxrpc_player_preview_model_glb(FVM_Context *context, FVM_Object *,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    return preview(context, argc, args, out, PreviewModelGlb);
}


/* [GC:] EN/RU: Contract/Договор — player_terminal.h. */
extern "C" FVM_Result fvm_styxrpc_player_preview_motion_glb(FVM_Context *context, FVM_Object *,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *)
{
    return preview(context, argc, args, out, PreviewMotionGlb);
}
