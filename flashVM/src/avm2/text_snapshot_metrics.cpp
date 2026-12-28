/* Copyright (c) 2026 bhgv
 * [GC:] EN: Query the retained geometry of authored SWF text in snapshot coordinates.
 * RU: Запросить сохранённую геометрию авторского текста SWF в координатах снимка.
 */
#include "text_snapshot_metrics.hpp"
#include "byte_array.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../gc/common/weak_object.hpp"
#include <new>
#include <cstring>
#include "../standard/movieclip_state.hpp"
#include "../standard/static_text_metrics.h"
#include "../standard/array_generic.hpp"
#include "../standard/base_state.hpp"
#include <limits>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const char SelectedText[] = "__avm2_selected_static_text"; /* Private fragment on a live static display. */

enum FragmentSlot
{
    FragmentGlyphs, /* Borrowed immutable glyph metrics table, kept alive by the snapshot. */
    FragmentXX,     /* Affine basis's horizontal x component. */
    FragmentYX,     /* Affine basis's horizontal y component. */
    FragmentXY,     /* Affine basis's vertical x component. */
    FragmentYY,     /* Affine basis's vertical y component. */
    FragmentX,      /* Affine translation in x. */
    FragmentY,      /* Affine translation in y. */
    FragmentFirst,  /* First character's absolute index in the snapshot. */
    FragmentOwner   /* Managed snapshot that owns the selected bits and current paint. */
};

struct Point
{
    double x; /* Horizontal position in pixels. */
    double y; /* Vertical position in pixels. */
};


/* [GC:] EN: Stage changes to existing fragments before updating live selection.
 * RU: Подготовить изменения фрагментов до применения выделения. */
struct SelectionUpdate
{
    FVM_Object *data;     /* Live static instance holding the paint record. */
    FVM_Object *fragment; /* Existing snapshot record covering that instance. */
};


/* EN: Map a local point without clamping the authored coordinates.
 * RU: Преобразовать локальную точку без ограничения авторских координат. */
Point apply(const FVM_Affine &m, double x, double y)
{
    const Point p = {m.xx * x + m.xy * y + m.x0, m.yx * x + m.yy * y + m.y0};
    return p;
}


/* EN: Read an immutable numeric field initialized by the importer or snapshot capture.
 * RU: Прочитать числовое поле, заданное импортом или созданием снимка. */
double scalar(FVM_Object &record, unsigned long slot)
{
    return load_slot(&record, slot).number;
}


/* EN: Load the captured affine layout from consecutive indexed fields.
 * RU: Прочитать сохранённую аффинную матрицу из последовательных полей. */
FVM_Affine matrix(FVM_Object &record, unsigned long base)
{
    const FVM_Affine m = {scalar(record, base), scalar(record, base + 1), scalar(record, base + 2),
        scalar(record, base + 3), scalar(record, base + 4), scalar(record, base + 5)};
    return m;
}


/* [GC:] EN: Release a fragment's owner-thread weak link to its visible instance.
 * RU: Освободить слабую ссылку фрагмента на отображаемый экземпляр. */
void release_static_text(void *edge)
{
    delete static_cast<FVM_WeakObjectRef *>(edge);
}


/* EN: Transform the ordered four corners used by TextSnapshot.
 * RU: Преобразовать четыре угла в порядке TextSnapshot. */
bool corners(FVM_Object &glyph, const FVM_Affine &m, Point (&quad)[4])
{
    const FVM_Value top = load_slot(&glyph, FVM_STATIC_TEXT_GLYPH_TOP);
    if (top.type != FVM_VALUE_NUMBER)
    {
        return false;
    }
    const double x = scalar(glyph, FVM_STATIC_TEXT_GLYPH_X);
    const double y = scalar(glyph, FVM_STATIC_TEXT_GLYPH_Y);
    const double end = x + scalar(glyph, FVM_STATIC_TEXT_GLYPH_ADVANCE);
    const double lower = y + scalar(glyph, FVM_STATIC_TEXT_GLYPH_BOTTOM);
    quad[0] = apply(m, x, lower);
    quad[1] = apply(m, end, lower);
    quad[2] = apply(m, end, y + top.number);
    quad[3] = apply(m, x, y + top.number);
    return true;
}


/* EN: Compute the squared distance to a transformed glyph's footprint.
 * RU: Вычислить квадрат расстояния до преобразованной области глифа. */
