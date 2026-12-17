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

enum FragmentSlot
{
    FragmentGlyphs, /* Borrowed immutable glyph metrics table, kept alive by the snapshot. */
    FragmentXX,     /* Affine basis's horizontal x component. */
    FragmentYX,     /* Affine basis's horizontal y component. */
    FragmentXY,     /* Affine basis's vertical x component. */
    FragmentYY,     /* Affine basis's vertical y component. */
    FragmentX,      /* Affine translation in x. */
    FragmentY,      /* Affine translation in y. */
    FragmentFirst   /* First character's absolute index in the snapshot. */
};

struct Point
{
    double x; /* Horizontal position in pixels. */
    double y; /* Vertical position in pixels. */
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
    return FVM_OK;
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
    ByteArray &selection = *byte_array(context, load_slot(&snapshot, LibrarySecond));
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
