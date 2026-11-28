/* Copyright (c) 2026 bhgv
 * EN: Build a script-owned reflection snapshot with name-based symbol lookup.
 * RU: Создание снимка описания модуля AS с поиском символов по имени.
 */
#include "module_info.h"
#include "managed_values.h"
#include "os_handles.h"
#include "wire_wait.h"
#include "flashvm/standard.h"
#include "flashvm/userdata.h"
#include "../capi/userdata_internal.h"
#include <stdlib.h>
#include <string.h>

typedef struct FVM_StyxInfo
{
    StyxRpcDisBytes bytes; /* Owned immutable snapshot. */
    StyxRpcDisInfo info;   /* Borrowed views into bytes. */
} FVM_StyxInfo;


/* [GC:] EN: Release the native snapshot without touching any module or VFS fid.
 * RU: Освободить нативный снимок без обращения к модулю или fid. */
static void release(void *state)
{
    FVM_StyxInfo *info = state;
    free((void *)info->bytes.data);
    free(info);
}


/* [GC:] EN/RU: See module_info.h. / См. module_info.h. */
StyxRpcDisBytes fvm_styxrpc_info_bytes(FVM_Context *context, const FVM_Value *value,
    StyxRpcDisInfo *parsed)
{
    StyxRpcDisBytes bytes = {0};
    if (value->type == FVM_VALUE_OBJECT)
    {
        const FVM_StyxInfo *info = fvm_userdata_get_bound(context, value->object, release);
        if (info)
        {
            bytes = info->bytes;
            *parsed = info->info;
        }
    }
    return bytes;
}


/* [GC:] EN: Create a plain owner-local object, rooting it before any fields.
 * RU: Создать обычный объект владельца и удержать его до записи полей. */
static FVM_Result local_object(FVM_Context *context, FVM_GCRootScope *roots, FVM_Value *value)
{
    FVM_Result status;
    fvm_value_undefined(value);
    status = fvm_object_create(context, &value->object);
    if (status == FVM_OK)
    {
        value->type = FVM_VALUE_OBJECT;
        status = fvm_gc_roots_add(roots, value);
    }
    return status;
}


/* [GC:] EN: Copy one counted UTF-8 field into an ordinary metadata object.
 * RU: Скопировать поле UTF-8 с длиной в обычный объект метаданных. */
static FVM_Result text_field(FVM_Context *context, FVM_Object *object, const char *name, StyxRpcDisBytes text)
{
    FVM_Value value;
    FVM_Result status = fvm_styxrpc_return_text(context, (const char *)text.data, text.size, &value);
    return status == FVM_OK ? fvm_object_set(context, object, name, &value) : status;
}


/* [GC:] EN: Store a static diagnostic or kind name on a newly allocated object.
 * RU: Записать статическое имя вида в новый объект. */
static FVM_Result fixed_field(FVM_Context *context, FVM_Object *object, const char *name, const char *text)
{
    FVM_Value value;
    FVM_Result status = fvm_value_string(&value, text);
    return status == FVM_OK ? fvm_object_set(context, object, name, &value) : status;
}


/* [GC:] EN: Translate the optional compiler constant, preserving exact big values.
 * RU: Преобразовать необязательную константу компилятора, точно сохранив big. */
