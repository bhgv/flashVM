/* Copyright (c) 2026 bhgv
 * EN: Allocate typed NC64 slots and construct checked instructions and call frames.
 * RU: Размещение типизированных ячеек NC64, команд и кадров вызовов. */
#include "internal.h"
#include <string.h>


/* EN: Construct one direct or immediate address with no source-language type.
 * RU: Задать прямой адрес или константу без типа Limbo. */
Value operand(int mode, int offset)
{
    return (Value){NULL, mode, offset, 0};
}


/* EN: Build a typed cell at a byte offset from a pointer held by base.
 * RU: Указать типизированную ячейку по смещению от указателя в base. */
Value indirect(Value base, unsigned offset, const Type *type)
{
    return (Value){type, base.mode == MP ? INDIRECT_MP : INDIRECT_FP, base.offset, (int)offset};
}


/* EN: Address one tuple field within a validated direct or indirect value.
 * RU: Адресовать поле кортежа внутри прямого или косвенного значения. */
Value field(Value value, unsigned index)
{
    unsigned offset = value.type->offsets[index];
    value.type = value.type->fields[index];
    if (value.mode == INDIRECT_FP || value.mode == INDIRECT_MP)
    {
        value.extra += (int)offset;
    }
    else
    {
        value.offset += (int)offset;
    }
    return value;
}


/* EN: Allocate a slot for type in the current frame and update its GC map.
 * RU: Выделить ячейку указанного типа в кадре и обновить карту GC. */
Value temporary(Compiler *c, const Type *type, Site site)
{
    unsigned offset;
    Function *fn = c->current;
    if (type && !type->size)
    {
        compiler_error(c, site, "type has no complete value layout");
    }
    if (!type || !fn || c->error[0])
    {
        return (Value){0};
    }
    offset = align_to(fn->extent, type->align);
    if (offset > FRAME_LIMIT || type->size > FRAME_LIMIT - offset)
    {
        compiler_error(c, site, "native frame exceeds %u bytes", FRAME_LIMIT);
        return (Value){0};
    }
    fn->extent = offset + type->size;
    map_type(fn->roots, type, offset);
    return (Value){type, FP, (int)offset, 0};
}


/* EN: Save a native instruction and its original source span, returning its PC.
 * RU: Сохранить команду и исходный диапазон, вернуть номер команды. */
int emit(Compiler *c, Site site, int op, Value src, Value mid, Value dst)
{
    unsigned pc = c->code_count;
    if (c->error[0])
    {
        return -1;
    }
    if (pc == INSTRUCTION_LIMIT)
    {
        compiler_error(c, site, "instruction count exceeds %u", INSTRUCTION_LIMIT);
        return -1;
    }
    if (mid.mode > ABSENT || (mid.mode == IMMEDIATE && (mid.offset < -32768 || mid.offset > 32767)))
    {
        compiler_error(c, site, "unencodable middle operand");
        return -1;
    }
    c->code[pc] = (Instruction){op, src, mid, dst, site, c->scope};
    c->code_count++;
    return (int)pc;
}


/* EN: Set the next-PC destination of a generated branch, ignoring a failed emission.
 * RU: Установить целевую команду перехода, если он был создан. */
void patch(Compiler *c, int branch, int target)
{
    if (branch >= 0)
    {
        c->code[branch].dst.offset = target;
    }
}


/* EN: Emit an unresolved unconditional branch. RU: Создать незаполненный переход. */
int jump(Compiler *c, Site site)
{
    return emit(c, site, JMP, operand(ABSENT, 0), operand(ABSENT, 0), operand(IMMEDIATE, -1));
}


/* EN: Write value into a compatible destination with a GC-aware move when needed.
 * RU: Записать значение в совместимый слот с учётом ссылок для GC. */