double distance(const Point (&quad)[4], const Point &query)
{
    bool positive = false, negative = false;
    double best = std::numeric_limits<double>::infinity();
    double area = 0;
    for (size_t i = 0; i < 4; ++i)
    {
        const Point &a = quad[i], &b = quad[(i + 1) % 4];
        const double x = query.x - a.x, y = query.y - a.y;
        const double dx = b.x - a.x, dy = b.y - a.y;
        const double cross = dx * y - dy * x;
        positive = positive || cross > 0;
        negative = negative || cross < 0;
        area += a.x * b.y - a.y * b.x;
        const double square = dx * dx + dy * dy;
        const double projected = square ? (x * dx + y * dy) / square : 0;
        const double t = projected < 0 ? 0 : projected > 1 ? 1 : projected;
        const double px = x - dx * t, py = y - dy * t;
        const double d = px * px + py * py;
        if (d < best)
        {
            best = d;
        }
    }
    return area && (!positive || !negative) ? 0 : best;
}


/* [GC:] EN: Fill one independent run record from the glyph, captured affine basis and selection.
 * RU: Создать отдельную запись глифа из сохранённой матрицы и текущего выделения. */
FVM_Result run_record(FVM_Context *context, FVM_Object &glyph, const FVM_Affine &m, bool selected, FVM_Value &out)
{
    FVM_Object *record = 0;
    const FVM_Result result = fvm_object_create(context, &record);
    if (result != FVM_OK)
    {
        return result;
    }
    record->resource_kind = FVM_RESOURCE_OBJECT;
    const Point pen = apply(m, scalar(glyph, FVM_STATIC_TEXT_GLYPH_X), scalar(glyph, FVM_STATIC_TEXT_GLYPH_Y));
    record->properties["matrix_a"] = number(m.xx);
    record->properties["matrix_b"] = number(m.yx);
    record->properties["matrix_c"] = number(m.xy);
    record->properties["matrix_d"] = number(m.yy);
    record->properties["matrix_tx"] = number(pen.x);
    record->properties["matrix_ty"] = number(pen.y);
    record->properties["font"] = load_slot(&glyph, FVM_STATIC_TEXT_GLYPH_FONT);
    record->properties["height"] = load_slot(&glyph, FVM_STATIC_TEXT_GLYPH_HEIGHT);
    record->properties["color"] = load_slot(&glyph, FVM_STATIC_TEXT_GLYPH_COLOR);
    record->properties["indexInRun"] = load_slot(&glyph, FVM_STATIC_TEXT_GLYPH_INDEX);
    fvm_value_boolean(&record->properties["selected"], selected);
    Point quad[4];
    if (corners(glyph, m, quad))
    {
        const char *names[][2] = {{"corner0x", "corner0y"}, {"corner1x", "corner1y"},
            {"corner2x", "corner2y"}, {"corner3x", "corner3y"}};
        for (size_t i = 0; i < 4; ++i)
        {
            record->properties[names[i][0]] = number(quad[i].x);
            record->properties[names[i][1]] = number(quad[i].y);
        }
    }
    out = object(record);
    return FVM_OK;
}


/* EN: Clamp one signed index into a nonempty snapshot's inclusive run range.
 * RU: Ограничить знаковый индекс включающим диапазоном непустого снимка. */
size_t run_index(double value, size_t limit)
{
    return value <= 0 ? 0 : value >= limit ? limit - 1 : static_cast<size_t>(value);
}
}


