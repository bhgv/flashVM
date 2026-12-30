/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed immutable atom rows and common native scene queries.
 * RU: Управляемые неизменяемые записи атомов и общие нативные запросы сцены.
 */
#include "fte_line_display.hpp"
#include "vector_value.hpp"
#include "core_members.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/scene3d.h"
#include <limits>
#include <new>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;
enum AtomField
{
    AtomBegin,    /* Inclusive UTF-16 index / Включительный индекс UTF-16. */
    AtomEnd,      /* Exclusive UTF-16 index / Исключительный индекс UTF-16. */
    AtomX,        /* Logical left edge / Логический левый край. */
    AtomY,        /* Baseline-local top / Верх относительно базовой линии. */
    AtomWidth,    /* Pen advance / Продвижение пера. */
    AtomHeight,   /* Logical line height / Логическая высота строки. */
    AtomWord,     /* Word boundary on left / Граница слова слева. */
    AtomLevel,    /* Resolved bidi level / Уровень bidi. */
    AtomFields   /* Values per row / Значений на запись. */
};
const size_t MaxAtoms = 4096; /* Bounded leaf scalar count / Ограниченный размер листа. */


/* [GC:] EN: Borrow only the same-owner private immutable number vector.
 * RU: Заимствовать лишь закрытый неизменяемый числовой вектор того же владельца. */
FVM_Result rows(FVM_Context *context, FVM_Object *line, const VectorValue *&out)
{
    if (!context || !line || line->owner != context || !line_record(line))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (core_name(line_load(line, LineValidity), "static"))
    {
        return FVM_UNSUPPORTED;
    }
    const VectorValue *vector = vector_value(context, line_load(line, LineAtoms));
    if (!vector || vector->type != VectorNumberType || !vector->fixed ||
        vector->elements.size() % AtomFields || vector->elements.size() / AtomFields > MaxAtoms)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = vector;
    return FVM_OK;
}


/* EN: Copy one initialized row after validation; no managed edges escape.
 * RU: Скопировать готовую проверенную запись; управляемые ссылки не выходят. */
void read_atom(const VectorValue &vector, size_t i, FVM_FTEAtom &atom)
{
    const FVM_Value *row = vector.elements.begin() + i * AtomFields;
    atom.begin = static_cast<size_t>(row[AtomBegin].number);
    atom.end = static_cast<size_t>(row[AtomEnd].number);
    atom.x = row[AtomX].number;
    atom.y = row[AtomY].number;
    atom.width = row[AtomWidth].number;
    atom.height = row[AtomHeight].number;
    atom.word_boundary = row[AtomWord].number != 0;
    atom.bidi_level = static_cast<unsigned int>(row[AtomLevel].number);
}


/* EN: Reject nonfinite Stage coordinates without projecting them.
 * RU: Отклонить неконечные координаты сцены без проекции. */
bool finite_value(double value)
{
    const double limit = std::numeric_limits<double>::max();
    return value >= -limit && value <= limit;
}
}

namespace fvm_avm2
{
/* [GC:] EN/RU: Contract in fte_line_display.hpp. / Контракт в fte_line_display.hpp. */
FVM_Result make_fte_atom_vector(FVM_Context *context, const FVM_FTEAtomTable *atoms, FVM_Value &out)
{
    const size_t count = fvm_fte_atom_table_count(atoms);
    if (!atoms || count > MaxAtoms)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    FVM_Value created;
    FVM_Result status = new_vector(context, VectorNumberType, count * AtomFields, true, created);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, created.object);
    VectorValue *vector = vector_value(context, created);
    if (!vector)
    {
        return FVM_ERROR;
    }
    for (size_t i = 0; i < count; ++i)
    {
        status = work.step();
        FVM_FTEAtom atom;
        if (status == FVM_OK)
        {
            status = fvm_fte_atom_table_get(atoms, i, &atom);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        const size_t first = i * AtomFields;
        vector->elements.set_number(first + AtomBegin, static_cast<double>(atom.begin));
        vector->elements.set_number(first + AtomEnd, static_cast<double>(atom.end));
        vector->elements.set_number(first + AtomX, atom.x);
        vector->elements.set_number(first + AtomY, atom.y);
        vector->elements.set_number(first + AtomWidth, atom.width);
        vector->elements.set_number(first + AtomHeight, atom.height);
        vector->elements.set_number(first + AtomWord, atom.word_boundary);
        vector->elements.set_number(first + AtomLevel, atom.bidi_level);
    }
    out = created;
    return FVM_OK;
}
}


/* [GC:] EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_line_atom_count(FVM_Context *context, FVM_Object *line, size_t *out)
try
{
    const VectorValue *vector = 0;
    const FVM_Result status = out ? rows(context, line, vector) : FVM_INVALID_ARGUMENT;
    if (status == FVM_OK)
    {
        *out = vector->elements.size() / AtomFields;
    }
    return status;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
catch (...)
{
    return FVM_ERROR;
}


/* [GC:] EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_line_atom(FVM_Context *context, FVM_Object *line, size_t index, FVM_FTEAtom *out)
try
{
    const VectorValue *vector = 0;
    const FVM_Result status = out ? rows(context, line, vector) : FVM_INVALID_ARGUMENT;
    if (status != FVM_OK)
    {
        return status;
    }
    if (index >= vector->elements.size() / AtomFields)
    {
        return FVM_INVALID_ARGUMENT;
    }
    read_atom(*vector, index, *out);
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
catch (...)
{
    return FVM_ERROR;
}


/* [GC:] EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_line_atom_at_char(FVM_Context *context, FVM_Object *line, long index, long *out)
try
{
    const VectorValue *vector = 0;
    FVM_Result status = out ? rows(context, line, vector) : FVM_INVALID_ARGUMENT;
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ExecutionWorkScope work(context);
    long found = -1;
    if (index >= 0)
    {
        for (size_t i = 0; i < vector->elements.size() / AtomFields; ++i)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_FTEAtom atom;
            read_atom(*vector, i, atom);
            if (static_cast<size_t>(index) >= atom.begin && static_cast<size_t>(index) < atom.end)
            {
                found = static_cast<long>(i);
                break;
            }
        }
    }
    *out = found;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
catch (...)
{
    return FVM_ERROR;
}


/* [GC:] EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_line_atom_at_point(FVM_Context *context, FVM_Object *line,
    double stage_x, double stage_y, long *out)
try
{
    const VectorValue *vector = 0;
    FVM_Result status = out ? rows(context, line, vector) : FVM_INVALID_ARGUMENT;
    if (status != FVM_OK)
    {
        return status;
    }
    double x = 0, y = 0;
    if (!finite_value(stage_x) || !finite_value(stage_y))
    {
        *out = -1;
        return FVM_OK;
    }
    FVM_ExecutionWorkScope work(context);
    status = fvm_scene3d_clip_stage_to_local(context, line, stage_x, stage_y, &x, &y);
    if (status == FVM_NOT_FOUND)
    {
        *out = -1;
        return FVM_OK;
    }
    if (status != FVM_OK)
    {
        return status;
    }
    long found = -1;
    for (size_t i = 0; i < vector->elements.size() / AtomFields; ++i)
    {
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_FTEAtom atom;
        read_atom(*vector, i, atom);
        if (x >= atom.x && x < atom.x + atom.width && y >= atom.y && y < atom.y + atom.height)
        {
            found = static_cast<long>(i);
            break;
        }
    }
    *out = found;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
catch (...)
{
    return FVM_ERROR;
}
