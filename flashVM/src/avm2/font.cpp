/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share the renderer's immutable outline data with AS3 Font.
 * RU: Использовать в AS3 Font неизменяемые контуры отрисовщика.
 */
#include "font.hpp"
#include "font_lookup.h"
#include "flashvm/standard_text.h"
#include "activation.hpp"
#include "core_members.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "scene.hpp"
#include "../standard/string_order.hpp"
#include "../standard/text_constants.h"
#include "flashvm/utf8.h"
#include "flashvm/swf_font4.h"
#include "../swf/retained_bytes.hpp"
#include <algorithm>
#include <climits>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const unsigned long FaceSlot = ULONG_MAX; /* Beyond all authored field and array indices. */
const unsigned int InvalidFont = 1508;    /* ArgumentError for a class without a font symbol. */

const char *const PropertiesByName[] = {"fontName", "fontStyle", "fontType"};


/* EN: Map a public name to its getter or the end of the table.
 * RU: Сопоставить публичное имя с геттером или концом таблицы. */
size_t property_index(const FVM_Value &name)
{
    const size_t count = sizeof(PropertiesByName) / sizeof(*PropertiesByName);
    for (size_t i = 0; i < count; ++i)
    {
        if (core_name(name, PropertiesByName[i]))
        {
            return i;
        }
    }
    return count;
}


/* [GC:] EN: Borrow the FTE catalog of this movie without exposing CFF to TextField.
 * RU: Получить каталог FTE фильма, не передавая CFF в TextField. */
FVM_Object *cff_catalog(const FVM_AVM2Movie &movie)
{
    FVM_Object *catalog = 0;
    return movie.library && private_object(movie.library, FVM_TEXT_LIBRARY_CFF_KEY, catalog) == FVM_OK ?
        catalog : 0;
}


/* [GC:] EN: Test the private marker on a live managed face on the owner thread.
 * RU: Проверить внутреннюю метку живого шрифта в потоке владельца. */
bool cff_face(FVM_Object *face)
{
    return face && face->properties.find(FVM_TEXT_FACE_CFF_KEY) != face->properties.end();
}


/* [GC:] EN: Decode the retained SWF body and query its selected Unicode cmap.
 * Charge the copy to work in 64-byte steps. Set out true only for full coverage.
 * Release the native font before returning, including cancellation or invalid UTF-8.
 * RU: Прочитать сохранённое тело тега и проверить символы по Unicode cmap.
 * Учесть копирование в work шагами по 64 байта. Установить out только при полном
 * покрытии. Закрыть шрифт и при отмене или неверном UTF-8. */
FVM_Result cff_covers(FVM_Object *face, const FVM_Value &text, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const Slots::const_iterator data = face->indexed.find(0);
    if (data == face->indexed.end() || data->second.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t encoded = fvm_value_string_size(&data->second);
    for (size_t i = 0; i < encoded; i += 128)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
    }
    fvm_detail::vector<unsigned char> bytes;
    FVM_Result result = fvm_swf::load_block(data->second, FVM_TEXT_FONT_MAX_BYTES, bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_SWFFont4 info;
    result = fvm_swf_font4_open(bytes.begin(), bytes.size(), 12, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t length = fvm_value_string_size(&text);
    bool covered = true;
    for (size_t at = 0; at < length;)
    {
        unsigned long code;
        result = work.step();
        if (result != FVM_OK || fvm_utf8_read(text.string, length, &at, &code) != FVM_UTF8_OK ||
            !fvm_font_char(info.font, static_cast<unsigned int>(code)))
        {
            covered = false;
            break;
        }
    }
    fvm_font_destroy(info.font);
    fvm_value_boolean(&out, covered);
    return result;
}


/* EN: Test the exact native coverage without opening or rasterizing font graphics.
 * RU: Проверить точное покрытие шрифта без открытия и растеризации контуров. */
FVM_Result covers(FVM_Object *face, const FVM_Value &text, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Value coverage;
    fvm_value_boolean(&out, false);
    if (text.type == FVM_VALUE_STRING && cff_face(face))
    {
        return cff_covers(face, text, work, out);
    }
    if (!face || text.type != FVM_VALUE_STRING || field(face, FVM_TEXT_OUTLINE_COVERAGE_KEY, coverage) != FVM_OK)
    {
        return FVM_OK;
    }
    const size_t length = fvm_value_string_size(&text);
    for (size_t at = 0; at < length;)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        unsigned long code;
        if (fvm_utf8_read(text.string, length, &at, &code) != FVM_UTF8_OK)
        {
            return FVM_OK;
        }
        const size_t byte = code / FVM_TEXT_OUTLINE_BITS_PER_BYTE;
        if (byte >= fvm_value_string_size(&coverage) ||
            !(static_cast<unsigned char>(coverage.string[byte]) &
              (1U << (code % FVM_TEXT_OUTLINE_BITS_PER_BYTE))))
        {
            return FVM_OK;
        }
    }
    fvm_value_boolean(&out, true);
    return FVM_OK;
}


/* [GC:] EN: Hold the linked face in the same interpreter, including after its movie unloads.
 * RU: Удержать шрифт в том же интерпретаторе, в том числе после выгрузки фильма. */
FVM_Result register_face(FVM_Context *context, const FVM_Value &value, FVM_ExecutionWorkScope &work)
{
    FVM_Object *klass = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    const FVM_AVM2Movie *domain = klass && klass->owner == context && klass->resource_kind == FVM_RESOURCE_AVM2_CLASS &&
        klass->resource_result.type == FVM_VALUE_OBJECT ? fvm_avm2_domain_plan(klass->resource_result.object) : 0;
    const size_t index = domain ? class_index(*domain, value) : FVM_AVM2_NO_CLASS;
    FVM_Object *face = 0;
    if (index != FVM_AVM2_NO_CLASS)
    {
        const Class &definition = domain->classes[index];
        if (definition.base == NativeFont && symbol_visible(*domain, definition))
        {
            face = font_symbol(*domain, definition.symbol);
        }
    }
    if (!face)
    {
        return raise_error(context, NativeArgumentError, "Invalid font class", InvalidFont);
    }
    FVM_Object *registry = context->avm2_font_registry;
    if (!registry)
    {
        const FVM_Result status = fvm_object_create(context, &registry);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Object *missing = 0;
        if (font_catalog(*domain) && private_object(font_catalog(*domain), FVM_TEXT_CATALOG_MISSING_KEY, missing) == FVM_OK)
        {
            registry->properties[FVM_TEXT_CATALOG_MISSING_KEY] = object(missing);
        }
        context->avm2_font_registry = registry;
    }
    for (Slots::const_iterator i = registry->indexed.begin(); i != registry->indexed.end(); ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK || i->second.object == face)
        {
            return status;
        }
    }
    registry->indexed[registry->indexed.size() + 1] = object(face);
    return FVM_OK;
}