/* [GC:] EN/RU: See text_snapshot_metrics.hpp. / См. text_snapshot_metrics.hpp. */
FVM_Result capture_text_metrics(FVM_Object &clip, FVM_Object &fragments, size_t offset)
{
    FVM_Object *data = 0, *symbol = 0, *metrics = 0;
    if (state(&clip, data) != FVM_OK || private_object(data, "scene_symbol", symbol) != FVM_OK ||
        private_object(symbol, FVM_STATIC_TEXT_METRICS, metrics) != FVM_OK)
    {
        return FVM_OK;
    }
    FVM_Affine world;
    FVM_Result result = fvm_movieclip_world_matrix(clip.owner, &clip, world);
    FVM_Object *record = 0;
    if (result == FVM_OK)
    {
        result = fvm_object_create(clip.owner, &record);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(clip.owner, record);
    FVM_WeakObjectRef *weak = new (std::nothrow) FVM_WeakObjectRef(clip);
    if (!weak)
    {
        return FVM_OUT_OF_MEMORY;
    }
    record->resource = weak;
    record->release_resource = release_static_text;
    fragments.indexed[fragments.indexed.size()] = object(record);
    const FVM_Affine original = matrix(*load_object(metrics, FVM_STATIC_TEXT_MATRIX), 0);
    const Point origin = apply(world, original.x0, original.y0);
    record->indexed[FragmentGlyphs] = load_slot(metrics, FVM_STATIC_TEXT_GLYPHS);
    record->indexed[FragmentXX] = number(world.xx * original.xx + world.xy * original.yx);
    record->indexed[FragmentYX] = number(world.yx * original.xx + world.yy * original.yx);
    record->indexed[FragmentXY] = number(world.xx * original.xy + world.xy * original.yy);
    record->indexed[FragmentYY] = number(world.yx * original.xy + world.yy * original.yy);
    record->indexed[FragmentX] = number(origin.x);
    record->indexed[FragmentY] = number(origin.y);
    record->indexed[FragmentFirst] = number(offset);
    record->indexed[FragmentOwner] = object(0);
    return FVM_OK;
}


/* [GC:] EN/RU: See text_snapshot_metrics.hpp. / См. text_snapshot_metrics.hpp. */
FVM_Result apply_snapshot_selection(FVM_Object &snapshot, size_t first, size_t last, bool selected,
                                    FVM_ExecutionWorkScope &work)
{
    ByteArray &bits = *local_byte_array(snapshot.owner, load_slot(&snapshot, LibrarySecond));
    FVM_Object *fragments = load_object(&snapshot, LibraryFifth);
    if (first >= last || !fragments)
    {
        return FVM_OK;
    }
    fvm_detail::vector<SelectionUpdate> updates;
    for (size_t i = first; i < last; ++i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
    }
    for (Slots::const_iterator i = fragments->indexed.begin(); i != fragments->indexed.end(); ++i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        FVM_Object *fragment = i->second.object;
        const size_t offset = static_cast<size_t>(scalar(*fragment, FragmentFirst));
        const size_t length = load_object(fragment, FragmentGlyphs)->indexed.size();
        if (offset >= last || first >= offset + length)
        {
            continue;
        }
        FVM_Object *clip = static_cast<FVM_WeakObjectRef *>(fragment->resource)->get();
        FVM_Object *data = 0;
        if (clip && state(clip, data) == FVM_OK)
        {
            FVM_Object *previous = 0;
            private_object(data, SelectedText, previous);
            if (selected || previous == fragment)
            {
                if (!previous)
                {
                    data->properties[SelectedText] = object(0);
                }
                const SelectionUpdate update = {data, fragment};
                updates.push_back(update);
            }
        }
    }
    /* The managed entries already exist. Commit the bits and display edges without allocating.
     * Управляемые записи уже готовы. Применить флаги и ссылки без выделений памяти. */
    std::memset(bits.data.begin() + first, selected ? 1 : 0, last - first);
    for (size_t i = 0; i < updates.size(); ++i)
    {
        FVM_Object &fragment = *updates[i].fragment;
        const size_t offset = static_cast<size_t>(scalar(fragment, FragmentFirst));
        const size_t length = load_object(&fragment, FragmentGlyphs)->indexed.size();
        bool contains_selection = false;
        for (size_t j = 0; j < length && offset + j < bits.data.size() && !contains_selection; ++j)
        {
            contains_selection = bits.data[offset + j] != 0;
        }
        fragment.indexed[FragmentOwner] = object(&snapshot);
        updates[i].data->properties[SelectedText] = object(contains_selection ? &fragment : 0);
    }
    return FVM_OK;
}


/* EN: Record one projected quadrilateral in an already allocated path.
 * RU: Добавить один преобразованный четырёхугольник к выделенному контуру. */
static FVM_Result selection_quad(FVM_Path &path, const Point (&quad)[4])
{
    FVM_Result result = FVM_OK;
    for (size_t i = 0; result == FVM_OK && i <= 4; ++i)
    {
        FVM_PathCommand command = {};
        command.verb = i == 4 ? FVM_PATH_CLOSE : i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        if (i < 4)
        {
            command.x[0] = quad[i].x;
            command.y[0] = quad[i].y;
        }
        result = fvm_path_add(&path, &command);
    }
    return result;
}


/* EN/RU: See text_snapshot_metrics.hpp. / См. text_snapshot_metrics.hpp. */
FVM_Result snapshot_selection_path(FVM_Object &data, const FVM_Affine &world, FVM_Path *&out, double &rgb)
{
    FVM_Object *fragment = 0, *symbol = 0, *metrics = 0;
    if (private_object(&data, SelectedText, fragment) != FVM_OK ||
        private_object(&data, "scene_symbol", symbol) != FVM_OK ||
        private_object(symbol, FVM_STATIC_TEXT_METRICS, metrics) != FVM_OK)
    {
        return FVM_OK;
    }
    FVM_Object &snapshot = *load_object(fragment, FragmentOwner);
    ByteArray &bits = *local_byte_array(data.owner, load_slot(&snapshot, LibrarySecond));
    const FVM_Affine text = matrix(*load_object(metrics, FVM_STATIC_TEXT_MATRIX), 0);
    const Point origin = apply(world, text.x0, text.y0);
    const FVM_Affine projected = {world.xx * text.xx + world.xy * text.yx, world.yx * text.xx + world.yy * text.yx,
        world.xx * text.xy + world.xy * text.yy, world.yx * text.xy + world.yy * text.yy, origin.x, origin.y};
    FVM_Object &glyphs = *load_object(fragment, FragmentGlyphs);
    size_t index = static_cast<size_t>(scalar(*fragment, FragmentFirst));
    FVM_Result result = FVM_OK;
    rgb = scalar(snapshot, LibraryFourth);
    for (Slots::const_iterator i = glyphs.indexed.begin(); i != glyphs.indexed.end() && index < bits.data.size();
         ++i, ++index)
    {
        Point quad[4];
        if (!bits.data[index] || !corners(*i->second.object, projected, quad))
        {
            continue;
        }
        if (!out)
        {
            result = fvm_path_create(&out);
            if (result != FVM_OK)
            {
                break;
            }
        }
        result = selection_quad(*out, quad);
        if (result != FVM_OK)
        {
            break;
        }
    }
    return result;
}


/* [GC:] EN/RU: See text_snapshot_metrics.hpp. / См. text_snapshot_metrics.hpp. */
FVM_Result query_text_metrics(FVM_Object &snapshot, const FVM_Value &name, size_t count,
    const FVM_Value *args, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const bool hit = core_name(name, "hitTestTextNearPos");
    FVM_Context *context = snapshot.owner;
    if (count < 2 || count > (hit ? 3U : 2U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of TextSnapshot arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value parameters[] = {args[0], args[1], count > 2 ? args[2] : number(0)};
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result result = coerce(context, parameters[i], hit ? NumberType : IntType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    ByteArray &selection = *local_byte_array(context, load_slot(&snapshot, LibrarySecond));
    const size_t total = selection.data.size();
    FVM_Object *array = 0;
    if (hit)
    {
        out = number(-1);
        if (!(parameters[2].number >= 0))
        {
            return FVM_OK;
        }
    }
    else
    {
        const FVM_Result result = fvm_array_create_like(context, 0, 0, &array, true);
        if (result != FVM_OK)
        {
            return result;
        }
        out = object(array);
    }
    FVM_ObjectRootScope retained(context, array);
    FVM_Object *fragments = load_object(&snapshot, LibraryFifth);
    if (!total || !fragments)
    {
        return FVM_OK;
    }
    const size_t first = hit ? 0 : run_index(parameters[0].number, total);
    const size_t last = hit ? total - 1 : run_index(parameters[1].number, total);
    const Point position = {parameters[0].number, parameters[1].number};
    double best = parameters[2].number * parameters[2].number;
    size_t written = 0;
    for (Slots::const_iterator i = fragments->indexed.begin(); i != fragments->indexed.end(); ++i)
    {
        FVM_Object &fragment = *i->second.object;
        const FVM_Affine m = matrix(fragment, FragmentXX);
        const size_t offset = static_cast<size_t>(scalar(fragment, FragmentFirst));
        FVM_Object *glyphs = load_object(&fragment, FragmentGlyphs);
        for (Slots::const_iterator j = glyphs->indexed.begin(); j != glyphs->indexed.end(); ++j)
        {
            const FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }
            const size_t index = offset + j->first;
            if (index < first || index > last)
            {
                continue;
            }
            FVM_Object &glyph = *j->second.object;
            if (!hit)
            {
                FVM_Value record;
                FVM_Result result = run_record(context, glyph, m, selection.data[index] != 0, record);
                if (result == FVM_OK)
                {
                    result = fvm_array_legacy_store_element(context, array, written++, record);
                }
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            else
            {
                Point quad[4];
                if (corners(glyph, m, quad))
                {
                    const double candidate = distance(quad, position);
                    if (candidate < best || (candidate == best && out.number < 0))
                    {
                        out = number(index);
                        best = candidate;
                    }
                }
            }
        }
    }
    return FVM_OK;
}
}
