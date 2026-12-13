/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bounded owner-local memory and call samples, with no strong reference to sampled objects.
 * RU: Ограниченные выборки памяти и вызовов для владельца без сильных ссылок на объекты.
 */
#ifndef FVM_CORE_SAMPLER_STATE_HPP
#define FVM_CORE_SAMPLER_STATE_HPP
#include "flashvm/value.h"
#include <stdint.h>

#define FVM_SAMPLER_CAPACITY 256U /* Maximum recorded samples and live weak identities per owner. */
#define FVM_SAMPLER_CALL_DEPTH 4U /* Maximum copied frame labels in one sample. */
#define FVM_SAMPLER_LABEL_BYTES 96U /* Bytes per copied UTF-8 frame name, including terminator. */

enum FVM_SampleKind
{
    FVM_SampleCall,       /* Entry of a verified script method. */
    FVM_SampleAllocation, /* Publication of an owner-local managed object. */
    FVM_SampleRelease     /* Reclamation of a previously sampled object. */
};

struct FVM_SamplerFrame;
struct FVM_SamplerState;

struct FVM_SampleData
{
    FVM_SampleKind kind; /* Entry, allocation or release. */
    uint64_t id;         /* Opaque monotonically increasing object identity. */
    double time;         /* Owner monotonic timestamp in microseconds. */
    size_t size;         /* Shallow managed storage measured in bytes. */
    size_t depth;        /* Number of copied entry labels. */
    char stack[FVM_SAMPLER_CALL_DEPTH][FVM_SAMPLER_LABEL_BYTES]; /* Frames from innermost to outermost. */
};


/* EN: Borrow one method label across a verified call and sample its entry if enabled.
 * RU: Заимствовать имя метода на время проверенного вызова и записать вход при профилировании. */
struct FVM_SamplerFrame
{
    FVM_Context *context; /* Owning execution context. */
    FVM_SamplerFrame *previous; /* Previous active method frame. */
    FVM_Value name; /* Counted label borrowed from the retained ABC. */

    FVM_SamplerFrame(FVM_Context *owner, const FVM_Value &label);
    ~FVM_SamplerFrame();

  private:

    FVM_SamplerFrame(const FVM_SamplerFrame &);
    FVM_SamplerFrame &operator=(const FVM_SamplerFrame &);
};

/* EN: Start or pause recording, clear records or free the session.
 * RU: Запустить или приостановить запись, очистить записи либо освободить сеанс. */
FVM_Result fvm_sampler_start(FVM_Context &context);
void fvm_sampler_pause(FVM_Context &context);
void fvm_sampler_clear(FVM_Context &context);
void fvm_sampler_stop(FVM_Context &context);
bool fvm_sampler_active(const FVM_Context &context);

/* [GC:] EN: Observe object publication or reclamation without allocating or invoking the VM.
 * RU: Учесть публикацию или освобождение объекта без выделения памяти и вызова VM. */
void fvm_sampler_allocate(FVM_Context &context, FVM_Object &object);
void fvm_sampler_release(FVM_Context &context, FVM_Object &object);

/* [GC:] EN: Borrow a live sampled object or read a copied record by index.
 * RU: Заимствовать живой объект выборки либо прочитать копию записи по индексу. */
FVM_Object *fvm_sampler_object(const FVM_Context &context, uint64_t id);
size_t fvm_sampler_count(const FVM_Context &context);
bool fvm_sampler_read(const FVM_Context &context, size_t index, FVM_SampleData &out);

/* EN: Approximate bytes directly owned by the value, without tracing references.
 * RU: Оценить объём памяти самого значения без обхода ссылок. */
size_t fvm_sampler_object_size(const FVM_Object &object);
#endif
