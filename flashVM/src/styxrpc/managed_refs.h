/* Copyright (c) 2026 bhgv
 * EN: Local identities and staged copy-back for the ordinary Dis managed ref profile.
 * RU: Локальные идентификаторы и подготовка обратной записи обычного профиля ref Dis.
 */
#ifndef FLASHVM_STYXRPC_MANAGED_REFS_H
#define FLASHVM_STYXRPC_MANAGED_REFS_H
#include "flashvm/gc_roots.h"
#include "styxrpc/graph.h"
#include "styxrpc/hybrid.h"
#include "styxrpc/ref_names.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_STYXRPC_REF_SLOTS 8U  /* Ordinary Dis ref argument mask width. */
#define FVM_STYXRPC_REF_FIELDS 8U /* Maximum fields staged per plain ADT shell. */

typedef struct FVM_StyxRef
{
    char type[STYXRPC_MANAGED_SHAPE]; /* Owned exact ref token, empty while defining. */
    FVM_Object *object;    /* Rooted same-context Array, Object or table. */
    const char *names[FVM_STYXRPC_REF_FIELDS]; /* Borrowed keys, or zero for positional slots. */
    unsigned position;     /* Original shape byte position for nested field sites. */
    int uses_names;        /* This identity or its descendants use named objects. */
    FVM_SRecord before;    /* Borrowed original field bytes, without the ref index. */
    FVM_SRecord record;    /* Complete original definition for graph writers. */
    FVM_Value original[FVM_STYXRPC_REF_FIELDS]; /* Rooted live slots before submission. */
    FVM_Value updated[FVM_STYXRPC_REF_FIELDS];  /* Rooted staged copy-back. */
    unsigned count;        /* Fixed number of own fields. */
    unsigned changed;      /* Field mask prepared from the checked reply. */
    unsigned slot;         /* First ref argument position of this identity. */
    StyxRpcHybrid *table_stage; /* Staged table, then old contents after publication. */
} FVM_StyxRef;

typedef struct FVM_StyxRefs
{
    FVM_StyxRef *definitions; /* Native object indexed by wire identity. */
    unsigned capacity;     /* Exact size of the definitions array. */
    int graph;             /* Positional graph permits nested/returned identities. */
    unsigned count;        /* Number of distinct IDs. */
    unsigned originals;    /* Original IDs whose graph slots remain selected. */
    StyxRpcRefNames names; /* Borrowed method map through the call. */
    unsigned element_position; /* Outer-list offset when decoding or packing a channel element. */
    unsigned named_uses;  /* Named identities and values visited, including aliases. */
    unsigned slots;        /* Number of ref positions visited, including nil and aliases. */
    unsigned char *storage; /* Owned client baseline storage; NULL on server. */
    size_t used;           /* Stored baseline byte extent. */
    int (*decode_channel)(FVM_Context *, FVM_GCRootScope *, void *, const char *, unsigned,
        const FVM_SRecord *, FVM_Value *); /* Optional scoped channel decoder with the current shape position. */
    int (*encode_channel)(FVM_Context *, FVM_GCRootScope *, void *, const char *, const FVM_Value *,
        unsigned char *, size_t, size_t *); /* Optional scoped channel encoder. */
    int (*decode_live)(FVM_Context *, FVM_GCRootScope *, void *, const char *, unsigned,
        const FVM_SRecord *, FVM_Value *); /* Optional decoder for live ADT leaves. */
    int (*encode_live)(FVM_Context *, void *, const char *, unsigned, const FVM_Value *, unsigned char,
        unsigned char *, size_t, size_t *); /* 1 for a live definition, 0 for value, -1 on refusal. */
    void *channel_context; /* Borrowed decoder state for one call. */
} FVM_StyxRefs;


/* EN: Project one checked ref token to its direct field list and count.
 * RU: Преобразовать проверенный токен ref в список его непосредственных полей. */
unsigned fvm_styxrpc_ref_fields(const char *type, int graph, char fields[STYXRPC_MANAGED_SHAPE]);


/* [GC:] EN: Read exact own native Array slots without callbacks.
 * RU: Прочитать точные собственные слоты нативного Array без колбэков. */
int fvm_styxrpc_ref_snapshot(FVM_Context *context, FVM_Object *object, unsigned count, FVM_Value *values);


/* [GC:] EN: Copy the own slots of a nonempty plain Array up to limit; return its length or zero.
 * RU: Скопировать собственные слоты непустого простого Array до limit. Вернуть длину либо ноль. */
unsigned fvm_styxrpc_array_snapshot(FVM_Context *context, FVM_Object *object, unsigned limit, FVM_Value *values);


/* [GC:] EN: Read own Object data slots in the compiler's order, without callbacks.
 * RU: Прочитать собственные свойства Object в порядке компилятора, без колбэков. */
int fvm_styxrpc_named_snapshot(FVM_Context *context, FVM_Object *object,
    const char *const *names, unsigned count, FVM_Value *values);


/* [GC:] EN: Build a rooted native Object and install its own named data slots.
 * RU: Создать нативный Object под корнем с собственными именованными свойствами. */
int fvm_styxrpc_named_record(FVM_Context *context, FVM_GCRootScope *roots,
    const char *const *names, unsigned count, const FVM_Value *values, FVM_Value *result);


/* [GC:] EN: Verify all destination slots, then apply staged changes in a nonallocating, callback-free pass.
 * RU: Сверить все слоты назначения, затем применить изменения без выделения и колбэков. */
int fvm_styxrpc_refs_commit(FVM_Context *context, FVM_StyxRefs *refs);


/* [GC:] EN: Encode a nil, first definition or alias; retain baseline for copy-back.
 * RU: Закодировать nil, первое определение или алиас и удержать исходные поля. */
int fvm_styxrpc_ref_encode(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *type, unsigned position, const FVM_Value *value, unsigned char *bytes, size_t capacity, size_t *used);


/* [GC:] EN: Decode a nil, first definition or alias into a rooted local reference.
 * RU: Декодировать nil, первое определение или алиас в локальную ссылку под корнем. */
int fvm_styxrpc_ref_decode(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const char *type, unsigned position, const FVM_SRecord *node, FVM_Value *value);


/* [GC:] EN: Encode changed definitions in first-argument order, skipping aliases and nil.
 * RU: Закодировать изменённые определения в порядке аргументов, пропуская алиасы и nil. */
int fvm_styxrpc_refs_reply(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    unsigned char *bytes, size_t capacity, StyxRpcOutput *output);


/* [GC:] EN: Decode validated updates and preserve unchanged local fields.
 * RU: Декодировать проверенные изменения и сохранить неизменившиеся локальные поля. */
int fvm_styxrpc_refs_stage(FVM_Context *context, FVM_GCRootScope *roots, FVM_StyxRefs *refs,
    const StyxRpcManagedReply *reply);

#ifdef __cplusplus
}
#endif
#endif
