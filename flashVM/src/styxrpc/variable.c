/* Copyright (c) 2026 bhgv
 * [GC:] EN: Route ordinary property access to an exact libstyxrpc .var file.
 * RU: Передача обращений к обычному свойству на точный файл .var через libstyxrpc.
 */
#include "flashvm/gc_roots.h"
#include "flashvm/userdata.h"
#include "managed_values.h"
#include "big_limits.h"
#include "variable_ref_adapter.h"
#include "wire_wait.h"
#include "styxrpc/named_channel.h"
#include <stdlib.h>
#include <string.h>

typedef struct VariableBinding
{
    StyxRpcVfsFile *file;      /* Held native variable fid, independent of subsequent path lookup. */
    StyxRpcFile local;        /* Held slot file when the publication is local. */
    struct StyxClient *mount; /* Ordinary mount identity associated with the binding. */
    uint64_t node;           /* Captured Qid.path for a transferable module export. */
    char *path;              /* Owned canonical path for a transferable export. */
    int writable;            /* Host-authorized property writes. */
    unsigned kind;           /* Captured scalar type, default Int32. */
} VariableBinding;

typedef struct VariableTarget
{
    struct StyxClient *mount;       /* Ordinary mount, also the scope of local aliases. */
    struct StyxRpcModuleSlot *local; /* Selected only for a local module descriptor. */
    int writable;                   /* Access granted by the issuer. */
    const StyxRpcIntRef *issued;      /* Legacy descriptor received through the named protocol. */
    const StyxRpcModuleRef *module;   /* Paired module descriptor received through the named protocol. */
} VariableTarget;


/* [GC:] EN: Drop the exact variable fid without running transport I/O under reclamation.
 * RU: Снять точный fid переменной без транспортного I/O в сборщике. */
static void release_variable(void *state)
{
    VariableBinding *binding = state;
    styxrpc_file_close(&binding->local);
    styxrpc_vfs_close(binding->file, 1);
    free(binding->path);
    free(binding);
}


/* [ASINC] EN: Open the original Qid under binding's issuing mount on first
 * access, using stop(state) if provided. Preserve the binding on failure.
 * RU: При первом обращении открыть исходный Qid в сессии binding с
 * необязательным stop(state). При отказе сохранить привязку. */
static StyxRpcIoOutcome remote_ready(VariableBinding *binding, StyxRpcVfsStop stop, void *state)
{
    StyxRpcModuleRef ref = {0};
    if (binding->file)
    {
        return STYXRPC_IO_OK;
    }
    if (!binding->path || !binding->node)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    ref.node = binding->node;
    ref.kind = binding->kind;
    ref.writable = binding->writable;
    strcpy(ref.path, binding->path);
    return styxrpc_module_ref_open_remote_until(binding->mount, &ref, &binding->file, stop, state);
}


/* EN: Interpret the complete borrowed string or signed integer record in context.
 * RU: Прочитать заимствованную запись строки или знакового числа в context. */
static FVM_Result return_value(FVM_Context *context, unsigned kind, const unsigned char *bytes,
    size_t size, FVM_Value *out)
{
    uint64_t word;
    int64_t value;
    size_t i;
    if (kind == STYXRPC_MODULE_REF_STRING)
    {
        if (bytes[0] == STYXRPC_NAMED_NULL)
        {
            fvm_value_undefined(out);
            out->type = FVM_VALUE_NULL;
            return FVM_OK;
        }
        return fvm_styxrpc_return_text(context, (const char *)bytes + STYXRPC_MODULE_REF_STRING_HEADER,
            size - STYXRPC_MODULE_REF_STRING_HEADER, out);
    }
    word = (bytes[0] & 128U) ? FVM_STYXRPC_UINT64_MAX : 0; /* Sign extend before shifting the value in. */
    for (i = 0; i < size; ++i)
    {
        word = (word << 8) | bytes[i];
    }
    value = word <= FVM_STYXRPC_INT64_MAX ? (int64_t)word : -1 - (int64_t)(FVM_STYXRPC_UINT64_MAX - word);
    return fvm_styxrpc_return_big(context, value, out);
}


/* [ASINC] EN: Read the owner's current scalar on every ordinary property access.
 * RU: Читать текущий скаляр владельца при каждом обращении к свойству. */
