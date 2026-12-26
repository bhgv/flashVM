/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve exact FTE face identity once for compatibility and metrics.
 * Use local dictionary before registered CFF; device names use owned host slots.
 * RU: Единый поиск FTE для совместимости и метрик. Сначала словарь фильма,
 * затем зарегистрированный CFF; системные имена — слоты, заданные хостом.
 */
#include "font_lookup.hpp"
#include "font_lookup.h"
#include "flashvm/standard_text.h"
#include "flashvm/swf_font4.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "activation.hpp"
#include "../standard/text_constants.h"
#include "../standard/text_state.hpp"
#include "../standard/string_order.hpp"
#include "../swf/retained_bytes.hpp"
#include <cstring>
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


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


namespace
{


/* EN: Validate a matching movie, owner, family and style for native C callers.
 * RU: Проверить фильм, владельца, семейство и стиль для вызова C. */
bool valid_request(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_Value *family, unsigned int variant)
{
    return context && movie && movie->owner == context &&
        (!movie->library || movie->library->owner == context) &&
        family && family->type == FVM_VALUE_STRING && family->string &&
        !(variant & ~FVM_TEXT_FONT_VARIANTS);
}


/* [GC:] EN: Find an exact CFF style; out is borrowed only if found. Budget each entry.
 * RU: Найти точное начертание CFF; out заимствуется, если найдено. Учесть каждый шаг. */
FVM_Result find_cff(FVM_Context *context, const FVM_AVM2Movie &movie, const FVM_Value &family,
    unsigned int variant, FVM_ExecutionWorkScope &work, FVM_Object *&out)
{
    FVM_Object *catalogs[] = {cff_catalog(movie), context->avm2_font_registry};
    out = 0;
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
                status = fvm_string_order(name, family, order, true);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            if (order == 0)
            {
                out = face;
                return FVM_OK;
            }
        }
    }
    return FVM_OK;
}


#ifdef FVM_HAS_FONTS
/* EN: Charge a bounded copy before opening font bytes, including registered faces.
 * RU: Учесть ограниченное копирование перед открытием байтов, включая шрифты хоста. */
FVM_Result charge_copy(FVM_ExecutionWorkScope &work, size_t count)
{
    for (size_t i = 0; i < count; i += 128)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Decode the borrowed managed DefineFont4 body, then read the detached font.
 * RU: Декодировать заимствованное тело DefineFont4 и открыть независимый шрифт. */
FVM_Result open_cff(FVM_Object &face, double pixels, FVM_ExecutionWorkScope &work, FVM_Font *&out)
{
    const Slots::const_iterator data = face.indexed.find(0);
    if (data == face.indexed.end() || data->second.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = charge_copy(work, fvm_value_string_size(&data->second));
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<unsigned char> bytes;
    status = fvm_swf::load_block(data->second, FVM_TEXT_FONT_MAX_BYTES, bytes);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_SWFFont4 info;
    status = fvm_swf_font4_open(bytes.begin(), bytes.size(), pixels, &info);
    if (status == FVM_OK)
    {
        out = info.font;
    }
    return status;
}


/* EN: Read exact registered family/variant key; skip every embedded private key.
 * No guess or fallback to another face. Open a copy at the requested pixels.
 * RU: Прочитать точный ключ семейства/начертания, исключить внутренние ключи.
 * Без подстановки другого шрифта. Открыть копию с заданным размером pixels. */
FVM_Result open_device(FVM_Context *context, const FVM_Value &family, unsigned int variant,
    double pixels, FVM_ExecutionWorkScope &work, FVM_Font *&out)
{
    const size_t length = fvm_value_string_size(&family);
    if (!length || length > FVM_TEXT_FONT_MAX_NAME || std::memchr(family.string, 0, length))
    {
        return FVM_NOT_FOUND;
    }
    const size_t prefix = variant ? FVM_TEXT_FONT_KEY_PREFIX : 0;
    typedef fvm_detail::map<fvm_detail::string, FVM_FontSource *> Sources;
    for (Sources::const_iterator i = context->fonts.begin(); i != context->fonts.end(); ++i)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const fvm_detail::string &key = i->first;
        if (key.size() != length + prefix ||
            (prefix && (key.c_str()[0] != 0 || static_cast<unsigned char>(key.c_str()[1]) != variant)) ||
            std::memcmp(key.c_str() + prefix, family.string, length))
        {
            continue;
        }
        const FVM_FontSource &source = *i->second;
        if (source.index < 0)
        {
            continue;
        }
        status = charge_copy(work, source.bytes.size());
        return status == FVM_OK ? fvm_font_read(source.bytes.begin(), source.bytes.size(),
            source.index, pixels, &out) : status;
    }
    return FVM_NOT_FOUND;
}
#endif
}
}


/* EN/RU: Contract in font_lookup.h. / Контракт в font_lookup.h. */
extern "C" FVM_Result fvm_avm2_cff_compatible(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_Value *family, unsigned int variant, int *found)
{
    using namespace fvm_avm2;
    if (!found || !valid_request(context, movie, family, variant))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        FVM_Object *face = 0;
        const FVM_Result status = find_cff(context, *movie, *family, variant, work, face);
        if (status == FVM_OK)
        {
            *found = face != 0;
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
}


/* EN/RU: Contract in font_lookup.h. / Контракт в font_lookup.h. */
extern "C" FVM_Result fvm_avm2_open_fte_font(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_Value *family, unsigned int variant, int embedded, double pixels, FVM_Font **out)
{
    using namespace fvm_avm2;
    if (!valid_request(context, movie, family, variant) || !out ||
        (embedded != 0 && embedded != 1) || !(pixels > 0 && pixels <= 4096))
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifndef FVM_HAS_FONTS
    return FVM_UNSUPPORTED;
#else
    FVM_Font *font = 0;
    FVM_Result status;
    try
    {
        FVM_ExecutionWorkScope work(context);
        if (embedded)
        {
            FVM_Object *face = 0;
            status = find_cff(context, *movie, *family, variant, work, face);
            if (status == FVM_OK)
            {
                status = face ? open_cff(*face, pixels, work, font) : FVM_NOT_FOUND;
            }
        }
        else
        {
            status = open_device(context, *family, variant, pixels, work, font);
        }
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        status = FVM_ERROR;
    }
    if (status == FVM_OK)
    {
        *out = font;
    }
    else
    {
        fvm_font_destroy(font);
    }
    return status;
#endif
}


/* EN/RU: Contract in font_lookup.h. / Контракт в font_lookup.h. */
extern "C" FVM_Result fvm_avm2_font_metrics(FVM_Context *context, const FVM_AVM2Movie *movie,
    const FVM_Value *family, unsigned int variant, int embedded, double pixels, FVM_FTEFontMetrics *out)
{
    if (!out || !(pixels >= 0 && pixels <= 4096))
    {
        return FVM_INVALID_ARGUMENT;
    }
    // EN: Scale unhinted metrics independently of the face's shaping size.
    // RU: Масштабировать метрики независимо от размера шрифта для шейпинга.
    FVM_Font *font = 0;
    FVM_Result status = fvm_avm2_open_fte_font(context, movie, family, variant, embedded, 12, &font);
    if (status == FVM_OK)
    {
        status = fvm_font_fte_metrics(font, pixels, out);
        fvm_font_destroy(font);
    }
    return status;
}
