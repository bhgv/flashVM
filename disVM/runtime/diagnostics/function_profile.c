/* Copyright (c) 2026 bhgv
 * EN: Track inclusive function time on the actual Dis guest stack.
 * RU: Измерять полное время функций по фактическому гостевому стеку Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "interp.h"
#include "function_profile.h"
#include "function_profile_store.h"
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PROFILE_STACK_LIMIT 1024U /* Timed frames per dedicated resident thread. */

typedef struct TimedFrame
{
    const void *address;   /* Identity of the guest frame, never dereferenced later. */
    const Module *module;  /* Identity of its active module, never dereferenced later. */
    uint64_t start;        /* Monotonic start for the inclusive interval. */
    unsigned slot;         /* Stable summary row, or NONE when dropped. */
} TimedFrame;

typedef struct TimedStack
{
    const Prog *owner;                    /* Numeric identity, borrowed while dispatching. */
    unsigned depth;                       /* Number of occupied stack entries. */
    TimedFrame frames[PROFILE_STACK_LIMIT]; /* Snapshot of timed activations on this native thread. */
} TimedStack;

int dvm_function_profiling;                         /* Frozen before launch. */
static __thread TimedStack *active;                 /* Allocated only on profiled guest owners. */
static pthread_mutex_t profile_lock = PTHREAD_MUTEX_INITIALIZER; /* Protects detached summaries. */
static FVM_FunctionProfile profile;                 /* Shared process totals under profile_lock. */


/* EN: Read nonzero monotonic nanoseconds, with zero for an unavailable sample.
 * RU: Прочитать монотонное время в наносекундах. Ноль при отказе часов. */
static uint64_t now_ns(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) || time.tv_sec < 0)
    {
        return 0;
    }
    return (uint64_t)time.tv_sec * UINT64_C(1000000000) + (uint64_t)time.tv_nsec;
}


/* EN/RU: See function_profile.h. / См. function_profile.h. */
void dvm_function_profile_start(void)
{
    const char *setting = getenv("VM_FUNCTION_PROFILE");
    dvm_function_profiling = setting && !strcmp(setting, "1");
}


/* EN: Retire down to a surviving depth and accumulate completed intervals.
 * RU: Снять завершившиеся кадры до заданной глубины и накопить длительности. */
static void finish_frames(unsigned depth, uint64_t finished)
{
    if (active->depth == depth)
    {
        return;
    }
    pthread_mutex_lock(&profile_lock);
    while (active->depth > depth)
    {
        const TimedFrame *frame = &active->frames[--active->depth];
        if (frame->slot != FVM_FUNCTION_PROFILE_NONE && frame->start && finished >= frame->start)
        {
            fvm_function_profile_add(&profile, frame->slot, finished - frame->start);
        }
    }
    pthread_mutex_unlock(&profile_lock);
}


/* EN: Resolve the exact exported entry. Local functions without a symbol use the entry PC.
 * RU: Найти точный экспорт по адресу. Локальные функции без символа обозначаются входным PC. */
static const char *entry_name(const Module *module, const Inst *pc)
{
    for (const Link *link = module->ext; link && link->name; ++link)
    {
        if (link->u.pc == pc)
        {
            return link->name;
        }
    }
    return pc == module->entry ? "init" : "";
}


/* EN: Find the newest recorded entry with the same frame identity.
 * RU: Найти новейший сохранённый кадр с тем же адресом. */
static unsigned frame_depth(const void *address)
{
    unsigned depth = active->depth;
    while (depth && active->frames[depth - 1].address != address)
    {
        --depth;
    }
    return depth;
}


/* EN/RU: See function_profile.h. / См. function_profile.h. */
void dvm_function_profile_frame(const Prog *owner, const Module *module, const void *frame, const Inst *pc)
{
    if (!owner || !module || module == H || !frame || frame == H || !pc)
    {
        return;
    }
    if (!active)
    {
        active = calloc(1, sizeof(*active));
        if (!active)
        {
            return;
        }
    }
    if (active->owner != owner)
    {
        finish_frames(0, now_ns());
        active->owner = owner;
    }
    if (active->depth)
    {
        TimedFrame *top = &active->frames[active->depth - 1];
        if (top->address == frame && top->module == module)
        {
            return;
        }
    }
    uintptr_t begin = (uintptr_t)module->prog;
    uintptr_t current = (uintptr_t)pc;
    if (!begin || module->nprog <= 0 || current < begin ||
        (current - begin) % sizeof(*pc) || (current - begin) / sizeof(*pc) >= (size_t)module->nprog)
    {
        return;
    }
    uint64_t stamp = now_ns();
    unsigned existing = frame_depth(frame);
    if (existing)
    {
        finish_frames(existing, stamp);
        if (active->frames[existing - 1].module == module)
        {
            return; /* The current activation resumed after a return or unwind. */
        }
        finish_frames(existing - 1, stamp);
    }
    else
    {
        const void *parent;
        memcpy(&parent, (const unsigned char *)frame + offsetof(Frame, fp), sizeof(parent));
        unsigned caller = frame_depth(parent);
        if (!caller && active->depth == PROFILE_STACK_LIMIT)
        {
            return; /* A deeper untracked activation leaves all timed callers intact. */
        }
        finish_frames(caller, stamp);
    }
    if (active->depth < PROFILE_STACK_LIMIT)
    {
        const char *name = module->path ? module->path : module->name;
        pthread_mutex_lock(&profile_lock);
        unsigned slot = fvm_function_profile_site(&profile, name ? name : "", entry_name(module, pc),
            (uint64_t)((current - begin) / sizeof(*pc)));
        pthread_mutex_unlock(&profile_lock);
        active->frames[active->depth++] = (TimedFrame){frame, module, stamp, slot};
    }
}


/* EN/RU: See function_profile.h. / См. function_profile.h. */
void dvm_function_profile_finish(void)
{
    if (active)
    {
        finish_frames(0, now_ns());
        free(active);
        active = NULL;
    }
}


/* EN/RU: See function_profile.h. / См. function_profile.h. */
void dvm_function_profile_read(FVM_FunctionProfileSample *out)
{
    pthread_mutex_lock(&profile_lock);
    fvm_function_profile_copy(dvm_function_profiling ? &profile : NULL, out);
    pthread_mutex_unlock(&profile_lock);
}


/* EN/RU: See function_profile.h. / См. function_profile.h. */
void dvm_function_profile_report(void)
{
    if (dvm_function_profiling)
    {
        dvm_function_profile_finish();
        fvm_function_profile_emit(&profile, "disvm");
    }
}