void move(Compiler *c, Site site, Value value, Value destination)
{
    int op = MOVW;
    unsigned index;
    if (!value.type || !destination.type || c->error[0])
    {
        return;
    }
    if (value.type != destination.type && !(destination.type->pointer && value.type->kind == T_NIL) &&
        !(destination.type->kind == T_REF && value.type->kind == T_REF &&
            value.type->element->parent == destination.type->element))
    {
        compiler_error(c, site, "incompatible assignment, argument or result type");
        return;
    }
    if (value.type->kind == T_VOID)
    {
        compiler_error(c, site, "void expression has no transportable value");
        return;
    }
    if (value.type->kind == T_VARIANT)
    {
        emit(c, site, MOVW, value, operand(ABSENT, 0), destination);
    }
    if (value.type->count || value.type->kind == T_VARIANT)
    {
        for (index = 0; index < value.type->count; index++)
        {
            move(c, site, field(value, index), field(destination, index));
        }
        return;
    }
    if (destination.type->pointer)
    {
        op = MOVP;
    }
    else if (value.type->kind == T_BIG)
    {
        op = MOVL;
    }
    else if (value.type->kind == T_REAL)
    {
        op = MOVF;
    }
    else if (value.type->kind == T_BYTE)
    {
        op = MOVB;
    }
    emit(c, site, op, value, operand(ABSENT, 0), destination);
}


/* EN: Resolve an array element to a typed indirect slot; caller keeps the array rooted.
 * RU: Получить косвенный адрес элемента; вызывающий удерживает ссылку на массив. */
Value array_index(Compiler *c, Site site, Value array, Value index)
{
    Value address;
    if (!array.type || !index.type)
    {
        return (Value){0};
    }
    if (array.type->kind != T_ARRAY || index.type->kind != T_INT)
    {
        compiler_error(c, site, "array indexing requires an array and an int");
        return (Value){0};
    }
    address = temporary(c, primitive(T_INT), site);
    emit(c, site, INDX, array, address, index);
    return indirect(address, 0, array.type->element);
}


/* EN: Evaluate arguments left-to-right, then bind and invoke a local or imported function.
 * The prepared native frame is allocated only after argument expressions have completed.
 * RU: Вычислить аргументы слева направо, затем подготовить кадр и вызвать функцию. */
Value call(Compiler *c, Site site, Function *function, Value module, Import *import, Site args, int spawn)
{
    const Prototype *proto = function ? &function->prototype : &import->prototype;
    Value values[FORMAL_LIMIT];
    Value frame;
    Value result = {0};
    const Value no = operand(ABSENT, 0);
    Site arg;
    unsigned count = 0;
    unsigned index;
    unsigned offsets[FORMAL_LIMIT];
    unsigned variadic_frame = 0;
    if (spawn && (proto->variadic || proto->result->kind != T_VOID))
    {
        compiler_error(c, site, "spawn requires a nonvariadic function without a result");
        return result;
    }
    memcpy(offsets, proto->offsets, sizeof(offsets));
    for (arg = child(args); arg.node.kind && !c->error[0]; arg = next(arg))
    {
        if (count == FORMAL_LIMIT || (!proto->variadic && count == proto->count))
        {
            compiler_error(c, arg, "too many function arguments");
            return result;
        }
        values[count++] = expression(c, arg);
    }
    if (c->error[0])
    {
        return result;
    }
    if (count < proto->count)
    {
        compiler_error(c, site, "wrong number of function arguments");
        return result;
    }
    if (proto->variadic)
    {
        variadic_frame = format_frame(c, site, import, values, count, offsets);
        if (!variadic_frame)
        {
            return result;
        }
    }
    frame = temporary(c, primitive(T_INT), site);
    if (proto->result->kind != T_VOID)
    {
        result = temporary(c, proto->result, site);
    }
    else
    {
        result.type = proto->result;
        result.mode = ABSENT;
    }
    if (function)
    {
        emit(c, site, FRAME, operand(IMMEDIATE, (int)function->descriptor), no, frame);
    }
    else if (variadic_frame)
    {
        emit(c, site, FRAME, operand(IMMEDIATE, (int)variadic_frame), no, frame);
    }
    else
    {
        emit(c, site, MFRAME, module, operand(IMMEDIATE, (int)import->index), frame);
    }
    if (proto->result->kind != T_VOID)
    {
        emit(c, site, LEA, result, no, indirect(frame, RETURN_SLOT, NULL));
    }
    for (index = 0; index < count; index++)
    {
        const Type *type = index < proto->count ? proto->formals[index] : values[index].type;
        move(c, site, values[index], indirect(frame, offsets[index], type));
    }
    if (function)
    {
        /* Resolve descriptor -> entry PC once all (possibly recursive) bodies are complete. */
        emit(c, site, spawn ? SPAWN : CALL, frame, no, operand(IMMEDIATE, (int)function->descriptor));
    }
    else
    {
        emit(c, site, spawn ? MSPAWN : MCALL, frame, operand(IMMEDIATE, (int)import->index), module);
    }
    return result;
}