/* EN: Sort counted family names under AS3's case-insensitive comparison.
 * RU: Отсортировать имена семейств по сравнению AS3 без учёта регистра. */
bool font_before(const FVM_Value &left, const FVM_Value &right)
{
    FVM_Value a, b;
    int order = 0;
    return field(left.object, "name", a) == FVM_OK && field(right.object, "name", b) == FVM_OK &&
        fvm_string_order(a, b, order, true) == FVM_OK && order < 0;
}


/* [GC:] EN: Collect local faces with authored metrics and all explicit registrations.
 * RU: Собрать локальные шрифты с авторскими метриками и все явные регистрации. */
FVM_Result append_faces(FVM_Object *catalog, bool registered, FVM_ExecutionWorkScope &work,
    fvm_detail::map<size_t, bool> &seen, fvm_detail::vector<FVM_Value> &faces)
{
    if (!catalog)
    {
        return FVM_OK;
    }
    for (Slots::const_iterator i = catalog->indexed.begin(); i != catalog->indexed.end(); ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Object *face = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
        FVM_Value layout;
        if (face && (registered || (field(face, FVM_TEXT_OUTLINE_LAYOUT_KEY, layout) == FVM_OK && layout.boolean)) &&
            seen.find(face->gc_slot) == seen.end())
        {
            seen[face->gc_slot] = true;
            faces.push_back(i->second);
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result make_font(FVM_Context *context, FVM_Object *face, FVM_Object *&out)
{
    const FVM_Result status = fvm_object_create(context, &out);
    if (status == FVM_OK)
    {
        out->resource_kind = FVM_RESOURCE_AVM2_FONT;
        if (face)
        {
            out->indexed[FaceSlot] = object(face);
        }
    }
    return status;
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result construct_font(FVM_Context *context, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(context, NativeArgumentError, "Font takes no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *font = 0;
    const FVM_Result status = make_font(context, 0, font);
    if (status == FVM_OK)
    {
        out = object(font);
    }
    return status;
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Object *font_catalog(const FVM_AVM2Movie &movie)
{
    FVM_Object *catalog = 0;
    return movie.library && private_object(movie.library, FVM_TEXT_LIBRARY_CATALOG_KEY, catalog) == FVM_OK ?
        catalog : 0;
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Object *font_symbol(const FVM_AVM2Movie &movie, unsigned long id)
{
    FVM_Object *catalog = id ? font_catalog(movie) : 0;
    FVM_Object *face = catalog ? load_object(catalog, id) : 0;
    if (!face && id)
    {
        catalog = cff_catalog(movie);
        face = catalog ? load_object(catalog, id) : 0;
    }
    return face;
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result read_font(FVM_Object &font, const FVM_Value &name, FVM_Value &out)
{
    const size_t property = property_index(name);
    if (property >= sizeof(PropertiesByName) / sizeof(*PropertiesByName))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *face = load_object(&font, FaceSlot);
    if (!face)
    {
        out = object(0);
        return FVM_OK;
    }
    if (property == 0)
    {
        return field(face, "name", out);
    }
    if (property == 1)
    {
        const char *const styles[] = {"regular", "bold", "italic", "boldItalic"};
        FVM_Value variant;
        const FVM_Result status = field(face, "variant", variant);
        return status == FVM_OK ? fvm_value_string(&out, styles[static_cast<unsigned int>(variant.number)]) : status;
    }
    return fvm_value_string(&out, cff_face(face) ? "embeddedCFF" : "embedded");
}


/* EN/RU: See font.hpp. / См. font.hpp. */
bool font_property(const FVM_Value &name)
{
    return property_index(name) < sizeof(PropertiesByName) / sizeof(*PropertiesByName);
}


/* EN/RU: See font.hpp. / См. font.hpp. */
size_t font_arity(const FVM_Value &name, bool static_method)
{
    return (static_method ? core_name(name, "enumerateFonts") || core_name(name, "registerFont") :
        core_name(name, "hasGlyphs")) ? 1 : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result FontOperation::call(const FVM_Value &receiver, const FVM_Value &name, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const bool optional = core_name(name, "enumerateFonts");
    if (count > 1 || (!count && !optional))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Font arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (optional)
    {
        return enumerate(out);
    }
    if (core_name(name, "registerFont"))
    {
        fvm_value_undefined(&out);
        return register_face(context, args[0], frame_.script_.work);
    }
    fvm_detail::vector<FVM_Value> text(1);
    text[0] = args[0];
    FVM_ValueVectorRootScope retained(context, text);
    const FVM_Result status = frame_.coerce_operand(text[0], StringType, FVM_AVM2_NO_CLASS);
    return status == FVM_OK ? covers(load_object(receiver.object, FaceSlot), text[0], frame_.script_.work, out) : status;
}


/* [GC:] EN: Build rooted wrappers in family order before publishing the new array.
 * RU: Создать удерживаемые экземпляры в порядке семейств и опубликовать новый массив. */
FVM_Result FontOperation::enumerate(FVM_Value &out)
{
    Script &script = frame_.script_;
    fvm_detail::map<size_t, bool> seen;
    fvm_detail::vector<FVM_Value> faces;
    FVM_Result status = append_faces(script.context->avm2_font_registry, true, script.work, seen, faces);
    if (status == FVM_OK)
    {
        status = append_faces(font_catalog(script.movie), false, script.work, seen, faces);
    }
    if (status == FVM_OK)
    {
        status = append_faces(cff_catalog(script.movie), true, script.work, seen, faces);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (faces.size() > 1)
    {
        std::sort(faces.begin(), faces.end(), font_before);
    }
    FVM_ValueVectorRootScope retained(script.context, faces);
    for (size_t i = 0; i < faces.size(); ++i)
    {
        FVM_Object *font = 0;
        status = make_font(script.context, faces[i].object, font);
        if (status != FVM_OK)
        {
            return status;
        }
        faces[i] = object(font);
    }
    return frame_.construct_array(faces.size(), faces.begin(), out);
}
}


/* [GC:] EN: Search only real CFF records. A TextField outline with the same
 * name is a different font. Never probe the host or construct a Font wrapper.
 * RU: Искать только CFF. Обычный шрифт TextField с тем же именем не подходит.
 * Не обращаться к хосту и не создавать обёртку Font. */
extern "C" FVM_Result fvm_avm2_cff_compatible(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_Value *family, unsigned int variant, int *found)
{
    using namespace fvm_avm2;
    using namespace fvm_movieclip_storage;
    if (!context || !movie || movie->owner != context || (movie->library && movie->library->owner != context) ||
        !family || family->type != FVM_VALUE_STRING || !family->string || !found ||
        (variant & ~(FVM_TEXT_FONT_BOLD | FVM_TEXT_FONT_ITALIC)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    FVM_Object *catalogs[] = {cff_catalog(*movie), context->avm2_font_registry};
    for (size_t c = 0; c < sizeof(catalogs) / sizeof(*catalogs); ++c)
    {
        if (!catalogs[c])
        {
            continue;
        }
        const Slots &entries = catalogs[c]->indexed;
        for (Slots::const_iterator i = entries.begin(); i != entries.end(); ++i)
        {
            FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_Object *face = i->second.type == FVM_VALUE_OBJECT ? i->second.object : 0;
            if (!cff_face(face))
            {
                continue;
            }
            FVM_Value style, name;
            status = field(face, "variant", style);
            if (status != FVM_OK)
            {
                return status;
            }
            if (style.number != variant)
            {
                continue;
            }
            status = field(face, "name", name);
            int order = 0;
            if (status == FVM_OK)
            {
                status = fvm_string_order(name, *family, order, true);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            if (order == 0)
            {
                *found = 1;
                return FVM_OK;
            }
        }
    }
    *found = 0;
    return FVM_OK;
}
