/* Copyright (c) 2026 bhgv
 * [GC:] EN: Record bounded memory and method samples on the owner thread.
 * RU: Записывать ограниченные выборки памяти и методов в потоке владельца.
 */
#include "sampler_state.hpp"
#include "runtime.hpp"
#include "timer.hpp"
#include "string_internal.hpp"
#include "../standard/movieclip_storage.hpp"
#include <new>


/* [GC:] EN: Weak identities valid until the owner collector announces reclamation.
 * RU: Слабые идентификаторы до уведомления об освобождении сборщиком владельца. */
struct FVM_SamplerLive
{
    FVM_Object *object; /* Borrowed pointer erased before object release. */
    uint64_t id;         /* Identity used by immutable Sample values. */
};


/* EN: Lazily allocated bounded owner buffers.
 * RU: Ограниченные буферы владельца, выделяемые по требованию. */
struct FVM_SamplerState
{
    FVM_SampleData samples[FVM_SAMPLER_CAPACITY]; /* Private chronological records. */
    FVM_SamplerLive live[FVM_SAMPLER_CAPACITY]; /* Weak identity table. */
    size_t count;       /* Preserved chronological prefix. */
    size_t live_count;  /* Number of sampled identities still alive. */
    bool active;        /* Accept samples while this flag is true. */

    FVM_SamplerState() : count(0), live_count(0), active(true) {}
};

namespace
{
const uint64_t LastIdentity = (static_cast<uint64_t>(1) << 53) - 1; /* Largest exact AS3 Number ID. */


/* EN: Copy only complete UTF-8 code points from a borrowed label.
 * RU: Копировать только целые символы UTF-8 из заимствованного имени. */
void copy_label(char *label, const FVM_Value &value)
{
    size_t kept = 0;
    if (value.type == FVM_VALUE_STRING && value.string)
    {
        const size_t size = fvm_string_size(value);
        for (size_t at = 0; at < size;)
        {
            unsigned long cp = 0;
            if (fvm_string_read(value.string, size, at, cp) != FVM_OK || at >= FVM_SAMPLER_LABEL_BYTES || !cp)
            {
                break;
            }
            kept = at;
        }
        if (kept)
        {
            std::memcpy(label, value.string, kept);
        }
    }
    label[kept] = 0;
}


/* EN: Append a bounded sample without heap allocation or evaluation.
 * RU: Добавить ограниченную выборку без выделения памяти или вычисления скрипта. */
void record(FVM_Context &context, FVM_SampleKind kind, uint64_t id, size_t size)
{
    FVM_SamplerState &state = *context.avm2_sampler;
    if (state.count == FVM_SAMPLER_CAPACITY)
    {
        return;
    }
    FVM_SampleData &sample = state.samples[state.count++];
    sample = FVM_SampleData();
    sample.kind = kind;
    sample.id = id;
    double now = 0;
    fvm_timer_read(&now);
    sample.time = now * 1000;
    sample.size = size;
    sample.depth = 0;
    for (const FVM_SamplerFrame *frame = context.avm2_sample_frame;
         frame && sample.depth < FVM_SAMPLER_CALL_DEPTH; frame = frame->previous)
    {
        copy_label(sample.stack[sample.depth++], frame->name);
    }
}
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
FVM_SamplerFrame::FVM_SamplerFrame(FVM_Context *owner, const FVM_Value &label)
    : context(owner), previous(owner->avm2_sample_frame), name(label)
{
    owner->avm2_sample_frame = this;
    if (fvm_sampler_active(*owner))
    {
        record(*owner, FVM_SampleCall, 0, 0);
    }
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
FVM_SamplerFrame::~FVM_SamplerFrame()
{
    context->avm2_sample_frame = previous;
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
FVM_Result fvm_sampler_start(FVM_Context &context)
{
    if (!context.avm2_sampler)
    {
        context.avm2_sampler = new (std::nothrow) FVM_SamplerState;
    }
    if (!context.avm2_sampler)
    {
        return FVM_OUT_OF_MEMORY;
    }
    context.avm2_sampler->active = true;
    return FVM_OK;
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
void fvm_sampler_pause(FVM_Context &context)
{
    if (context.avm2_sampler)
    {
        context.avm2_sampler->active = false;
    }
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
void fvm_sampler_clear(FVM_Context &context)
{
    if (context.avm2_sampler)
    {
        context.avm2_sampler->count = 0;
    }
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
void fvm_sampler_stop(FVM_Context &context)
{
    delete context.avm2_sampler;
    context.avm2_sampler = 0;
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
bool fvm_sampler_active(const FVM_Context &context)
{
    return context.avm2_sampler && context.avm2_sampler->active;
}


/* [GC:] EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
void fvm_sampler_allocate(FVM_Context &context, FVM_Object &object)
{
    if (!fvm_sampler_active(context) || !context.avm2_sample_frame || context.gc_collecting)
    {
        return;
    }
    FVM_SamplerState &state = *context.avm2_sampler;
    if (state.count == FVM_SAMPLER_CAPACITY || state.live_count == FVM_SAMPLER_CAPACITY ||
        context.avm2_sample_identity == LastIdentity)
    {
        return;
    }
    FVM_SamplerLive &entry = state.live[state.live_count++];
    entry.object = &object;
    entry.id = ++context.avm2_sample_identity;
    record(context, FVM_SampleAllocation, entry.id, fvm_sampler_object_size(object));
}


/* [GC:] EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
void fvm_sampler_release(FVM_Context &context, FVM_Object &object)
{
    if (!context.avm2_sampler)
    {
        return;
    }
    FVM_SamplerState &state = *context.avm2_sampler;
    for (size_t i = 0; i < state.live_count; ++i)
    {
        if (state.live[i].object == &object)
        {
            if (state.active)
            {
                record(context, FVM_SampleRelease, state.live[i].id, fvm_sampler_object_size(object));
            }
            state.live[i] = state.live[--state.live_count];
            return;
        }
    }
}


/* [GC:] EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
FVM_Object *fvm_sampler_object(const FVM_Context &context, uint64_t id)
{
    const FVM_SamplerState *state = context.avm2_sampler;
    for (size_t i = 0; state && i < state->live_count; ++i)
    {
        if (state->live[i].id == id)
        {
            return state->live[i].object;
        }
    }
    return 0;
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
size_t fvm_sampler_count(const FVM_Context &context)
{
    return context.avm2_sampler ? context.avm2_sampler->count : 0;
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
bool fvm_sampler_read(const FVM_Context &context, size_t index, FVM_SampleData &out)
{
    if (!context.avm2_sampler || index >= context.avm2_sampler->count)
    {
        return false;
    }
    out = context.avm2_sampler->samples[index];
    return true;
}


/* EN/RU: See sampler_state.hpp. / См. sampler_state.hpp. */
size_t fvm_sampler_object_size(const FVM_Object &object)
{
    return sizeof(FVM_Object) + object.indexed.size() * sizeof(fvm_movieclip_storage::Slots::entry) +
        object.properties.size() * sizeof(fvm_movieclip_storage::Properties::entry);
}
