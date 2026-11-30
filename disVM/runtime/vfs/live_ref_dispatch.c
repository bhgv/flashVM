/* Copyright (c) 2026 bhgv
 * EN: Resolve indirect Imove, comparison and arithmetic operands through a scoped lease.
 * RU: Разрешать косвенные операнды копирования, сравнения и арифметики через аренду.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "kernel.h"
#include "live_ref_dispatch.h"
#include "managed_value.h"
#include "shared_access.h"
#include "disvm/native_process.h"
#include <string.h>

typedef struct FieldOperand
{
    DVM_LiveRef *reference; /* Owned native pin through the instruction. */
    uintptr_t offset; /* Byte offset from the shell's compiled payload. */
    unsigned slot; /* Validated owner's field ordinal. */
    uint32_t index; /* Array element or STYX_CHANNEL_FIELD_DIRECT. */
    uint64_t scalar; /* Aligned scratch for a byte, word, long or real. */
    DVM_StyxValueFrame managed; /* Rooted staging for a managed operand. */
} FieldOperand;


/* EN: Find a shell only at the base of a decoded indirect operand. The decoded
 * address is borrowed; neither it nor the payload of the local shell is read.
 * RU: Найти оболочку только по базе косвенного операнда. Его адрес заимствован,
 * содержимое операнда и локальной оболочки не читается. */
static FieldOperand operand(int mode, const void *address, uintptr_t offset)
{
    FieldOperand result = {.index = STYX_CHANNEL_FIELD_DIRECT};
    if ((mode & AIND) && (uintptr_t)address >= offset)
    {
        result.reference = dvm_live_ref_acquire((const void *)((uintptr_t)address - offset));
        result.offset = offset;
        if (!result.reference)
        {
            result.reference = dvm_live_array_acquire(address, &result.index, &result.offset);
        }
    }
    return result;
}


/* EN: Describe scalar operands as source, middle, destination. A dash leaves
 * the original register untouched. Only the final position can be a write.
 * RU: Описать скалярные операнды как источник, середину и назначение. Дефис
 * сохраняет исходный регистр. Запись возможна только в последний операнд. */
static const char *scalar_operands(int opcode)
{
    switch (opcode)
    {
    case IMOVP: return "p-p";
    case ILENC: return "s-i";
    case ILENA: return "a-i";
    case ILENL: return "l-i";
    case IHEADB: return "l-y";
    case IHEADW: return "l-i";
    case IHEADL: return "l-b";
    case IHEADF: return "l-f";
    case IHEADP: case IHEADM: case IHEADMP: case ITAIL: return "l--";
    case IBEQC: case IBNEC: case IBLTC: case IBLEC: case IBGTC: case IBGEC: return "ss-";
    case IMOVB: return "y-y";
    case IMOVW: return "i-i";
    case IMOVL: return "b-b";
    case IMOVF: case INEGF: return "f-f";
    case ICVTBW: return "y-i";
    case ICVTWB: return "i-y";
    case ICVTFW: return "f-i";
    case ICVTWF: return "i-f";
    case ICVTLW: return "b-i";
    case ICVTWL: return "i-b";
    case ICVTLF: return "b-f";
    case ICVTFL: return "f-b";
    case IBEQB: case IBNEB: case IBLTB: case IBLEB: case IBGTB: case IBGEB: return "yy-";
    case IBEQW: case IBNEW: return "ww-";
    case IBLTW: case IBLEW: case IBGTW: case IBGEW: return "ii-";
    case IBEQL: case IBNEL: case IBLTL: case IBLEL: case IBGTL: case IBGEL: return "bb-";
    case IBEQF: case IBNEF: case IBLTF: case IBLEF: case IBGTF: case IBGEF: return "ff-";
    case IADDB: case ISUBB: case IMULB: case IDIVB: case IMODB: case IANDB: case IORB: case IXORB: return "yyy";
    case IADDW: case ISUBW: case IMULW: case IDIVW: case IMODW: case IANDW: case IORW: case IXORW: return "iii";
    case IADDL: case ISUBL: case IMULL: case IDIVL: case IMODL: case IANDL: case IORL: case IXORL: return "bbb";
    case IADDF: case ISUBF: case IMULF: case IDIVF: return "fff";
    case ISHLB: case ISHRB: return "iyy";
    case ISHLW: case ISHRW: case ILSRW: return "iii";
    case ISHLL: case ISHRL: case ILSRL: return "ibb";
    default: return NULL;
    }
}


/* EN: Match an exact byte offset and scalar type to a declared field ordinal.
 * RU: Сопоставить точное байтовое смещение и тип с номером объявленного поля. */
static int field_slot(FieldOperand *field, char kind)
{
    if (!field->reference)
    {
        return 1;
    }
    const DVM_LiveFieldLayout *layout = dvm_live_ref_layout(field->reference);
    for (size_t slot = 0; slot < layout->frame.count; slot++)
    {
        int pointer = layout->shape[slot][0] != 0;
        if (layout->frame.offset[slot] == field->offset && (layout->kind[slot] == kind ||
            (kind == 'p' && pointer) || (kind == 'w' && (pointer || layout->kind[slot] == 'i'))))
        {
            field->slot = slot;
            return 1;
        }
    }
    return 0;
}


/* EN: Borrow the managed frame shape for the admitted field.
 * RU: Заимствовать форму кадра допущенного управляемого поля. */
static const char *managed_shape(const FieldOperand *operand)
{
    return dvm_live_ref_layout(operand->reference)->shape[operand->slot];
}


