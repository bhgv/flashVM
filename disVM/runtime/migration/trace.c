/* Copyright (c) 2026 bhgv
 * EN: Track explicit address-producing bytecodes in opted-in source owners.
 * RU: Отслеживать инструкции, создающие адреса, у явно включённых источников.
 */
#include "lib9.h"
#include "interp.h"
#include "isa.h"
#include "trace.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* EN/RU: An unmapped address-sized write. / Запись указателя вне карты GC. */
typedef struct MigrationSlot
{
    void *cell;
    int kind;
    uintptr_t original; /* Verify even stores performed by a native callee. */
} MigrationSlot;

/* EN/RU: Module bindings recovered through an original import site. / Привязка по исходному месту импорта. */
typedef struct MigrationBinding
{
    const Module *owner;
    const Modlink *link;
    int ordinal;
} MigrationBinding;


/* EN: Check two decoded byte ranges without doing arithmetic on unrelated pointers.
 * RU: Проверить пересечение декодированных областей без арифметики указателей. */
static int overlaps(const void *first, size_t size, const void *second, size_t span)
{
    uintptr_t a = (uintptr_t)first, b = (uintptr_t)second;
    return a <= b ? b - a < size : a - b < span;
}


/* EN: Reserve native bookkeeping without an artificial payload limit.
 * RU: Зарезервировать журнал без искусственного ограничения размера. */
static void *grow(void *items, size_t count, size_t *capacity, size_t width)
{
    if (count < *capacity)
    {
        return items;
    }
    if (*capacity > SIZE_MAX / width / 2)
    {
        return NULL;
    }
    size_t next = *capacity ? *capacity * 2 : 16;
    void *result = realloc(items, next * width);
    if (result)
    {
        *capacity = next;
    }
    return result;
}


/* EN: Invalidate overlapping old slots, refusing a partial pointer overwrite.
 * RU: Удалить перекрытые ячейки, отклоняя частичную перезапись указателя. */
static void overwrite(MigrationTrace *trace, void *cell, size_t width)
{
    for (size_t i = 0; i < trace->count;)
    {
        void *old = trace->slots[i].cell;
        if (!overlaps(cell, width, old, sizeof(void *)))
        {
            i++;
            continue;
        }
        if ((uintptr_t)old < (uintptr_t)cell || width < sizeof(void *) ||
            (uintptr_t)old - (uintptr_t)cell > width - sizeof(void *))
        {
            trace->failure = "partial write to a native-address cell";
        }
        trace->slots[i] = trace->slots[--trace->count];
    }
}


/* EN: Recognize the result size of portable scalar and GC-aware operations.
 * RU: Определить размер результата переносимых скалярных операций и операций GC. */
static int result_width(unsigned op)
{
    switch (op)
    {
    case IMOVB: case ICVTWB: case IADDB: case ISUBB: case IMULB: case IDIVB:
    case IMODB: case IANDB: case IORB: case IXORB: case ISHLB: case ISHRB: case IHEADB:
        return sizeof(BYTE);
    case IMOVW: case ICVTBW: case ICVTFW: case IADDW: case ISUBW: case IMULW:
    case IDIVW: case IMODW: case IANDW: case IORW: case IXORW: case ISHLW: case ISHRW:
    case ILSRW: case ILENC: case ILENA: case ILENL: case IINDC: case ICVTCW:
    case ICVTLW: case IEXPW: case IHEADW: case ICVTSW:
        return sizeof(WORD);
    case IMOVF: case IADDF: case ISUBF: case IMULF: case IDIVF: case INEGF:
    case ICVTWF: case ICVTLF: case ICVTCF: case IEXPF: case IHEADF:
        return sizeof(REAL);
    case IMOVL: case IADDL: case ISUBL: case IMULL: case IDIVL: case IMODL:
    case IANDL: case IORL: case IXORL: case ISHLL: case ISHRL: case ILSRL: case ICVTWL:
    case ICVTFL: case ICVTCL: case IEXPL: case IHEADL:
        return sizeof(LONG);
    case ICVTWS:
        return sizeof(SHORT);
    case INEWCB: case INEWCW: case INEWCF: case INEWCL: case INEWCP: case INEWCM: case INEWCMP:
    case ISLICEA: case IMOVP: case ILOAD: case ISELF: case INEW: case INEWZ: case INEWA:
    case INEWAZ: case IMNEWZ: case IADDC: case ICVTWC: case ICVTLC: case ICVTFC: case ICVTAC:
    case ICVTCA: case IHEADP: case ITAIL: case ICONSB: case ICONSW: case ICONSL:
    case ICONSP: case ICONSF: case ISLICEC:
        return sizeof(void *);
    default:
        return 0;
    }
}


/* EN: Reject using an untyped native address as a guest scalar operand.
 * RU: Отклонить использование нетипизированного адреса как скаляра гостя. */
