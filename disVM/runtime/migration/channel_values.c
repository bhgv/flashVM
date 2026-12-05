/* Copyright (c) 2026 bhgv
 * EN: Recreate local channel buffers and array views from stable object identity.
 * RU: Восстановить буферы локальных каналов и срезы по идентичности объектов.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "record_new.h"
#include "heap_counts.h"
#include "type_counts.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "state_source.h"
#include "state_restore.h"
#include <limits.h>


extern void movb(void); /* Hosted byte mover. */
extern void movw(void); /* Hosted word mover. */
extern void movf(void); /* Hosted real mover. */
extern void movl(void); /* Hosted big mover. */
extern void movm(void); /* Hosted scalar tuple mover. */


/* EN/RU: Stable local mover codes, with native callbacks selected only on this host.
 * Стабильные коды локальных операций, нативные обработчики выбираются на хосте. */
enum
{
    MoveByte, /* BYTE payload. */
    MoveWord, /* WORD payload. */
    MoveReal, /* REAL payload. */
    MoveBig, /* LONG payload. */
    MovePointer, /* Mapped guest reference. */
    MoveBytes, /* Fixed-size scalar tuple. */
    MoveTyped /* Descriptor-mapped tuple. */
};

typedef void (*MoveChannel)(void); /* Existing hosted mover signature. */
static const MoveChannel movers[] = {movb, movw, movf, movl, movp, movm, movtmp}; /* No pointer crosses the wire. */


/* EN: Capture a local ring under the source freeze. Native proxy and pending wait records are private.
 * RU: Снять локальный буфер под остановкой. Нативный прокси и активные ожидания приватны. */
int dvm_migration_source_channel(Capture *capture, SourceObject *object, const Channel *channel)
{
    if (channel->aux || !channel->send || channel->send->prog || channel->send->next ||
        !channel->recv || channel->recv->prog || channel->recv->next || !channel->buf ||
        channel->size < 0 || channel->front < 0)
    {
        return 0;
    }
    uint32_t kind = 0;
    while (kind < sizeof(movers) / sizeof(*movers) && movers[kind] != channel->mover)
    {
        kind++;
    }
    if (kind >= sizeof(movers) / sizeof(*movers))
    {
        return 0;
    }
    object->kind = MigrationChannel;
    object->scope = kind;
    object->count = UINT32_MAX;
    if (kind == MoveTyped)
    {
        object->channel_type = channel->mid.t;
        if (!object->channel_type || object->channel_type == H)
        {
            return 0;
        }
    }
    else if (kind == MoveBytes)
    {
        if (channel->mid.w <= 0 || channel->mid.w > INT_MAX)
        {
            return 0;
        }
        object->descriptor = (uint32_t)channel->mid.w;
    }
    if (channel->buf != H && !dvm_migration_source_object(capture, channel->buf, &object->count))
    {
        return 0;
    }
    return 1;
}


/* EN: Encode portable queue geometry after all referenced image types are known.
 * RU: Записать переносимую геометрию очереди после разрешения типов. */
int dvm_migration_emit_channel(Capture *capture, SourceObject *object)
{
    const Channel *channel = object->value;
    uint32_t scope = UINT32_MAX;
    if (object->channel_type &&
        !dvm_migration_source_type(capture, object->channel_type, &scope, &object->descriptor))
    {
        return 0;
    }
    if (!dvm_migration_put(&object->binding, scope) ||
        !dvm_migration_put(&object->binding, (uint32_t)channel->front) ||
        !dvm_migration_put(&object->binding, (uint32_t)channel->size))
    {
        return 0;
    }
    object->region = (SourceRegion){object->binding.data, NULL, object->binding.size, 0};
    return 1;
}


/* EN: Resolve a normal managed local channel before any of the buffer graph is connected.
 * RU: Создать обычный управляемый канал до установки связей буфера. */
void *dvm_migration_restore_channel(MigrationRestore *state, const RestoreObject *object)
{
    uint32_t scope, front, size;
    MigrationRead wire = {object->region.values, object->region.size};
    if (!state->graph || object->region.count || object->scope >= sizeof(movers) / sizeof(*movers) ||
        !dvm_migration_get(&wire, &scope) || !dvm_migration_get(&wire, &front) ||
        !dvm_migration_get(&wire, &size) || wire.size || front > INT_MAX || size > INT_MAX)
    {
        return H;
    }
    Type *type = NULL;
    if (object->scope == MoveTyped)
    {
        if (scope >= state->image_count || object->descriptor >= (uint32_t)state->images[scope].module->ntype)
        {
            return H;
        }
        type = state->images[scope].module->type[object->descriptor];
    }
    if ((object->scope == MoveBytes ? !object->descriptor || object->descriptor > INT_MAX :
         object->scope == MoveTyped ? !type : object->descriptor != 0) ||
        (object->scope != MoveTyped && scope != UINT32_MAX))
    {
        return H;
    }
    Channel *channel = H;
    dvm_runtime_channel_new(&channel, type, 0, movers[object->scope], 0);
    if (object->scope == MoveBytes)
    {
        channel->mid.w = object->descriptor;
    }
    channel->front = front;
    channel->size = size;
    return channel;
}


/* EN: Attach the buffered values to the exact local mover and ring extent.
 * RU: Подключить значения буфера к точной операции и границам кольца. */
int dvm_migration_attach_channel(MigrationRestore *state, RestoreObject *object)
{
    Channel *channel = object->value;
    if (object->count == UINT32_MAX)
    {
        return !channel->size && !channel->front;
    }
    if (object->count >= state->object_count || state->objects[object->count].kind != MigrationArray)
    {
        return 0;
    }
    Array *buffer = state->objects[object->count].value;
    static Type *const primitives[] = {&Tbyte, &Tword, &Treal, &Tlong, &Tptr};
    if (channel->front >= buffer->len || channel->size > buffer->len ||
        (object->scope < MoveBytes && buffer->t != primitives[object->scope]) ||
        (object->scope == MoveBytes && (buffer->t->np || buffer->t->size != channel->mid.w)) ||
        (object->scope == MoveTyped && buffer->t != channel->mid.t))
    {
        return 0;
    }
    Heap *heap = D2H(buffer);
    dvm_runtime_heap_retain(&heap->ref);
    Setmark(heap);
    channel->buf = buffer;
    return 1;
}


/* EN: Construct a view of already allocated backing storage with its own strong parent reference.
 * RU: Создать срез уже выделенного массива с собственной сильной ссылкой на него. */
void *dvm_migration_restore_view(MigrationRestore *state, const RestoreObject *object)
{
    if (!state->graph || object->region.size || object->region.count || object->scope >= state->object_count ||
        state->objects[object->scope].kind != MigrationArray)
    {
        return H;
    }
    Array *root = state->objects[object->scope].value;
    unsigned width = (unsigned)root->t->size;
    uint32_t start = object->descriptor / width;
    if (object->descriptor % width || start > (uint64_t)root->len ||
        object->count > (uint64_t)root->len - start)
    {
        return H;
    }
    Array *view = H2D(Array *, heap(&Tarray));
    Heap *heap = D2H(root);
    dvm_runtime_heap_retain(&heap->ref);
    dvm_runtime_type_retain(&root->t->ref);
    Setmark(heap);
    view->root = root;
    view->t = root->t;
    view->data = root->data + object->descriptor;
    view->len = object->count;
    return view;
}
