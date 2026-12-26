/* Copyright (c) 2026 bhgv
 * [GC:] EN: ActionScript TextLine atom methods over the common C query surface.
 * RU: Методы атомов ActionScript TextLine поверх общего интерфейса C.
 */
#include "activation.hpp"
#include "display_list.hpp"
#include "fte_line_display.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
enum AtomMethod
{
    AtomBounds,   /* Line-local Rectangle / Локальный Rectangle строки. */
    AtomCenter,   /* Baseline center / Центр по базовой линии. */
    AtomBegin,    /* Absolute UTF-16 begin / Абсолютное начало UTF-16. */
    AtomEnd,      /* Absolute UTF-16 end / Абсолютный конец UTF-16. */
    AtomAtChar,   /* Absolute character query / Поиск по абсолютному символу. */
    AtomAtPoint,  /* Stage pointer query / Поиск по точке сцены. */
    AtomBidi,     /* Resolved level / Определённый уровень. */
    AtomRotation, /* Resolved rotation / Определённый поворот. */
    AtomGraphic,  /* Inline graphic / Встроенная графика. */
    AtomWord,     /* Word boundary / Граница слова. */
    AtomMethods   /* Sentinel / Признак отсутствия. */
};
const char *const Names[] = {
    "getAtomBounds", "getAtomCenter", "getAtomTextBlockBeginIndex", "getAtomTextBlockEndIndex",
    "getAtomIndexAtCharIndex", "getAtomIndexAtPoint", "getAtomBidiLevel",
    "getAtomTextRotation", "getAtomGraphic", "getAtomWordBoundaryOnLeft"
};


/* EN: Identify one concrete method, without reading any guest properties.
 * RU: Определить конкретный метод без чтения гостевых свойств. */
AtomMethod method_id(const FVM_Value &name)
{
    for (size_t i = 0; i < AtomMethods; ++i)
    {
        if (core_name(name, Names[i]))
        {
            return static_cast<AtomMethod>(i);
        }
    }
    return AtomMethods;
}


/* [GC:] EN: Map native status into appropriate catchable failures.
 * RU: Преобразовать нативный статус в соответствующую перехватываемую ошибку. */
FVM_Result query_status(FVM_Context *context, FVM_Result status)
{
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeRangeError, "TextLine atom index out of range", 2006);
    }
    if (status == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeError, "Static TextLine has no atom data", 0);
    }
    return status;
}
}


/* EN/RU: Contract in fte_line_display.hpp. / Контракт в fte_line_display.hpp. */
size_t fte_atom_arity(FVM_Object *clip, const FVM_Value &name)
{
    const AtomMethod id = method_id(name);
    return clip && display_role(clip) == NativeTextLine && id != AtomMethods ?
        (id == AtomAtPoint ? 2 : 1) : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: Contract in display_list.hpp. / Контракт в display_list.hpp. */
FVM_Result DisplayOperation::fte_atom_method(FVM_Object &clip, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    const AtomMethod id = method_id(name);
    const size_t arity = fte_atom_arity(&clip, name);
    if (count != arity)
    {
        return raise_error(context, NativeArgumentError, "Wrong TextLine atom argument count",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result status = frame_.coerce_operand(values[i],
            id == AtomAtPoint ? NumberType : IntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (id == AtomAtChar || id == AtomAtPoint)
    {
        long found = -1;
        const FVM_Result status = id == AtomAtChar ?
            fvm_fte_line_atom_at_char(context, &clip, static_cast<long>(values[0].number), &found) :
            fvm_fte_line_atom_at_point(context, &clip, values[0].number, values[1].number, &found);
        if (status == FVM_OK)
        {
            out = number(static_cast<double>(found));
        }
        return query_status(context, status);
    }
    FVM_FTEAtom atom;
    const FVM_Result status = fvm_fte_line_atom(context, &clip,
        static_cast<size_t>(static_cast<long>(values[0].number)), &atom);
    if (status != FVM_OK)
    {
        return query_status(context, status);
    }
    switch (id)
    {
    case AtomBounds:
        {
            FVM_Value args[] = {number(atom.x), number(atom.y), number(atom.width), number(atom.height)};
            FVM_Object *rectangle = 0;
            const FVM_Result made = fvm_construct(context, "flash.geom.Rectangle", 4, args, &rectangle);
            if (made == FVM_OK)
            {
                out = object(rectangle);
            }
            return made;
        }
    case AtomCenter:
        out = number(atom.x + atom.width / 2);
        break;
    case AtomBegin:
        out = number(static_cast<double>(atom.begin));
        break;
    case AtomEnd:
        out = number(static_cast<double>(atom.end));
        break;
    case AtomBidi:
        // EN: The original composer rejects every nonzero level.
        // RU: Исходный компоновщик отклоняет любой ненулевой уровень.
        out = number(0);
        break;
    case AtomRotation:
        return fvm_value_string(&out, "rotate0");
    case AtomGraphic:
        // EN: The admitted leaf contains no GraphicElement.
        // RU: Допущенный лист не содержит GraphicElement.
        out = object(0);
        break;
    case AtomWord:
        fvm_value_boolean(&out, atom.word_boundary);
        break;
    default:
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}
}