static void scalar_read(MigrationTrace *trace, const void *cell, size_t width)
{
    if (!cell || cell == H)
    {
        return;
    }
    for (size_t i = 0; i < trace->count; i++)
    {
        if (overlaps(cell, width, trace->slots[i].cell, sizeof(void *)))
        {
            trace->failure = "native address used as a scalar";
            break;
        }
    }
}


/* EN/RU: See trace.h. / См. trace.h. */
void dvm_migration_trace_begin(MigrationTrace *trace, unsigned op, const REG *r)
{
    if (trace->failure)
    {
        return;
    }
    trace->opcode = op;
    trace->width = 0;
    trace->address = 0;
    trace->write = r->d;
    trace->copy = NULL;

    if (op == IFRAME || op == IMFRAME || op == ILEA || op == IMOVPC ||
        op == IINDX || op == IINDW || op == IINDB || op == IINDL || op == IINDF)
    {
        trace->width = sizeof(void *);
        if (op == IFRAME || op == IMFRAME)
        {
            trace->address = DVM_MIG_FRAME;
        }
        else if (op == IMOVPC)
        {
            trace->address = DVM_MIG_PC;
        }
        else
        {
            trace->address = DVM_MIG_ADDRESS;
            if (op != ILEA)
            {
                trace->write = r->m;
            }
        }
        return;
    }

    if (op == IRET || op == IMCALL || op == ISEND || op == IRECV || op == IALT ||
        op == INBALT || op == ISPAWN || op == IMSPAWN || op == IJMP || op == ICALL ||
        op == INOP || op == IECLR || op == IEXIT)
    {
        return;
    }

    if (op == IRAISE)
    {
        scalar_read(trace, r->s, sizeof(void *));
        return;
    }

    if (op == IMOVM || op == IMOVMP || op == ISLICELA)
    {
        scalar_read(trace, r->m, sizeof(WORD));
        return;
    }
    if (op == IGOTO)
    {
        /* A successful original GOTO checked its integer jump-table index. Discard any
         * provenance left at that cell by a withdrawn or completed ALT selection.
         * Успешный GOTO проверил целый индекс. Снять прежнюю метку с ячейки выбора ALT. */
        trace->write = r->s;
        trace->width = sizeof(WORD);
        return;
    }
    if (op == ICASE || op == ICASEC || op == ICASEL)
    {
        scalar_read(trace, r->s, op == ICASEL ? sizeof(LONG) : op == ICASEC ? sizeof(void *) : sizeof(WORD));
        return;
    }
    if ((op >= IBEQB && op <= IBGEC) || (op >= IBNEL && op <= IBEQL))
    {
        scalar_read(trace, r->s, sizeof(WORD));
        scalar_read(trace, r->m, sizeof(WORD));
        return;
    }

    trace->width = result_width(op);
    if (!trace->width)
    {
        trace->failure = "executed opcode outside the snapshot profile";
        return;
    }

    /* Builtin channel constructors use only the optional middle capacity.
     * Встроенные конструкторы каналов читают только необязательный размер буфера. */
    if (op != INEWCB && op != INEWCW && op != INEWCF && op != INEWCL && op != INEWCP && op != ISELF)
    {
        scalar_read(trace, r->s, sizeof(WORD));
    }
    if (r->m != r->d)
    {
        scalar_read(trace, r->m, sizeof(WORD));
    }
}


/* EN/RU: See trace.h. / См. trace.h. */
void dvm_migration_trace_copy(MigrationTrace *trace, const void *source, void *target, size_t size)
{
    trace->copy = source;
    trace->write = target;
    trace->width = size;
}


/* EN: Relocate the tracked cells of a completed memmove, including overlapping spans.
 * RU: Перенести учтённые ячейки завершённого memmove, включая перекрывающиеся области. */
static void copy_slots(MigrationTrace *trace)
{
    if (trace->copy == trace->write)
    {
        return;
    }
    MigrationSlot *copied = NULL;
    size_t count = 0, capacity = 0;
    for (size_t i = 0; i < trace->count; i++)
    {
        MigrationSlot slot = trace->slots[i];
        if (!overlaps(trace->copy, trace->width, slot.cell, sizeof(void *)))
        {
            continue;
        }
        uintptr_t start = (uintptr_t)trace->copy, cell = (uintptr_t)slot.cell;
        if (cell < start || trace->width < sizeof(void *) || cell - start > trace->width - sizeof(void *))
        {
            trace->failure = "partial copy of a native-address cell";
            break;
        }
        slot.cell = (unsigned char *)trace->write + (cell - start);
        uintptr_t actual;
        memcpy(&actual, slot.cell, sizeof(actual));
        if ((uintptr_t)slot.cell % sizeof(void *) || actual != slot.original)
        {
            trace->failure = "cannot verify a copied native-address cell";
            break;
        }
        void *storage = grow(copied, count, &capacity, sizeof(*copied));
        if (!storage)
        {
            trace->failure = "cannot retain copied address provenance";
            break;
        }
        copied = storage;
        copied[count++] = slot;
    }
    overwrite(trace, trace->write, trace->width);
    for (size_t i = 0; i < count && !trace->failure; i++)
    {
        void *storage = grow(trace->slots, trace->count, &trace->capacity, sizeof(*trace->slots));
        if (!storage)
        {
            trace->failure = "cannot retain address provenance";
            break;
        }
        trace->slots = storage;
        trace->slots[trace->count++] = copied[i];
    }
    free(copied);
}


