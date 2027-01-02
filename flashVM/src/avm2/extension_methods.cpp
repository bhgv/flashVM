/* Copyright (c) 2026 bhgv
 * EN: Authenticate AS3 extension receivers and resolve their public methods.
 * RU: Распознавать получателей расширений AS3 и находить их открытые методы.
 */
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "bound_method.hpp"
#include "channel_bindings.hpp"
#include "core_members.hpp"
#include "../core/runtime.hpp"
#include "../standard/async_tasks.hpp"
#include "../standard/limbo_values.hpp"
#include "../standard/table_methods.hpp"

namespace fvm_avm2
{
namespace
{
/* EN: Read a stored own property without using native or script accessors.
 * RU: Прочитать сохранённое собственное свойство без вызова обработчиков. */
FVM_Result own_value(const FVM_Object *object, const char *name, FVM_Value &out)
{
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator found = object->properties.find(name);
    if (found == object->properties.end())
    {
        return FVM_NOT_FOUND;
    }
    out = found->second;
    return FVM_OK;
}


/* EN: Describe a native method's exact spelling and declared positional arguments.
 * RU: Описать точное имя нативного метода и его объявленные позиционные аргументы. */
struct ExtensionMethod
{
    const char *name; /* Case-sensitive public method key. */
    size_t arity;    /* Declared arguments, excluding rest. */
};


/* EN: Find a public extension binding in the receiver's native method table.
 * RU: Найти открытый метод расширения в таблице нативного получателя. */
template <size_t Count>
size_t extension_arity(const FVM_Value &name, const ExtensionMethod (&methods)[Count])
{
    for (size_t i = 0; i < Count; ++i)
    {
        if (core_name(name, methods[i].name))
        {
            return methods[i].arity;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


}


/* EN: Identify one of the classes registered by FlashVM and already present in context.
 * RU: Определить один из уже установленных в context классов FlashVM. */
GlobalNative installed_extension_class(FVM_Context *context, const FVM_Object *object)
{
    const GlobalNative ids[] = {NativeChannel, NativeMutex, NativeTable};
    const char *const names[] = {"Channel", "Mutex", "Table"};
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
    {
        FVM_Value entry;
        if (own_value(context->global, names[i], entry) == FVM_OK &&
            entry.type == FVM_VALUE_OBJECT && entry.object == object)
        {
            return ids[i];
        }
    }
    return NoNative;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
Type extension_class_type(GlobalNative id)
{
    switch (id)
    {
    case NativeChannel:
        return ChannelType;
    case NativeMutex:
        return MutexType;
    case NativeTable:
        return TableType;
    default:
        return AnyType;
    }
}


/* EN: Match the installed Table prototype or a copy restored from a value graph.
 * RU: Распознать установленный прототип Table либо его копию из графа значений. */
bool extension_table_instance(FVM_Context *context, const FVM_Object *object)
{
    FVM_Value table, prototype;
    return object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT && object->prototype && context->standard_library &&
        own_value(context->global, "Table", table) == FVM_OK && table.type == FVM_VALUE_OBJECT &&
        table.object->constructable.callback == fvm_limbo_new_table &&
        own_value(table.object, "prototype", prototype) == FVM_OK && prototype.type == FVM_VALUE_OBJECT &&
        (object->prototype == prototype.object || fvm_table_prototype(object->prototype));
}


/* EN: Authenticate the installed Async namespace by its native run entry.
 * RU: Удостоверить установленный Async по нативной функции run. */
bool extension_async_namespace(FVM_Context *context, const FVM_Object *object)
{
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator run = object->methods.find("run");
    FVM_Value space;
    return own_value(context->global, "Async", space) == FVM_OK && space.type == FVM_VALUE_OBJECT &&
        space.object == object && run != object->methods.end() && run->second.callback == fvm_builtin_async_run;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
size_t extension_method_arity(FVM_Context *context, FVM_Object *object, const FVM_Value &name, bool &synthetic)
{
    synthetic = false;
    if (!object || object->owner != context || name.type != FVM_VALUE_STRING)
    {
        return FVM_AVM2_NO_METHOD;
    }
    if (object->resource_kind == FVM_RESOURCE_ERROR && core_name(name, "getStackTrace"))
    {
        synthetic = true;
        return 0;
    }
#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
    if (core_name(name, "open") && installed_extension_class(context, object) == NativeChannel)
    {
        synthetic = true;
        return 3;
    }
#endif
#ifdef FVM_STYXRPC_CHANNEL_IDENTITY
    if (object->resource_kind == FVM_RESOURCE_VARIABLE_REF)
    {
        const ExtensionMethod refs[] = {{"offer", 1}, {"recvOffer", 0}, {"commitOffer", 2}};
        return extension_arity(name, refs);
    }
#endif
    const ExtensionMethod terminal[] = {{"send", 2}, {"recv", 1}, {"enableNotifications", 1}, {"enableWindowClose", 0},
        {"enableStagePointer", 0},
        {"enableResize", 4}, {"commitViewport", 2},
        {"openMoviePreview", 1}, {"tickMoviePreview", 1}, {"closeMoviePreview", 1}, {"setMoviePreviewFrames", 1},
        {"openMovieDebug", 4}, {"controlMovieDebug", 3}, {"setMovieDebugPoint", 4},
        {"readMovieDebugPage", 2}, {"selectMovieDebugTask", 2}, {"editMovieDebugValue", 6},
        {"previewPaneDrag", 0}, {"previewPaneResize", 5}, {"markCameraPane", 4}, {"markCachedCameraPane", 4},
        {"bindCamera", 2}, {"publishCamera", 3}, {"finishCamera", 0}, {"growInk", 3}, {"invalidateDesktopOverlay", 0},
        {"repaintCameraPane", 1}, {"repaintRetainedPanes", 1}, {"stampProjectRows", 2},
        {"stampSourceGutter", 2}, {"setPointerBounds", 5},
        {"pointMoviePreview", 4}, {"moviePreviewClock", 0},
        {"previewGLB", 2}, {"previewModelGLB", 2}, {"previewMotionGLB", 3},
        {"previewSTL", 2}, {"previewPLY", 2}, {"editorClipboard", 1}, {"readHelpFile", 1},
        {"readCrashReport", 0}, {"crashReportRevision", 0}, {"dismissCrashReport", 1}, {"readCrashSource", 2}, {"resolveCrashNativeFrame", 2},
        {"transcodeSourceHex", 2}};
    const size_t terminal_arity = extension_arity(name, terminal);
    FVM_Value port;
    if (terminal_arity != FVM_AVM2_NO_METHOD && own_value(context->global, "styxTerminal", port) == FVM_OK &&
        port.type == FVM_VALUE_OBJECT && port.object == object)
    {
        return terminal_arity;
    }
    const ExtensionMethod tasks[] = {{"poll", 0}, {"cancel", 0}, {"onDone", 1}};
    const ExtensionMethod workers[] = {{"post", 1}, {"cancel", 1}, {"run", 1}, {"_call", 2}};
    const ExtensionMethod mutex[] = {{"set", 0}, {"reset", 0}, {"touch", 0}, {"close", 0}};
    const ExtensionMethod table[] = {{"isKey", 1}, {"keys", 0}, {"slice", 2}, {"iterator", 0}};
    if (core_name(name, "next") && fvm_table_iterator(object))
    {
        return 0;
    }
    if (object->resource_kind == FVM_RESOURCE_AVM2_ASYNC_TASK)
    {
        return extension_arity(name, tasks);
    }
    if (object->resource_kind == FVM_RESOURCE_MUTEX)
    {
        return extension_arity(name, mutex);
    }
    if (is_channel(context, object))
    {
        return channel_method_arity(name);
    }
    if (extension_table_instance(context, object))
    {
        return extension_arity(name, table);
    }
    const size_t worker = extension_arity(name, workers);
    return worker != FVM_AVM2_NO_METHOD && extension_async_namespace(context, object) ? worker : FVM_AVM2_NO_METHOD;
}


/* EN: Resolve an eligible extension method without binding its receiver.
 * RU: Разрешить доступный метод расширения без привязки получателя. */
static FVM_Result lookup_extension_method(FVM_Context *context, FVM_Object *object,
                                          const FVM_Value &key, size_t &arity)
{
    bool synthetic;
    arity = extension_method_arity(context, object, key, synthetic);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (!synthetic)
    {
        FVM_NativeEntry entry;
        const FVM_Result status = fvm_lookup_native_method(object,
            fvm_detail::string(key.string, fvm_value_string_size(&key)), &entry);
        if (status != FVM_OK)
        {
            return status == FVM_UNSUPPORTED ? FVM_NOT_FOUND : status;
        }
    }
    return FVM_OK;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_extension_method(FVM_Context *context, FVM_Object *object, const FVM_Value &name)
{
    size_t arity;
    return lookup_extension_method(context, object, name, arity) == FVM_OK;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result read_extension_method(Script &script, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT)
    {
        return FVM_NOT_FOUND;
    }
    size_t arity;
    const FVM_Result status = lookup_extension_method(script.context, receiver.object, key, arity);
    return status == FVM_OK ? bind_core_method(script, receiver, key, arity, out) : status;
}


}
