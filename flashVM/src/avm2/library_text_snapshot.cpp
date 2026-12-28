/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot authored glyph text without rerunning timeline code or retaining children.
 * RU: Скопировать авторский текст без выполнения таймлайна и удержания его потомков.
 */
#include "library_scene_values.hpp"
#include "../core/execution_work_scope.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "text_snapshot_metrics.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_order.hpp"
#include "../standard/movieclip_scene.hpp"
#include "flashvm/stage.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
typedef fvm_detail::vector<unsigned short> Units; /* UTF-16 in script order. */
const size_t SnapshotLimit = 1024UL * 1024UL; /* Bound temporary text and selection buffers. */


/* EN: Accumulate static text in painter order, bounded by the work budget and scene depth.
 * RU: Собрать статический текст в порядке отрисовки, учитывая бюджет и глубину сцены. */
FVM_Result capture(FVM_Object &clip, FVM_Object &fragments, FVM_ExecutionWorkScope &work,
                   unsigned depth, Units &text, size_t &count)
{
    const FVM_Result charged = work.step();
    if (charged != FVM_OK || depth > 128)
    {
        return charged != FVM_OK ? charged : FVM_UNSUPPORTED;
    }
    const GlobalNative role = display_role(&clip);
    if (role == NativeStaticText)
    {
        FVM_Value string;
        FVM_Value property;
        fvm_value_string(&property, "text");
        const FVM_Result result = read_scene_value(object(&clip), role, property, string);
        if (result != FVM_OK)
        {
            return result;
        }
        size_t length = 0;
        const FVM_Result measured = fvm_value_get_utf16(&string, 0, 0, &length);
        if (measured != FVM_OK || !length)
        {
            return measured;
        }
        if (text.size() >= SnapshotLimit || length >= SnapshotLimit - text.size())
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (text.size())
        {
            text.push_back(10);
        }
        const size_t start = text.size();
        text.resize(start + length);
        const FVM_Result copied = fvm_value_get_utf16(&string, text.begin() + start, length, &length);
        if (copied != FVM_OK)
        {
            return copied;
        }
        const FVM_Result captured = capture_text_metrics(clip, fragments, count);
        if (captured != FVM_OK)
        {
            return captured;
        }
        for (size_t i = start; i < text.size(); ++i)
        {
            if (text[i] != 10)
            {
                ++count;
            }
        }
        return FVM_OK;
    }
    if (!display_matches(&clip, DisplayContainerType))
    {
        return FVM_OK;
    }
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(&clip, &children);
    fvm_scene_order::Order order;
    if (result == FVM_OK)
    {
        result = fvm_scene_order::read(*children, order, work);
    }
    for (size_t i = 0; result == FVM_OK && i < order.size(); ++i)
    {
        FVM_Object *child = load_object(children, order[i]);
        if (child)
        {
            result = capture(*child, fragments, work, depth + 1, text, count);
        }
    }
    return result;
}


/* EN: Read a counted String into owned UTF-16 units.
 * RU: Скопировать строку заданной длины в буфер UTF-16. */