/* [GC:] EN: Read an admitted operand into private scalar or rooted managed storage.
 * RU: Прочитать допущенный операнд в частный скаляр либо управляемый кадр под корнем. */
static int read_field(FieldOperand *operand, int array_alias)
{
    if (*managed_shape(operand))
    {
        if (array_alias && managed_shape(operand)[1] == 'a')
        {
            return dvm_live_ref_array(operand->reference, operand->slot, operand->index, &operand->managed);
        }
        return dvm_live_ref_managed(operand->reference, operand->slot, operand->index, 0, &operand->managed);
    }
    return dvm_live_ref_access(operand->reference, operand->slot, operand->index, 0,
        &operand->scalar, NULL) == DVM_LIVE_FIELD_OK;
}


/* EN: Compare the full addressed leaf, including its index for array views.
 * RU: Сверить весь адрес поля, включая индекс для массива. */
static int same_field(const FieldOperand *left, const FieldOperand *right)
{
    return left->reference == right->reference && left->slot == right->slot && left->index == right->index;
}


/* [GC:] EN: Move a typed managed value with an independent root through I/O.
 * RU: Перенести управляемое значение с точным типом и независимым корнем при I/O. */
static int move_live_value(FieldOperand *source, FieldOperand *destination, const void *from, void *to)
{
    if (destination->reference)
    {
        if (same_field(source, destination))
        {
            return 1;
        }
        const char *shape = managed_shape(destination);
        int valid = source->reference ? !strcmp(managed_shape(source), shape) :
            dvm_live_managed_snapshot(shape, from, &source->managed);
        return valid && dvm_live_ref_managed(destination->reference, destination->slot, destination->index, 1,
            &source->managed);
    }
    return dvm_styx_value_frame_move(&source->managed, to, sizeof(void *));
}


/* EN: Adapt a borrowed C opcode handler to the VM's exception boundary.
 * RU: Адаптировать заимствованный обработчик опкода к границе исключений VM. */
typedef struct FieldOpcode
{
    void (*handler)(void); /* Borrowed authoritative C opcode handler. */
} FieldOpcode;


/* EN: Run the saved handler once. An exception is caught by the caller.
 * RU: Запустить сохранённый обработчик один раз. Исключение перехватит вызывающий. */
static int run_opcode(void *opaque)
{
    FieldOpcode *opcode = opaque;
    opcode->handler();
    return 1;
}


/* EN/RU: See live_ref_dispatch.h. / См. live_ref_dispatch.h. */
int dvm_live_ref_instruction(const Inst *pc, void (*handler)(void))
{
    Inst instruction;
    memcpy(&instruction, pc, sizeof(instruction));
    FieldOperand source = operand(USRC(instruction.add), DVM_R.s, instruction.s.i.s);
    FieldOperand destination = operand(UDST(instruction.add), DVM_R.d, instruction.d.i.s);
    if (!source.reference && !destination.reference)
    {
        return 0;
    }

    const char *kinds = scalar_operands(instruction.op);
    const char *problem = NULL;
    int executed = 0;
    int caught = 0;
    void *s = DVM_R.s, *m = DVM_R.m, *d = DVM_R.d;
    int array_alias = (instruction.op == IMOVP || instruction.op == ILENA ||
        instruction.op == IBEQW || instruction.op == IBNEW) && !destination.reference;
    int same = destination.reference && same_field(&source, &destination);
    int read_destination = destination.reference && m == d && kinds && kinds[1] != '-';
    if (!kinds || !field_slot(&source, kinds[0]) || !field_slot(&destination, kinds[2]) ||
        (read_destination && !field_slot(&destination, kinds[1])))
    {
        problem = "unsupported operation on a live ADT field";
    }
    else if ((source.reference && !read_field(&source, array_alias)) ||
        (read_destination && !same && !read_field(&destination, 0)))
    {
        problem = "live ADT field read failed";
    }
    else if (instruction.op == IMOVP)
    {
        executed = move_live_value(&source, &destination, s, d);
        if (!executed)
        {
            problem = "live ADT managed field move failed";
        }
    }
    else
    {
        if (same)
        {
            destination.scalar = source.scalar;
        }
        uint64_t previous = destination.scalar;
        if (source.reference)
        {
            DVM_R.s = *managed_shape(&source) ? (void *)source.managed.words : &source.scalar;
        }
        if (destination.reference)
        {
            DVM_R.d = &destination.scalar;
            if (m == d)
            {
                DVM_R.m = DVM_R.d;
            }
        }
        FieldOpcode opcode = {handler};
        executed = kprotect(run_opcode, &opcode);
        caught = !executed;
        DVM_R.s = s;
        DVM_R.m = m;
        DVM_R.d = d;
        if (executed && destination.reference && dvm_native_execution()->arithmetic_retry_opcode != -1)
        {
            DVM_LiveFieldResult result = dvm_live_ref_access(destination.reference, destination.slot,
                destination.index, 1, &destination.scalar, read_destination || same ? &previous : NULL);
            if (result != DVM_LIVE_FIELD_OK &&
                (result != DVM_LIVE_FIELD_CONFLICT || !dvm_runtime_scalar_retry(instruction.op)))
            {
                problem = "live ADT field write failed";
            }
        }
    }

    dvm_styx_value_frame_clear(&destination.managed);
    dvm_styx_value_frame_clear(&source.managed);
    dvm_live_ref_release(destination.reference);
    dvm_live_ref_release(source.reference);
    if (caught)
    {
        krethrow();
    }
    if (problem)
    {
        error((char *)problem);
    }
    return executed;
}
