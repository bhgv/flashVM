/* Copyright (c) 2026 bhgv
 * EN: Reflect checked Dis declarations into Limbo-owned strings and byte arrays.
 * RU: Преобразование проверенных деклараций Dis в строки и массивы владельца Limbo.
 */
#include "cap_internal.h"
#include "module_shapes.h"
#include "shared_bytes.h"
#include "vfsnative_decl.h"
#include <stddef.h>


/* EN: Native return layout for Vfsnative.moduledeclaration.
 * RU: Нативный формат результата Vfsnative.moduledeclaration. */
typedef struct ModuleSource
{
    String *name;   /* Owned result module name, or nil. */
    String *source; /* Owned public declaration, or nil. */
} ModuleSource;


/* EN: Native return layout for Vfsnative.modulesymbol.
 * RU: Нативный формат результата Vfsnative.modulesymbol. */
typedef struct ModuleSymbol
{
    WORD kind;      /* ASCII declaration kind, zero when absent. */
    String *source; /* Entire declaration block containing the symbol. */
    WORD type;      /* ASCII value type, or zero without a scalar value. */
    String *value;  /* Counted UTF-8 or exact decimal numeric text. */
} ModuleSymbol;


/* [GC:] EN: Copy and publish metadata belonging to the rooted original anchor.
 * RU: Скопировать и опубликовать метаданные удержанного исходного anchor. */
void Vfsnative_moduleinfo(void *frame)
{
    F_Vfsnative_moduleinfo call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Vfsnative_moduleinfo, ret), sizeof(*call.ret));
    StyxRpcDisBytes info = dvm_loaded_description(dvm_sys_owner(&call.anchor));
    if (!info.size)
    {
        dvm_cap_publish(H, call.ret);
        return;
    }
    Array *bytes = H2D(Array *, heaparray(&Tbyte, (int)info.size));
    if (waserror())
    {
        destroy(bytes);
        nexterror();
    }
    ptradd(D2H(bytes));
    poperror();
    memcpy(bytes->data, info.data, info.size);
    Setmark(D2H(bytes));
    dvm_cap_publish(bytes, call.ret);
}


/* EN: Borrow one array only while copying; expose views of the owned snapshot.
 * RU: Заимствовать массив только на время копирования. Выдать виды собственной копии. */
static unsigned char *read_info(Array *array, StyxRpcDisInfo *info)
{
    if (!array || array == H || array->len <= 0 || (size_t)array->len > STYXRPC_DIS_INFO_LIMIT)
    {
        return NULL;
    }
    size_t size = (size_t)array->len;
    unsigned char *snapshot = malloc(size);
    if (snapshot && !dvm_runtime_bytes_snapshot(array->data, snapshot, size) &&
        styxrpc_dis_info_parse(snapshot, size, info))
    {
        return snapshot;
    }
    free(snapshot);
    return NULL;
}


/* [GC:] EN: Reset the tuple's string slots, then publish two owned strings.
 * RU: Сбросить строки кортежа, затем опубликовать две собственные строки. */
void Vfsnative_moduledeclaration(void *frame)
{
    F_Vfsnative_moduledeclaration call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Vfsnative_moduledeclaration, ret), sizeof(ModuleSource));
    ModuleSource *result = (ModuleSource *)call.ret;
    StyxRpcDisInfo info;
    unsigned char *snapshot = read_info(dvm_sys_owner(&call.info), &info);
    if (waserror())
    {
        free(snapshot);
        nexterror();
    }
    dvm_cap_publish(H, &result->name);
    dvm_cap_publish(H, &result->source);
    if (snapshot)
    {
        dvm_cap_publish_string((char *)info.name.data, info.name.size, &result->name);
        dvm_cap_publish_string((char *)info.source.data, info.source.size, &result->source);
    }
    poperror();
    free(snapshot);
}


/* [GC:] EN: Select a by-name declaration and represent its optional constant.
 * RU: Выбрать декларацию по имени и представить необязательную константу. */
void Vfsnative_modulesymbol(void *frame)
{
    F_Vfsnative_modulesymbol call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Vfsnative_modulesymbol, ret), sizeof(ModuleSymbol));
    ModuleSymbol *result = (ModuleSymbol *)call.ret;
    char name[STYXRPC_DIS_SYMBOL_NAME + 1];
    StyxRpcDisInfo info;
    StyxRpcDisSymbol symbol;
    unsigned char *snapshot = dvm_cap_text(dvm_sys_owner(&call.name), name, sizeof(name)) ?
        read_info(dvm_sys_owner(&call.info), &info) : NULL;
    int valid = snapshot && styxrpc_dis_info_find(&info, name, strlen(name), &symbol);
    if (waserror())
    {
        free(snapshot);
        nexterror();
    }
    dvm_cap_publish(H, &result->source);
    dvm_cap_publish(H, &result->value);
    WORD kind = valid ? symbol.kind : 0;
    WORD type = valid ? symbol.value_type : 0;
    dvm_sys_scalar_result(&kind, &result->kind, sizeof(kind));
    dvm_sys_scalar_result(&type, &result->type, sizeof(type));
    if (valid)
    {
        dvm_cap_publish_string((char *)symbol.source.data, symbol.source.size, &result->source);
        if (symbol.value_type)
        {
            dvm_cap_publish_string((char *)symbol.value.data, symbol.value.size, &result->value);
        }
    }
    poperror();
    free(snapshot);
}