FVM_Result units(const FVM_Value &text, Units &out)
{
    size_t size = 0;
    FVM_Result result = fvm_value_get_utf16(&text, 0, 0, &size);
    if (result != FVM_OK || !size)
    {
        return result;
    }
    if (size > SnapshotLimit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    out.resize(size);
    return fvm_value_get_utf16(&text, out.begin(), size, &size);
}


/* EN: Clamp one signed index into the snapshot's half-open range.
 * RU: Ограничить знаковый индекс полуоткрытым диапазоном снимка. */
FVM_Result index(FVM_Context *context, FVM_Value value, size_t limit, size_t &out)
{
    const FVM_Result result = coerce(context, value, IntType);
    if (result == FVM_OK)
    {
        out = value.number <= 0 ? 0 : value.number >= limit ? limit : static_cast<size_t>(value.number);
    }
    return result;
}


/* EN: Fold length-preserving ASCII, Latin-1, Greek and Cyrillic pairs.
 * RU: Свести регистр пар ASCII, Latin-1, греческих и кириллических букв без изменения длины. */
unsigned short folded(unsigned short ch, bool exact)
{
    if (!exact && ((ch >= 'A' && ch <= 'Z') || (ch >= 0xc0 && ch <= 0xde && ch != 0xd7) ||
        (ch >= 0x391 && ch <= 0x3ab && ch != 0x3a2) || (ch >= 0x410 && ch <= 0x42f)))
    {
        return ch + 0x20;
    }
    return !exact && ch == 0x401 ? 0x451 : ch;
}


/* EN: Find a UTF-16 substring without letting a large pattern evade the instruction budget.
 * RU: Найти подстроку UTF-16 с учётом бюджета даже для длинного шаблона. */
FVM_Result find_text(FVM_ExecutionWorkScope &work, const Units &source, const Units &pattern, size_t begin,
                    bool exact, FVM_Value &out)
{
    out = number(-1);
    if (!pattern.size() || pattern.size() > source.size() || begin > source.size() - pattern.size())
    {
        return FVM_OK;
    }
    for (size_t i = begin; i <= source.size() - pattern.size(); ++i)
    {
        size_t j = 0;
        while (j < pattern.size())
        {
            const FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }
            if (folded(source[i + j], exact) != folded(pattern[j], exact))
            {
                break;
            }
            ++j;
        }
        if (j == pattern.size())
        {
            out = number(static_cast<double>(i));
            break;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See library_scene_values.hpp. / См. library_scene_values.hpp. */
FVM_Result text_snapshot(FVM_Object &clip, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    Units text;
    size_t count = 0;
    FVM_Result result = new_library_value(clip.owner, NativeTextSnapshot, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object &snapshot = *out.object;
    FVM_ObjectRootScope root(clip.owner, &snapshot);
    FVM_Object *fragments = 0;
    result = fvm_object_create(clip.owner, &fragments);
    if (result == FVM_OK)
    {
        snapshot.indexed[LibraryFifth] = object(fragments);
        result = capture(clip, *fragments, work, 0, text, count);
    }
    if (result == FVM_OK)
    {
        result = fvm_value_string_utf16(clip.owner, text.size() ? text.begin() : 0, text.size(),
                                       &snapshot.indexed[LibraryFirst]);
    }
    if (result == FVM_OK)
    {
        result = new_byte_array(clip.owner, 3, snapshot.indexed[LibrarySecond]);
    }
    if (result == FVM_OK)
    {
        ByteArray *bits = local_byte_array(clip.owner, load_slot(&snapshot, LibrarySecond));
        bits->data.resize(count);
        if (count)
        {
            std::memset(bits->data.begin(), 0, count);
        }
        snapshot.indexed[LibraryThird] = number(count);
        snapshot.indexed[LibraryFourth] = number(0xffff00);
    }
    return result;
}


/* EN/RU: See library_scene_values.hpp. / См. library_scene_values.hpp. */
size_t scene_value_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeVideo)
    {
        if (core_name(name, "clear"))
        {
            return 0;
        }
        return core_name(name, "attachCamera") || core_name(name, "attachNetStream") ? 1 : FVM_AVM2_NO_METHOD;
    }
    if (id != NativeTextSnapshot)
    {
        return FVM_AVM2_NO_METHOD;
    }
    if (core_name(name, "getSelectedText") || core_name(name, "setSelectColor"))
    {
        return 1;
    }
    if (core_name(name, "getSelected") || core_name(name, "getTextRunInfo") || core_name(name, "hitTestTextNearPos"))
    {
        return 2;
    }
    return core_name(name, "getText") || core_name(name, "findText") || core_name(name, "setSelected") ?
        3 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See library_scene_values.hpp. / См. library_scene_values.hpp. */
FVM_Result call_text_snapshot(FVM_Object &snapshot, const FVM_Value &name, size_t count, const FVM_Value *args,
                             FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Context *context = snapshot.owner;
    if (core_name(name, "getTextRunInfo") || core_name(name, "hitTestTextNearPos"))
    {
        return query_text_metrics(snapshot, name, count, args, work, out);
    }
    ByteArray &bits = *local_byte_array(context, load_slot(&snapshot, LibrarySecond));
    const size_t size = bits.data.size();
    size_t first = 0, last = size;
    const bool selected_text = core_name(name, "getSelectedText");
    const bool selection = core_name(name, "setSelected");
    const bool search = core_name(name, "findText");
    if (core_name(name, "setSelectColor") && count <= 1)
    {
        FVM_Value color = count ? args[0] : number(0xffff00);
        const FVM_Result result = coerce(context, color, UIntType);
        if (result == FVM_OK)
        {
            snapshot.indexed[LibraryFourth] = color;
            fvm_value_undefined(&out);
            return fvm_stage_request_update(context);
        }
        return result;
    }
    if (scene_value_arity(NativeTextSnapshot, name) == FVM_AVM2_NO_METHOD ||
        (selected_text ? count > 1 : count < 2 || count > 3) || ((selection || search) && count != 3))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Result result = selected_text ? FVM_OK : index(context, args[0], size, first);
    if (!selected_text && !search && result == FVM_OK)
    {
        result = index(context, args[1], size, last);
        if (last <= first)
        {
            last = first < size ? first + 1 : size;
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (selection || core_name(name, "getSelected"))
    {
        FVM_Value flag = count > 2 ? args[2] : number(0);
        result = coerce(context, flag, BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (selection)
        {
            fvm_value_undefined(&out);
            result = apply_snapshot_selection(snapshot, first, last, flag.boolean != 0, work);
            return result == FVM_OK ? fvm_stage_request_update(context) : result;
        }
        bool any = false;
        for (size_t i = first; i < last && !any; ++i)
        {
            any = bits.data[i] != 0;
        }
        fvm_value_boolean(&out, any);
        return FVM_OK;
    }
    Units source, output;
    result = units(load_slot(&snapshot, LibraryFirst), source);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value flag = selected_text && count ? args[0] : count > 2 ? args[2] : number(0);
    result = coerce(context, flag, BooleanType);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t at = 0;
    for (size_t i = 0; i < source.size(); ++i)
    {
        const unsigned short unit = source[i];
        if (unit == 10)
        {
            if (!search && flag.boolean && at > first && at < last &&
                (!selected_text || (bits.data[at - 1] && bits.data[at])))
            {
                output.push_back(10);
            }
            continue;
        }
        if (search || (at >= first && at < last && (!selected_text || bits.data[at])))
        {
            output.push_back(unit);
        }
        ++at;
    }
    if (search)
    {
        FVM_Value text = args[1];
        result = coerce(context, text, StringType);
        Units pattern;
        if (result == FVM_OK && text.type == FVM_VALUE_STRING)
        {
            result = units(text, pattern);
        }
        return result == FVM_OK ? find_text(work, output, pattern, first, flag.boolean != 0, out) : result;
    }
    return fvm_value_string_utf16(context, output.size() ? output.begin() : 0, output.size(), &out);
}
}