static FVM_Result read_variable(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    VariableBinding *binding = state;
    StyxRpcIoOutcome status;
    unsigned char bytes[STYXRPC_MODULE_REF_STRING_SIZE];
    size_t size;
    (void)self;
    (void)args;
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (binding->local.ops)
    {
        size_t extent = styxrpc_module_ref_value_size(binding->kind);
        status = styxrpc_file_read(&binding->local, 0, bytes, extent, &size) == STYXRPC_OK &&
            styxrpc_module_ref_value_valid(binding->kind, bytes, size) ? STYXRPC_IO_OK : STYXRPC_IO_FAILED;
    }
    else
    {
        FVM_Worker *worker = NULL;
        StyxRpcVfsStop stop;
        fvm_worker_current(context, &worker);
        stop = worker ? fvm_styxrpc_worker_stopped : NULL;
        status = remote_ready(binding, stop, worker);
        if (status == STYXRPC_IO_OK)
        {
            status = styxrpc_module_ref_read_bytes_until(binding->file, binding->kind,
                bytes, sizeof(bytes), &size, stop, worker);
        }
    }
    if (status != STYXRPC_IO_OK)
    {
        return fvm_styxrpc_managed_fail(context, status == STYXRPC_IO_CANCELLED ?
            "Styx RPC variable read cancelled" : "Styx RPC variable read failed");
    }
    return return_value(context, binding->kind, bytes, size, out);
}


/* EN/RU: See variable_ref_adapter.h. / См. variable_ref_adapter.h. */
int fvm_styxrpc_variable_getter(FVM_NativeFunction getter)
{
    return getter == read_variable;
}


/* EN/RU: See variable_ref_adapter.h. / См. variable_ref_adapter.h. */
int fvm_styxrpc_module_ref_from_binding(const void *state, struct StyxClient *mount,
    unsigned lane, StyxRpcModuleRef *out)
{
    const VariableBinding *binding = state;
    if (!binding || !binding->node || !binding->path || binding->mount != mount ||
        lane > STYXRPC_MODULE_REF_REVERSE || !out)
    {
        return 0;
    }
    out->node = binding->node;
    out->owner = binding->local.ops ? lane : (1U - lane);
    out->writable = binding->writable;
    out->kind = binding->kind;
    strcpy(out->path, binding->path);
    return 1;
}


/* EN: Encode one exact number, UTF-8 string or nil into the bounded bytes buffer.
 * Return its frame size, or zero if value cannot be represented by kind.
 * RU: Закодировать точное число, строку UTF-8 либо nil в ограниченный буфер bytes.
 * Вернуть размер записи либо ноль, если value не представимо данным kind. */
static size_t encode_value(unsigned kind, const FVM_Value *value, unsigned char *bytes)
{
    int64_t number;
    size_t width;
    size_t i;
    uint64_t word;
    if (kind == STYXRPC_MODULE_REF_STRING)
    {
        size_t length = 0;
        bytes[0] = STYXRPC_NAMED_NULL;
        if (value->type == FVM_VALUE_STRING && fvm_value_string_size(value) <= STYX_LIVE_STRING_LIMIT)
        {
            bytes[0] = STYXRPC_NAMED_TEXT;
            length = fvm_value_string_size(value);
            memcpy(bytes + STYXRPC_MODULE_REF_STRING_HEADER, value->string, length);
        }
        else if (value->type != FVM_VALUE_NULL)
        {
            return 0;
        }
        bytes[1] = (unsigned char)(length >> 8);
        bytes[2] = (unsigned char)length;
        length += STYXRPC_MODULE_REF_STRING_HEADER;
        return styxrpc_module_ref_value_valid(kind, bytes, length) ? length : 0;
    }
    if (!fvm_styxrpc_read_big(value, &number) || (kind == STYXRPC_MODULE_REF_INT &&
        (value->type != FVM_VALUE_NUMBER || number < INT32_MIN || number > INT32_MAX)))
    {
        return 0;
    }
    width = styxrpc_module_ref_value_size(kind);
    word = (uint64_t)number;
    for (i = width; i; --i)
    {
        bytes[i - 1] = (unsigned char)word;
        word >>= 8;
    }
    return width;
}


/* [ASINC] EN: Validate and issue one complete replacement on the exact export file.
 * RU: Проверить и выполнить одну полную замену значения в точном файле экспорта. */