/* EN: Intern a synthetic element/call layout and return its descriptor number.
 * RU: Найти или добавить раскладку элемента/вызова и вернуть номер дескриптора. */
unsigned add_descriptor(Compiler *c, Site site, const Descriptor *descriptor)
{
    unsigned index;
    for (index = 0; index < c->descriptor_count; index++)
    {
        const Descriptor *entry = &c->descriptors[index];
        if (entry->size == descriptor->size && !memcmp(entry->roots, descriptor->roots, sizeof(entry->roots)))
        {
            return c->function_count + 1 + index;
        }
    }
    if (c->descriptor_count == TYPE_LIMIT)
    {
        compiler_error(c, site, "too many array/format descriptors");
        return 0;
    }
    c->descriptors[c->descriptor_count++] = *descriptor;
    return c->function_count + 1 + index;
}


/* EN: Clear traced unnamed slots created since a statement boundary, using the frame's maps.
 * RU: Очистить ссылочные временные ячейки оператора с помощью карт кадра. */
void release_temporaries(Compiler *c, Site site, unsigned from)
{
    Function *fn = c->current;
    unsigned offset;
    const Type *pointer = primitive(T_NIL);
    for (offset = align_to(from, CELL); offset < fn->extent && !c->error[0]; offset += CELL)
    {
        unsigned cell = offset / CELL;
        unsigned char bit = (unsigned char)(0x80U >> (cell % 8));
        if ((fn->roots[cell / 8] & bit) && !(fn->named_roots[cell / 8] & bit))
        {
            move(c, site, nil_value(c, site), (Value){pointer, FP, (int)offset, 0});
        }
    }
}



/* EN: Release the references owned by value, preserving every scalar cell.
 * RU: Освободить ссылки, принадлежащие value, сохранив скалярные ячейки. */
void release_value(Compiler *c, Site site, Value value)
{
    unsigned index;
    if (value.type->pointer)
    {
        move(c, site, nil_value(c, site), value);
    }
    for (index = 0; index < value.type->count; index++)
    {
        release_value(c, site, field(value, index));
    }
}


/* EN: Initialize one typed frame value to the language's zero or nil default.
 * RU: Инициализировать типизированную ячейку нулём или nil по её типу. */
void initialize_value(Compiler *c, Site site, Value value)
{
    unsigned index;
    if (!value.type)
    {
        return;
    }
    if (value.type->kind == T_VARIANT)
    {
        compiler_error(c, site, "a concrete pick value needs an explicit constructor");
        return;
    }
    if (value.type->count)
    {
        for (index = 0; index < value.type->count; index++)
        {
            initialize_value(c, site, field(value, index));
        }
    }
    else if (value.type->pointer)
    {
        release_value(c, site, value);
    }
    else
    {
        move(c, site, convert(c, site, value.type, integer(c, site, 0)), value);
    }
}