static FVM_Result constant(FVM_Context *context, const StyxRpcDisSymbol *symbol, FVM_Value *out)
{
    FVM_Value text;
    FVM_Result status;
    int64_t integer;
    double real;
    fvm_value_undefined(out);
    if (!symbol->value_type)
    {
        return FVM_OK;
    }
    if (symbol->value_type == 's')
    {
        return fvm_styxrpc_return_text(context, (const char *)symbol->value.data, symbol->value.size, out);
    }
    if (symbol->value_type == 'f')
    {
        status = fvm_value_string_bytes(&text, (const char *)symbol->value.data, symbol->value.size);
        if (status == FVM_OK)
        {
            status = fvm_value_to_number(context, &text, &real);
        }
        if (status == FVM_OK)
        {
            fvm_value_number(out, real);
        }
        return status;
    }
    if (!styxrpc_hybrid_big_parse((const char *)symbol->value.data, symbol->value.size, &integer) ||
        (symbol->value_type == 'i' && (integer < INT32_MIN || integer > INT32_MAX)) ||
        (symbol->value_type == 'y' && (integer < 0 || integer > UINT8_MAX)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_styxrpc_return_big(context, integer, out);
}


/* [GC:] EN: Find the exact qualified symbol, or return undefined on absence.
 * RU: Найти точный составной символ либо вернуть undefined при отсутствии. */
static FVM_Result symbol(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    const FVM_StyxInfo *info = state;
    StyxRpcDisSymbol found;
    FVM_GCRootScope *roots;
    FVM_Value item, value;
    FVM_Result status;
    const char *kind;
    char type[2] = {0};
    (void)self;
    if (argc != 1 || args->type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!styxrpc_dis_info_find(&info->info, args->string, fvm_value_string_size(args), &found))
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    kind = found.kind == 'c' ? "constant" : found.kind == 't' ? "type" :
        found.kind == 'f' ? "function" : found.kind == 'e' ? "exception" : "variable";
    type[0] = found.value_type;
    status = local_object(context, roots, &item);
    if (status == FVM_OK)
    {
        status = text_field(context, item.object, "declaration", found.source);
    }
    if (status == FVM_OK)
    {
        status = fixed_field(context, item.object, "kind", kind);
    }
    if (status == FVM_OK)
    {
        status = fixed_field(context, item.object, "encoding", type);
    }
    if (status == FVM_OK)
    {
        status = constant(context, &found, &value);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_set(context, item.object, "value", &value);
    }
    if (status == FVM_OK && found.kind == 'f')
    {
        fvm_value_number(&value, (double)found.signature);
        status = fvm_object_set(context, item.object, "signature", &value);
    }
    if (status == FVM_OK)
    {
        *out = item;
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* [GC:] EN/RU: See module_info.h. / См. module_info.h. */
FVM_Result fvm_styxrpc_info_object(FVM_Context *context, StyxRpcDisBytes bytes, FVM_Value *out)
{
    FVM_StyxInfo *info;
    FVM_GCRootScope *roots;
    FVM_Value created;
    FVM_Result status;
    int attached = 0;
    if (!bytes.size)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    info = malloc(sizeof(*info));
    if (!info)
    {
        free((void *)bytes.data);
        return FVM_OUT_OF_MEMORY;
    }
    info->bytes = bytes;
    if (!styxrpc_dis_info_parse(bytes.data, bytes.size, &info->info))
    {
        release(info);
        return fvm_styxrpc_info_error(context, STYXRPC_INVALID);
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        release(info);
        return status;
    }
    status = local_object(context, roots, &created);
    if (status == FVM_OK)
    {
        status = fvm_userdata_attach(context, created.object, info, release);
        attached = status == FVM_OK;
    }
    if (status == FVM_OK)
    {
        status = text_field(context, created.object, "name", info->info.name);
    }
    if (status == FVM_OK)
    {
        status = text_field(context, created.object, "source", info->info.source);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, created.object, "symbol", symbol, info, created.object);
    }
    if (status == FVM_OK)
    {
        *out = created;
    }
    if (!attached)
    {
        release(info);
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* EN/RU: See module_info.h. / См. module_info.h. */
FVM_Result fvm_styxrpc_info_error(FVM_Context *context, StyxRpcStatus status)
{
    return fvm_styxrpc_managed_fail(context, status == STYXRPC_CANCELLED ?
        "Dis module description read cancelled" : "Invalid Dis module description");
}


/* EN/RU: See flashvm/styxrpc_module.h. / См. flashvm/styxrpc_module.h. */
FVM_Result fvm_styxrpc_dis_info(FVM_Context *context, const void *image, size_t size, FVM_Value *out)
{
    StyxRpcDisBytes bytes;
    if (!context || !image || !out || styxrpc_dis_info_image(image, size, &bytes) < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_styxrpc_info_object(context, bytes, out);
}


/* EN/RU: See module_info.h. / См. module_info.h. */
FVM_Result fvm_os_file_module_info(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    OsHandle *handle = state;
    FVM_Worker *worker = NULL;
    StyxRpcModuleStop stop;
    StyxRpcDisBytes info = {0};
    StyxRpcStatus status;
    (void)self;
    (void)args;
    if (argc || (!handle->module && (!handle->file ||
        (!fvm_os_extension(handle->path, ".dis") && !fvm_os_extension(handle->path, STYXRPC_DIS_INFO_FILE)))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_worker_current(context, &worker);
    stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    status = handle->module ? styxrpc_module_info_at_until(handle->module, &info, stop, worker) :
        styxrpc_module_info_file_until(handle->file, &info, stop, worker);
    if (status == STYXRPC_CANCELLED && handle->file)
    {
        styxrpc_vfs_close(handle->file, 1);
        handle->file = NULL;
    }
    return status == STYXRPC_OK ? fvm_styxrpc_info_object(context, info, out) : fvm_styxrpc_info_error(context, status);
}