static FVM_Result write_variable(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    VariableBinding *binding = state;
    StyxRpcIoOutcome status;
    unsigned char bytes[STYXRPC_MODULE_REF_STRING_SIZE];
    size_t size;
    (void)self;
    if (!binding->writable)
    {
        return fvm_styxrpc_managed_fail(context, "Styx RPC variable is read only");
    }
    size = argc == 1 ? encode_value(binding->kind, args, bytes) : 0;
    if (!size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (binding->local.ops)
    {
        size_t used;
        status = styxrpc_file_write(&binding->local, 0, bytes, size, &used) == STYXRPC_OK && used == size ?
            STYXRPC_IO_OK : STYXRPC_IO_FAILED;
    }
    else
    {
        FVM_Worker *worker = NULL;
        StyxRpcVfsStop stop;
        fvm_worker_current(context, &worker);
        stop = worker ? fvm_styxrpc_worker_stopped : NULL;
        status = remote_ready(binding, stop, worker);
        if (status == STYXRPC_IO_OK)
        {
            status = styxrpc_module_ref_write_bytes_until(binding->file, binding->kind, bytes, size, stop, worker);
        }
    }
    if (status != STYXRPC_IO_OK)
    {
        const char *message = status == STYXRPC_IO_UNCERTAIN ? "Styx RPC variable write outcome is uncertain" :
            status == STYXRPC_IO_CANCELLED ? "Styx RPC variable write cancelled" : "Styx RPC variable write failed";
        return fvm_styxrpc_managed_fail(context, message);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}


/* EN: Attach the issued target, retaining its Qid for deferred module access and forwarding.
 * RU: Привязать выданную цель, сохранив Qid для отложенного доступа и пересылки. */
static FVM_Result open_target(FVM_Context *context, VariableBinding *binding, const VariableTarget *target)
{
    const StyxRpcModuleRef *ref = target->module;
    StyxRpcIoOutcome status = STYXRPC_IO_OK;
    binding->mount = target->mount;
    binding->writable = target->writable;
    if (ref)
    {
        binding->kind = ref->kind;
        /* EN: Resolve remote fids on access so a batch of aliases can rendezvous first.
         * RU: Открывать удалённые fid при обращении, чтобы сначала передать все ссылки. */
        if (target->local && styxrpc_module_ref_open_local(target->local, ref, &binding->local) != STYXRPC_OK)
        {
            status = STYXRPC_IO_NOT_OPEN;
        }
    }
    else
    {
        FVM_Worker *worker = NULL;
        StyxRpcVfsStop stop;
        fvm_worker_current(context, &worker);
        stop = worker ? fvm_styxrpc_worker_stopped : NULL;
        status = styxrpc_int_ref_open_until(target->mount, target->issued, &binding->file, stop, worker);
    }
    if (status != STYXRPC_IO_OK)
    {
        return status == STYXRPC_IO_CANCELLED ?
            fvm_styxrpc_managed_fail(context, "Styx RPC variable open cancelled") : FVM_ERROR;
    }
    if (ref && ref->node && styxrpc_module_ref_path(ref->path))
    {
        binding->path = malloc(strlen(ref->path) + 1);
        if (!binding->path)
        {
            return FVM_OUT_OF_MEMORY;
        }
        strcpy(binding->path, ref->path);
        binding->node = ref->node;
    }
    return FVM_OK;
}


/* [GC:] EN: Equip the private reference owner with an accessor for the issued cell.
 * RU: Установить у частного владельца ссылки свойство для доступа к выданной ячейке. */
static FVM_Result bind_variable(FVM_Context *context, FVM_Object *object, const VariableTarget *target)
{
    FVM_GCRootScope *roots;
    FVM_Value value;
    FVM_Result status;
    VariableBinding *binding;
    int own;
    if (!target->mount || (target->writable != 0 && target->writable != 1) ||
        fvm_object_has_own(context, object, "value", &own) != FVM_OK || own)
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    status = fvm_gc_roots_add(roots, &value);
    if (status == FVM_OK)
    {
        status = fvm_object_create(context, &value.object);
    }
    if (status == FVM_OK)
    {
        status = fvm_gc_roots_add(roots, &value);
    }
    if (status == FVM_OK)
    {
        binding = calloc(1, sizeof(*binding));
        status = binding ? fvm_userdata_attach(context, value.object, binding, release_variable) : FVM_OUT_OF_MEMORY;
        if (status == FVM_OK)
        {
            status = open_target(context, binding, target);
            if (status == FVM_OK)
            {
                status = fvm_object_define_accessor_rooted(context, object, "value", read_variable, write_variable,
                    binding, value.object);
            }
            if (status != FVM_OK)
            {
                styxrpc_file_close(&binding->local);
                styxrpc_vfs_close(binding->file, 0);
                binding->file = NULL;
            }
        }
        else
        {
            free(binding);
        }
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* [GC:] EN/RU: See variable_ref_adapter.h. / См. variable_ref_adapter.h. */
FVM_Result fvm_styxrpc_int_ref_bind(FVM_Context *context, FVM_Object *object,
    struct StyxClient *session, const StyxRpcIntRef *reference)
{
    VariableTarget target = {0};
    if (!reference)
    {
        return FVM_INVALID_ARGUMENT;
    }
    target.mount = session;
    target.writable = reference->writable;
    target.issued = reference;
    return bind_variable(context, object, &target);
}


/* [GC:] EN/RU: See variable_ref_adapter.h. / См. variable_ref_adapter.h. */
FVM_Result fvm_styxrpc_module_ref_bind(FVM_Context *context, FVM_Object *object,
    struct StyxClient *mount, struct StyxRpcModuleSlot *local, const StyxRpcModuleRef *ref)
{
    VariableTarget target = {0};
    if (!ref)
    {
        return FVM_INVALID_ARGUMENT;
    }
    target.mount = mount;
    target.local = local;
    target.writable = ref->writable;
    target.module = ref;
    return bind_variable(context, object, &target);
}