/* EN: Complete source-side import identity bookkeeping.
 * RU: Зафиксировать происхождение импортированной привязки. */
void dvm_migration_trace_bind(MigrationTrace *trace, const Module *owner, const Modlink *link, int ordinal)
{
    if (trace->failure || !link || link == H || link->prog)
    {
        return;
    }
    for (size_t i = 0; i < trace->binding_count; i++)
    {
        if (trace->bindings[i].link == link)
        {
            trace->bindings[i] = (MigrationBinding){owner, link, ordinal};
            return;
        }
    }
    void *storage = grow(trace->bindings, trace->binding_count, &trace->binding_capacity, sizeof(*trace->bindings));
    if (!storage)
    {
        trace->failure = "cannot retain import identity";
        return;
    }
    trace->bindings = storage;
    trace->bindings[trace->binding_count++] = (MigrationBinding){owner, link, ordinal};
}


/* EN/RU: See trace.h. / См. trace.h. */
void dvm_migration_trace_end(MigrationTrace *trace)
{
    if (trace->failure || !trace->width)
    {
        return;
    }
    if (trace->copy)
    {
        copy_slots(trace);
        return;
    }
    overwrite(trace, trace->write, trace->width);
    if (trace->address)
    {
        if (!trace->write || trace->write == H || (uintptr_t)trace->write % sizeof(void *))
        {
            trace->failure = "unaligned native-address cell";
            return;
        }
        uintptr_t original;
        memcpy(&original, trace->write, sizeof(original));
        void *storage = grow(trace->slots, trace->count, &trace->capacity, sizeof(*trace->slots));
        if (!storage)
        {
            trace->failure = "cannot retain address provenance";
            return;
        }
        trace->slots = storage;
        trace->slots[trace->count++] = (MigrationSlot){trace->write, trace->address, original};
    }
}


/* EN/RU: See trace.h. Values are borrowed in the exact frame checked by ALT.
 * См. trace.h. Значения заимствуются из точного кадра, проверенного ALT. */
void dvm_migration_trace_alt(MigrationTrace *trace, const Alt *table, size_t count)
{
    for (size_t i = 0; !trace->failure && i < count; i++)
    {
        void *cell = (unsigned char *)table + offsetof(Alt, ac) + i * sizeof(Altc) + offsetof(Altc, c);
        overwrite(trace, cell, sizeof(void *));
        uintptr_t original;
        memcpy(&original, cell, sizeof(original));
        void *storage = grow(trace->slots, trace->count, &trace->capacity, sizeof(*trace->slots));
        if (!storage)
        {
            trace->failure = "cannot retain ALT guard provenance";
            return;
        }
        trace->slots = storage;
        trace->slots[trace->count++] = (MigrationSlot){cell, DVM_MIG_BORROWED, original};
    }
}


/* EN: Forget private cells before the frame's storage can be reused.
 * RU: Удалить ячейки до возможного повторного использования памяти кадра. */
void dvm_migration_trace_pop(MigrationTrace *trace, void *frame, size_t size)
{
    if (!trace->failure)
    {
        overwrite(trace, frame, size);
    }
}


/* EN/RU: See trace.h. / См. trace.h. */
void dvm_migration_trace_clear(MigrationTrace *trace)
{
    free(trace->slots);
    free(trace->bindings);
}


/* EN/RU: See trace.h. / См. trace.h. */
int dvm_migration_slot(const MigrationTrace *trace, const void *cell)
{
    for (size_t i = 0; i < trace->count; i++)
    {
        if (trace->slots[i].cell == cell)
        {
            uintptr_t value;
            memcpy(&value, cell, sizeof(value));
            return value == trace->slots[i].original ? trace->slots[i].kind : -1;
        }
    }
    return 0;
}


/* EN/RU: See trace.h. / См. trace.h. */
int dvm_migration_import(const MigrationTrace *trace, const Modlink *link, const Module **owner)
{
    for (size_t i = 0; i < trace->binding_count; i++)
    {
        if (trace->bindings[i].link == link)
        {
            *owner = trace->bindings[i].owner;
            return trace->bindings[i].ordinal;
        }
    }
    return -1;
}
