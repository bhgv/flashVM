/* FlashVM: Built-in ActionScript objects: text.
 * File: src/standard/text.cpp.
 */

#include "../core/string_internal.hpp"
#include "../core/runtime.hpp"
#include "../capi/text_layout_internal.hpp"
#include "flashvm/standard_text.h"
#include "flashvm/standard.h"
#include "flashvm/execution.h"
#include "flashvm/property.h"
#include "flashvm/utf8.h"
#include <cstring>
#include <cmath>
#include <new>
#include <limits>

#include "text_state.hpp"
#include "text_listeners.hpp"
#include "base_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/execution_work_scope.hpp"
#include "flashvm/table.h"
#include "text_edit.hpp"
#include "text_input_policy.hpp"
#include "text_binding.hpp"
#include "text_html.hpp"
#include "text_constants.h"
#include "text_display.hpp"
#include "text_embedded_font.hpp"
#include "clip_filters.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_storage.hpp"


/* Release standard text state owned by the destroyed context. */
void fvm_standard_text_cleanup(FVM_Context *context)
{
    for (fvm_detail::map<fvm_detail::string, FVM_FontSource *>::iterator i = context->fonts.begin();
         i != context->fonts.end();
         ++i)
    {
        delete i->second;
    }
    context->fonts.clear();
}

namespace
{ /* Define anonymous enum and its representation. */


enum
{
    TEXT_FORMAT = FVM_RESOURCE_TEXT_FORMAT,
    TEXT_FIELD = FVM_RESOURCE_TEXT_FIELD,
    TEXT_FORMAT_CLASS = FVM_RESOURCE_TEXT_FORMAT_CLASS,
    TEXT_FIELD_CLASS = FVM_RESOURCE_TEXT_FIELD_CLASS
};

const char *properties[] = {"font",
                            "size",
                            "color",
                            "bold",
                            "italic",
                            "underline",
                            "url",
                            "target",
                            "align",
                            "leftMargin",
                            "rightMargin",
                            "indent",
                            "leading",
                            "blockIndent",
                            "bullet",
                            "kerning",
                            "letterSpacing",
                            "tabStops"};


/* Private counted keys cannot collide with public C family names: variant slots
 * begin with NUL, while regular names are nonempty terminated strings. */
static fvm_detail::string font_source_key(const char *name, size_t length, unsigned int variant)
{
    if (!variant)
    {
        return fvm_detail::string(name, length);
    }
    char key[FVM_TEXT_FONT_MAX_NAME + FVM_TEXT_FONT_KEY_PREFIX];
    key[0] = 0;
    key[1] = (char)variant;
    std::memcpy(key + FVM_TEXT_FONT_KEY_PREFIX, name, length);
    return fvm_detail::string(key, length + FVM_TEXT_FONT_KEY_PREFIX);
}


/* Keep the new Flash8 paragraph policy unavailable to older loaded movies. */
static bool justify_available(FVM_Context *context)
{
    return !context->swf_loaded || context->swf_info.version >= FVM_TEXT_JUSTIFY_MIN_VERSION;
}


/* Define Style struct and its representation. */
struct Style
{
    fvm_detail::string font;                        /* Public family name retained by the format. */
    fvm_detail::string source_key;                  /* Precomputed private slot key; layout lookup cannot allocate. */
    unsigned int variant;                           /* Explicit regular/bold/italic family selection. */
    double size, leading;
    fvm_detail::vector<double> tab_stops;           /* Native owned copy, independent of the source managed Array. */
    double indent;                                  /* First visual line only; zero for empty hard paragraphs. */
    double left_margin, right_margin, block_indent; /* Nonnegative whole-pixel paragraph insets. */
    double letter_spacing;                          /* Signed extra pixels after each supported character. */
    unsigned long color;
    FVM_TextAlignment alignment;
    bool underline; /* Uniform line decoration, independent of glyph shaping. */
    bool kerning;   /* Explicit AS2 pair-kerning selection, independent of font ownership. */


    /* Initialize Style and its owned state. */
    Style()
        : variant(FVM_TEXT_FONT_REGULAR), size(12), leading(2), indent(0), left_margin(0), right_margin(0),
          block_indent(0), letter_spacing(0), color(0), alignment(FVM_TEXT_ALIGN_LEFT), underline(false), kerning(false)
    {
    }


    /* Exchange the current value. */
    void swap(Style &s)
    {
        tab_stops.swap(s.tab_stops);
        font.swap(s.font);
        source_key.swap(s.source_key);
        unsigned int v = variant;
        variant = s.variant;
        s.variant = v;
        double d = size;

        /* Computation / Вычисление и обновление состояния. */
        size = s.size;
        s.size = d;
        d = leading;
        leading = s.leading;
        s.leading = d;
        d = indent;
        indent = s.indent;
        s.indent = d;
        d = left_margin;
        left_margin = s.left_margin;
        s.left_margin = d;
        d = right_margin;
        right_margin = s.right_margin;
        s.right_margin = d;
        d = block_indent;
        block_indent = s.block_indent;
        s.block_indent = d;
        d = letter_spacing;
        letter_spacing = s.letter_spacing;
        s.letter_spacing = d;
        unsigned long c = color;

        /* Computation / Вычисление и обновление состояния. */
        color = s.color;
        s.color = c;
        FVM_TextAlignment a = alignment;

        /* Computation / Вычисление и обновление состояния. */
        alignment = s.alignment;
        s.alignment = a;
        bool u = underline;
        underline = s.underline;
        s.underline = u;
        bool k = kerning;
        kerning = s.kerning;
        s.kerning = k;
    }
};


/* Keep hanging text inside the paragraph's left gutter and its SWF8 version gate. */
static FVM_Result indent_policy(FVM_Context *context, const Style &style)
{
    if (style.indent < 0 &&
        ((context->swf_loaded && context->swf_info.version < FVM_TEXT_INDENT_NEGATIVE_MIN_VERSION) ||
         style.left_margin + style.block_indent + style.indent < 0))
    {
        return FVM_UNSUPPORTED;
    }
    return FVM_OK;
}


/* Define Field struct and its representation. */
struct Field
{
    Style current, future;
    FVM_Object *owner; /* [GC:] Managed owner of this native state, null for a temporary layout. */
    const char *text; /* [GC:] Context-owned text retained by the reachable field. */
    size_t text_size; /* Counted UTF-8 bytes, including embedded NUL. */
    double width /* Current outer width including gutter. */, height; /* Current outer height. */
    bool multiline /* Allow hard line separators. */, wrap;           /* Wrap inside the outer width. */
    bool auto_size_left;           /* Automatic fitting enabled; anchor chooses the horizontal invariant. */
    bool password;                 /* Mask visible glyphs while preserving the original text. */
    double x, y;                   /* Parent-space translation; exported outlines remain field-local. */
    unsigned long anchor;          /* Left, center or right automatic horizontal anchor. */
    unsigned long scroll, hscroll; /* Stored one-based line and zero-based pixel requests. */
    FVM_TextLayout *layout;        /* Owned cache, replaced only after a successful measured edit. */
    bool preview;                  /* Whether the application published a selection for display. */
    size_t preview_anchor;         /* Application selection anchor, in Unicode scalars. */
    size_t preview_caret;          /* Application caret, in Unicode scalars. */
    double preview_fill;           /* Application-selected RGB highlight. */
    double preview_ink;            /* Application-selected RGB caret. */


    /* Initialize Field and its owned state. */
    Field()
        : owner(0), text(""), text_size(0), width(100), height(100), multiline(false), wrap(false), auto_size_left(false),
          password(false), x(0), y(0), anchor(FVM_TEXT_ANCHOR_LEFT), scroll(1), hscroll(0), layout(0), preview(false),
          preview_anchor(0), preview_caret(0), preview_fill(0), preview_ink(0)
    {
    }


    /* Release the resources owned by this Field instance. */
    ~Field()
    {
        fvm_text_layout_destroy(layout);
    }


    /* Implement invalidate for this subsystem. */
    void invalidate()
    {
        fvm_text_layout_destroy(layout);
        layout = 0;
    }
};


/* Define FontOwner struct and its representation. */
struct FontOwner
{
    FVM_Font *font;


    /* Initialize Font Owner and its owned state. */
    FontOwner() : font(0)
    {
    }


    /* Release the resources owned by this FontOwner instance. */
    ~FontOwner()
    {
        fvm_font_destroy(font);
    }

  private:

    /* Initialize Font Owner and its owned state. */
    FontOwner(const FontOwner &);
    FontOwner &operator=(const FontOwner &);
};


/* Define LayoutOwner struct and its representation. */
struct LayoutOwner
{
    FVM_TextLayout *layout;


    /* Initialize Layout Owner and its owned state. */
    LayoutOwner() : layout(0)
    {
    }


    /* Release the resources owned by this LayoutOwner instance. */
    ~LayoutOwner()
    {
        fvm_text_layout_destroy(layout);
    }

  private:

    /* Initialize Layout Owner and its owned state. */
    LayoutOwner(const LayoutOwner &);
    LayoutOwner &operator=(const LayoutOwner &);
};


/* Release field. */
static void release_field(void *resource)
{
    delete (Field *)resource;
}


/* Implement object value for this subsystem. */
static void object_value(FVM_Value *out, FVM_Object *object)
{
    fvm_value_undefined(out);

    /* Computation / Вычисление и обновление состояния. */
    out->type = FVM_VALUE_OBJECT;
    out->object = object;
}


/* Compute and return defined. */
static bool defined(const FVM_Value &v)
{
    return v.type != FVM_VALUE_NULL && v.type != FVM_VALUE_UNDEFINED;
}


/* Compute and return finite range. */
static bool finite_range(double d, double minimum, double maximum)
{
    return d >= minimum && d <= maximum;
}


/* Compute and return number. */
static FVM_Result number(FVM_Context *c, const FVM_Value &v, double &out)
{
    FVM_Result result = fvm_value_to_number(c, &v, &out);
    return result != FVM_OK ? result
           : finite_range(out, -std::numeric_limits<double>::max(), std::numeric_limits<double>::max())
               ? FVM_OK
               : FVM_INVALID_ARGUMENT;
}


/* Match a formatting keyword by its complete counted bytes, never a terminated prefix. */
static bool style_keyword(const FVM_Value &value, const char *expected)
{
    size_t size = std::strlen(expected);
    return value.type == FVM_VALUE_STRING && fvm_string_size(value) == size &&
           !std::memcmp(value.string, expected, size);
}


/* [GC:] Root the borrowed Array through length/index getters; retain copied numbers only. */
static FVM_Result read_tab_stops(FVM_Context *c, const FVM_Value &value, fvm_detail::vector<double> &out)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != c ||
        value.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return FVM_UNSUPPORTED;
    }


    FVM_ObjectRootScope root(c, value.object);


    FVM_ExecutionWorkScope work(c);
    FVM_Value length;
    FVM_Result result = fvm_object_get(c, value.object, "length", &length);
    if (result != FVM_OK)
    {
        return result;
    }
    if (length.type != FVM_VALUE_NUMBER || !finite_range(length.number, 0, FVM_TEXT_STYLE_MAX_TABS) ||
        length.number != std::floor(length.number))
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t count = (size_t)length.number;
    fvm_detail::vector<double> next;
    for (size_t i = 0; i < count; ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value stop;
        result = fvm_table_get_index(c, value.object, (unsigned long)i, &stop);
        if (result != FVM_OK)
        {
            return result;
        }
        if (stop.type != FVM_VALUE_NUMBER || !finite_range(stop.number, 0, FVM_TEXT_STYLE_MAX_TAB_STOP) ||
            stop.number != std::floor(stop.number) || (i && stop.number <= next[i - 1]))
        {
            return FVM_INVALID_ARGUMENT;
        }
        next.push_back(stop.number);
    }
    out.swap(next);
    return FVM_OK;
}

/* Only explicitly implemented formatting is applied. Null/undefined properties
 * leave the previous style unchanged; unsupported visible effects are rejected. */


/* EN: Inspect the source kind without re-opening the font.
 * RU: Проверить вид источника без повторного открытия шрифта. */
static bool uses_embedded_face(const FVM_Context *context, const Style &style)
{
    const fvm_detail::map<fvm_detail::string, FVM_FontSource *>::const_iterator source =
        context->fonts.find(style.source_key);
    return source != context->fonts.end() && source->second->index == FVM_TEXT_EMBEDDED_FACE_INDEX;
}


/* EN: Read scoped mode while recognizing embedded fields from older graphs.
 * RU: Получить режим поля и распознать встроенный шрифт в старом графе. */
static bool embedded_mode(const FVM_Context *context, const FVM_Object *field, const Style &style)
{
    if (field)
    {
        const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator mode =
            field->properties.find(FVM_TEXT_FIELD_EMBED_MODE_KEY);
        if (mode != field->properties.end() && mode->second.type == FVM_VALUE_BOOLEAN)
        {
            return mode->second.boolean != 0;
        }
    }
    return uses_embedded_face(context, style);
}


/* EN: Resolve an exact scoped style. A missing family has empty contours and
 * retains its public name so setting the format before embedFonts works.
 * RU: Разрешить стиль в каталоге. У отсутствующего семейства контуры пусты,
 * а имя сохраняется для установки формата перед embedFonts. */
static FVM_Result select_scoped_style(FVM_Context *context, FVM_Object *catalog, Style &style, bool embedded)
{
    if (!embedded)
    {
        style.source_key = font_source_key(style.font.c_str(), style.font.size(), style.variant);
        if (context->fonts.find(style.source_key) != context->fonts.end())
        {
            return FVM_OK;
        }
    }
    return fvm_text_resolve_outline(context, catalog, style.font, style.variant, !embedded, style.source_key);
}


/* EN: Apply supplied format attributes within the field's font scope, or
 * only paint attributes for a partial range. Record supplied paints if requested.
 * RU: Применить свойства формата в области шрифтов поля или только оформление
 * для части строки. При запросе записать переданные свойства оформления. */
static FVM_Result merge_style(FVM_Context *c, FVM_Object *format, Style &style, FVM_Object *field = 0,
    unsigned *paint = 0, bool range_only = false)
{
    if (!format || format->owner != c || format->resource_kind != TEXT_FORMAT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *catalog = fvm_text_catalog(field);
    const bool embedded = embedded_mode(c, field, style);
    const fvm_detail::string family = embedded ? style.font : fvm_detail::string();
    const unsigned int variant = style.variant;
    for (size_t i = 0; i < sizeof(properties) / sizeof(properties[0]); ++i)
    {
        FVM_Value v;
        FVM_Result result = fvm_object_get(c, format, properties[i], &v);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!defined(v))
        {
            continue;
        }
        const char *name = properties[i];
        const bool color = !std::strcmp(name, "color");
        const bool underline = !std::strcmp(name, "underline");
        if (range_only && !color && !underline)
        {
            if (!std::strcmp(name, "kerning") && v.type == FVM_VALUE_BOOLEAN &&
                (v.boolean != 0) == style.kerning)
            {
                continue;
            }
            return FVM_UNSUPPORTED;
        }
        if (std::strcmp(name, "font") == 0)
        {
            if (v.type != FVM_VALUE_STRING || std::memchr(v.string, 0, fvm_string_size(v)))
            {
                return FVM_UNSUPPORTED;
            }
            style.font = fvm_detail::string(v.string, fvm_string_size(v));
            if (paint)
            {
                *paint |= FVM_TEXT_PAINT_FACE;
            }
        }
        else if (std::strcmp(name, "align") == 0)
        {
            if (v.type != FVM_VALUE_STRING)
            {
                return FVM_UNSUPPORTED;
            }
            if (style_keyword(v, "left"))
            {
                style.alignment = FVM_TEXT_ALIGN_LEFT;
            }
            else if (style_keyword(v, "center"))
            {
                style.alignment = FVM_TEXT_ALIGN_CENTER;
            }
            else if (style_keyword(v, "right"))
            {
                style.alignment = FVM_TEXT_ALIGN_RIGHT;
            }
            else if (style_keyword(v, "justify") && justify_available(c))
            {
                style.alignment = FVM_TEXT_ALIGN_JUSTIFY;
            }
            else
            {
                return FVM_UNSUPPORTED;
            }
        }
        else if (std::strcmp(name, "url") == 0 || std::strcmp(name, "target") == 0)
        {
            if (v.type != FVM_VALUE_STRING || fvm_string_size(v))
            {
                return FVM_UNSUPPORTED;
            }
        }
        else if (std::strcmp(name, "kerning") == 0 || underline ||
                 std::strcmp(name, "bold") == 0 || std::strcmp(name, "italic") == 0)
        {
            FVM_Value converted;
            result = fvm_exec_to_boolean(c, &v, &converted);
            if (result != FVM_OK)
            {
                return result;
            }
            if (std::strcmp(name, "bold") == 0 || std::strcmp(name, "italic") == 0)
            {
                unsigned int bit = std::strcmp(name, "bold") == 0 ? FVM_TEXT_FONT_BOLD : FVM_TEXT_FONT_ITALIC;
                if (paint)
                {
                    *paint |= bit == FVM_TEXT_FONT_BOLD ? FVM_TEXT_PAINT_BOLD : FVM_TEXT_PAINT_ITALIC;
                }
                if (converted.boolean)
                {
                    style.variant |= bit;
                }
                else
                {
                    style.variant &= ~bit;
                }
            }
            else if (underline)
            {
                style.underline = converted.boolean != 0;
                if (paint)
                {
                    *paint |= FVM_TEXT_PAINT_UNDERLINE;
                }
            }
            else
            {
                style.kerning = converted.boolean != 0;
            }
        }
        else if (std::strcmp(name, "tabStops") == 0)
        {
            result = read_tab_stops(c, v, style.tab_stops);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else
        {
            double d;
            result = number(c, v, d);
            if (result != FVM_OK)
            {
                return result;
            }
            if (std::strcmp(name, "size") == 0)
            {
                if (!finite_range(d, 1, 4096))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                style.size = d;
                if (paint)
                {
                    *paint |= FVM_TEXT_PAINT_SIZE;
                }
            }
            else if (std::strcmp(name, "leading") == 0)
            {
                if (!finite_range(d, -4096, 4096))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                style.leading = d;
            }
            else if (std::strcmp(name, "letterSpacing") == 0)
            {
                if (!finite_range(d, -FVM_TEXT_STYLE_MAX_SPACING, FVM_TEXT_STYLE_MAX_SPACING))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                style.letter_spacing = d;
            }
            else if (std::strcmp(name, "indent") == 0)
            {
                if (!finite_range(d, -FVM_TEXT_STYLE_MAX_INDENT, FVM_TEXT_STYLE_MAX_INDENT) || d != std::floor(d))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                style.indent = d;
            }
            else if (std::strcmp(name, "leftMargin") == 0 || std::strcmp(name, "rightMargin") == 0 ||
                     std::strcmp(name, "blockIndent") == 0)
            {
                if (!finite_range(d, 0, FVM_TEXT_STYLE_MAX_INSET) || d != std::floor(d))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                if (!std::strcmp(name, "leftMargin"))
                {
                    style.left_margin = d;
                }
                else if (!std::strcmp(name, "rightMargin"))
                {
                    style.right_margin = d;
                }
                else
                {
                    style.block_indent = d;
                }
            }
            else if (color)
            {
                if (!finite_range(d, 0, 16777215) || d != std::floor(d))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                style.color = (unsigned long)d;
                if (paint)
                {
                    *paint |= FVM_TEXT_PAINT_COLOR;
                }
            }
            else if (d != 0)
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    if (range_only)
    {
        return FVM_OK;
    }
    if (style.font.size() > FVM_TEXT_FONT_MAX_NAME || std::memchr(style.font.c_str(), 0, style.font.size()))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result policy = indent_policy(c, style);
    if (policy != FVM_OK)
    {
        return policy;
    }
    if (embedded && family == style.font && variant == style.variant)
    {
        return FVM_OK; /* Keep an authored ID even when two faces share a name and style. */
    }
    if (catalog)
    {
        return select_scoped_style(c, catalog, style, embedded);
    }
    if (embedded)
    {
        return FVM_NOT_FOUND;
    }
    style.source_key = font_source_key(style.font.c_str(), style.font.size(), style.variant);
    return FVM_OK;
}


/* Open font. */
static FVM_Result open_font(FVM_Context *c, const Style &style, FVM_Font **out)
{
    *out = 0;
#ifndef FVM_HAS_FONTS
    (void)c;
    (void)style;
    return FVM_UNSUPPORTED;
#else
    fvm_detail::map<fvm_detail::string, FVM_FontSource *>::iterator source = c->fonts.find(style.source_key);
    if (source == c->fonts.end())
    {
        return FVM_NOT_FOUND;
    }
    const FVM_FontSource &face = *source->second;
    return fvm_font_read(face.bytes.begin(), face.bytes.size(), face.index == FVM_TEXT_EMBEDDED_FACE_INDEX ? 0 :
        face.index, style.size, out);
#endif
}


/* EN: Check a style's face, baseline spacing and decorations before retaining it.
 * RU: Проверить шрифт, шаг базовых линий и оформление перед сохранением стиля. */
static FVM_Result validate_style_font(FVM_Context *context, const Style &style)
{
    FontOwner font;
    FVM_Result result = open_font(context, style, &font.font);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_FontMetrics metrics;
    result = fvm_font_metrics(font.font, &metrics);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!finite_range(metrics.ascent + metrics.descent + style.leading, 1.0 / 64, 1000000))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (style.underline)
    {
        FVM_FontUnderlineMetrics underline;
        return fvm_font_underline_metrics(font.font, &underline);
    }
    return FVM_OK;
}


/* EN: Convert field dimensions and insets into a shaping width and alignment.
 * RU: Вычислить ширину раскладки и выравнивание с учётом отступов поля. */
static FVM_TextLayoutOptions field_text_options(const Style &style, double width)
{
    FVM_TextLayoutOptions options = {width, 0, FVM_TEXT_AUTO, FVM_TEXT_ALIGN_LEFT, 0};
    if (width > 0)
    {
        options.max_width -= style.left_margin + style.right_margin + style.block_indent;
        if (options.max_width <= 0)
        {
            options.max_width = FVM_TEXT_FIELD_MIN_INNER_WIDTH;
        }
        options.alignment = style.alignment;
    }
    return options;
}


/* Build layout. */
static FVM_Result build_layout(FVM_Context *c,
                               const Style &style,
                               const char *text,
                               size_t size,
                               double width,
                               bool multiline,
                               FVM_TextLayout **out,
                               FVM_FontMetrics *font_metrics)
{

    /* Initialization / Инициализация локального состояния. */
    *out = 0;
    if (style.alignment == FVM_TEXT_ALIGN_JUSTIFY && !justify_available(c))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result policy = indent_policy(c, style);
    if (policy != FVM_OK)
    {
        return policy;
    }
    FontOwner font;
    FVM_Result result = open_font(c, style, &font.font);
    if (result != FVM_OK)
    {
        return result;
    }
    if (style.underline)
    {
        FVM_FontUnderlineMetrics underline;
        result = fvm_font_underline_metrics(font.font, &underline);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_FontMetrics metrics;
    result = fvm_font_metrics(font.font, &metrics);
    if (result != FVM_OK)
    {
        return result;
    }
    double spacing = metrics.ascent + metrics.descent + style.leading;
    if (!finite_range(spacing, 1.0 / 64, 1000000))
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t offset = 0;
    while (!multiline && offset < size)
    {
        unsigned long cp;
        if (fvm_utf8_read(text, size, &offset, &cp) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (fvm_text_layout_separator(cp))
        {
            return FVM_UNSUPPORTED;
        }
    }
    FVM_TextLayoutOptions options = field_text_options(style, width);
    options.line_height = spacing;
    if (style.tab_stops.empty() && std::memchr(text, FVM_TEXT_FIELD_TAB, size))
    {
        double average = 0;
        result = fvm_font_average_width(font.font, &average);
        if (result != FVM_OK)
        {
            return result;
        }
        double period = average * FVM_TEXT_FIELD_TAB_AVERAGE_MULTIPLIER;
        if (!(period > 0 && period <= FVM_TEXT_FIELD_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
        result = fvm_text_layout_create_periodic(font.font,
                                                 text,
                                                 size,
                                                 &options,
                                                 style.kerning ? 0 : FVM_FONT_SHAPE_NO_KERNING,
                                                 style.letter_spacing,
                                                 style.indent,
                                                 period,
                                                 out);
    }
    else
    {
        result = fvm_text_layout_create_tabbed(font.font,
                                               text,
                                               size,
                                               &options,
                                               style.kerning ? 0 : FVM_FONT_SHAPE_NO_KERNING,
                                               style.letter_spacing,
                                               style.indent,
                                               style.tab_stops.empty() ? 0 : style.tab_stops.begin(),
                                               style.tab_stops.size(),
                                               out);
    }
    if (result == FVM_OK && font_metrics)
    {
        *font_metrics = metrics;
    }
    return result;
}

#include "text_sized_html.inc"


/* EN: Create the regular or masked layout for size bytes of text in the field's style.
 * The layout owns its glyph data after return. RU: Построить обычную или скрытую
 * раскладку text длиной size. Раскладка владеет данными глифов. */
static FVM_Result build_field_layout(FVM_Context *context, FVM_Object *field, bool embedded, const Style &style, const char *text,
    size_t size, double width, bool multiline, bool password, FVM_Object *html, FVM_TextLayout **out)
{
    fvm_detail::vector<char> masked;
    if (password && size)
    {
        const FVM_Result result = fvm_textfield_mask(text, size, masked);
        if (result != FVM_OK)
        {
            return result;
        }
        text = masked.begin();
        size = masked.size();
    }
    if (!password && html && indent_policy(context, style) == FVM_OK &&
        (style.alignment != FVM_TEXT_ALIGN_JUSTIFY || justify_available(context)))
    {
        const FVM_Result result = build_sized_layout(context, field, embedded, style, text, size, width, multiline, html, out);
        if (result != FVM_OK || *out)
        {
            return result;
        }
    }
    return build_layout(context, style, text, size, width, multiline, out, 0);
}


/* Own a candidate layout and scalar geometry until every fallible edit succeeds. */
struct PreparedGeometry
{
    LayoutOwner owned;    /* Unpublished layout; cleanup unwinds failed measurements. */
    FVM_Object *field;     /* [GC:] Borrowed field supplies its local font catalog. */
    FVM_Object *html;     /* [GC:] Current or prepared markup, borrowed under the edit barrier. */
    double width, height; /* Candidate outer dimensions including the field gutter. */
    bool multiline, wrap; /* Candidate layout policies. */
    bool automatic;       /* Fitting is active for this candidate. */
    bool password;        /* Candidate's display-only masking policy. */
    bool embedded;        /* Font mode of the candidate, including a pending embedFonts change. */
    double x;             /* Candidate horizontal origin, published with measured width. */
    unsigned long anchor; /* Candidate horizontal fitting policy. */


    /* Copy only scalar policies; never copy a field's owned layout pointer. */
    PreparedGeometry(const Field &field)
        : field(field.owner), html(field_markup(field)), width(field.width), height(field.height),
          multiline(field.multiline), wrap(field.wrap),
          automatic(field.auto_size_left), password(field.password),
          embedded(field.owner && embedded_mode(field.owner->owner, field.owner, field.current)),
          x(field.x), anchor(field.anchor)
    {
    }


    /* Publish without allocation after text/style admission and ownership succeed. */
    void commit(Field &field)
    {
        field.invalidate();
        field.width = width;
        field.height = height;
        field.multiline = multiline;
        field.wrap = wrap;
        field.auto_size_left = automatic;
        field.password = password;
        field.x = x;
        field.anchor = anchor;
        if (owned.layout)
        {
            field.layout = owned.layout;
            owned.layout = 0;
        }
    }
};


/* Measure before publication for tracking or automatic dimensions. Manual,
 * zero-spacing fields retain lazy layout; automatic fields retain the measured cache. */
static FVM_Result
prepare_field_geometry(FVM_Context *c, const Style &style, const char *text, size_t size, PreparedGeometry &next,
    bool force_layout = false)
{
    if (!force_layout && !next.automatic && style.letter_spacing == 0 && style.alignment != FVM_TEXT_ALIGN_JUSTIFY &&
        style.left_margin == 0 && style.right_margin == 0 && style.block_indent == 0 && style.indent == 0 &&
        style.tab_stops.empty() && !std::memchr(text, FVM_TEXT_FIELD_TAB, size))
    {
        return FVM_OK;
    }
    double width = next.wrap && next.multiline ? next.width - FVM_TEXT_FIELD_GUTTER : 0;
    if (next.wrap && next.multiline && width <= 0)
    {
        width = FVM_TEXT_FIELD_MIN_INNER_WIDTH;
    }
    FVM_Result result = build_field_layout(c, next.field, next.embedded, style, text, size, width,
        next.multiline, next.password, next.html, &next.owned.layout);
    if (result != FVM_OK || !next.automatic)
    {
        return result;
    }
    FVM_TextLayoutMetrics metrics;
    result = fvm_text_layout_metrics(next.owned.layout, &metrics);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!next.wrap)
    {
        double measured =
            metrics.advance_width + FVM_TEXT_FIELD_GUTTER + style.left_margin + style.right_margin + style.block_indent;
        double fraction = next.anchor == FVM_TEXT_ANCHOR_RIGHT    ? 1.0
                          : next.anchor == FVM_TEXT_ANCHOR_CENTER ? 0.5
                                                                  : 0.0;
        next.x += (next.width - measured) * fraction;
        next.width = measured;
    }
    next.height = metrics.height + FVM_TEXT_FIELD_GUTTER;
    if (!finite_range(next.x, -FVM_TEXT_FIELD_MAX_POSITION, FVM_TEXT_FIELD_MAX_POSITION) ||
        !finite_range(next.width, 0, FVM_TEXT_FIELD_MAX_EXTENT) ||
        !finite_range(next.height, 0, FVM_TEXT_FIELD_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }
    return FVM_OK;
}


/* Compute and return ensure layout. */
static FVM_Result ensure_layout(FVM_Context *c, Field *field, FVM_Object *candidate = 0)
{
    if (field->current.alignment == FVM_TEXT_ALIGN_JUSTIFY && !justify_available(c))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result policy = indent_policy(c, field->current);
    if (policy != FVM_OK)
    {
        return policy;
    }
    if (field->layout)
    {
        return FVM_OK;
    }
    double width = field->wrap && field->multiline ? field->width - FVM_TEXT_FIELD_GUTTER : 0;
    if (field->wrap && field->multiline && width <= 0)
    {
        width = FVM_TEXT_FIELD_MIN_INNER_WIDTH;
    }
    FVM_Object *object = field->owner ? field->owner : candidate;
    return build_field_layout(c, object, embedded_mode(c, object, field->current), field->current,
        field->text, field->text_size, width, field->multiline, field->password,
        field->owner ? field_markup(*field) : candidate, &field->layout);
}


/* EN: Compute viewport geometry, optionally reporting the row capacity before clipping to text length.
 * RU: Вычислить геометрию области просмотра и при необходимости вместимость до учёта длины текста. */
static FVM_Result scroll_geometry(FVM_Context *context, Field *field, FVM_TextFieldScrollInfo &info,
    FVM_Object *candidate = 0, size_t *capacity = 0)
{
    FVM_Result result = ensure_layout(context, field, candidate);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_TextLayoutMetrics metrics;
    result = fvm_text_layout_metrics(field->layout, &metrics);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!metrics.line_count || metrics.line_count > FVM_TEXT_FIELD_MAX_SCROLL_LINES)
    {
        return FVM_UNSUPPORTED;
    }
    double step = metrics.height + field->current.leading;
    if (metrics.line_count > 1)
    {
        FVM_TextLayoutLine first, second;
        result = fvm_text_layout_line(field->layout, 0, &first);
        if (result == FVM_OK)
        {
            result = fvm_text_layout_line(field->layout, 1, &second);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        step = second.baseline - first.baseline;
    }
    if (!finite_range(step, FVM_TEXT_FIELD_MIN_INNER_WIDTH, FVM_TEXT_FIELD_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }
    double inner_width = field->width > FVM_TEXT_FIELD_GUTTER ? field->width - FVM_TEXT_FIELD_GUTTER : 0;
    double inner_height = field->height > FVM_TEXT_FIELD_GUTTER ? field->height - FVM_TEXT_FIELD_GUTTER : 0;
    double body = metrics.height - (metrics.line_count - 1) * step;
    size_t room = 1;
    if (inner_height >= body)
    {
        const double fit = 1 + std::floor((inner_height - body) / step);
        room = fit >= FVM_TEXT_FIELD_MAX_SCROLL_LINES ? FVM_TEXT_FIELD_MAX_SCROLL_LINES : (size_t)fit;
    }
    if (capacity)
    {
        *capacity = room;
    }
    const size_t visible = room < metrics.line_count ? room : metrics.line_count;
    double overflow = metrics.advance_width + field->current.left_margin + field->current.right_margin +
                      field->current.block_indent - inner_width;
    if (overflow < 0)
    {
        overflow = 0;
    }
    overflow = std::ceil(overflow);
    if (!finite_range(overflow, 0, FVM_TEXT_FIELD_MAX_SCROLL_PIXELS))
    {
        return FVM_UNSUPPORTED;
    }
    std::memset(&info, 0, sizeof(info));
    info.struct_size = sizeof(info);
    info.line_count = metrics.line_count;
    info.line_height = step;
    info.maxscroll = (unsigned long)(metrics.line_count - visible + 1);
    info.maxhscroll = (unsigned long)overflow;
    info.scroll = field->scroll < info.maxscroll ? field->scroll : info.maxscroll;
    info.hscroll = field->hscroll < info.maxhscroll ? field->hscroll : info.maxhscroll;
    info.bottom_scroll = (unsigned long)(info.scroll + visible - 1);
    info.offset_x = -(double)info.hscroll;
    info.offset_y = -(double)(info.scroll - 1) * step;
    info.clip_x = info.clip_y = FVM_TEXT_FIELD_GUTTER / 2;
    info.clip_width = inner_width;
    info.clip_height = inner_height;
    return FVM_OK;
}


/* [GC:] Prepare geometry observers without running getters or publishing candidate state.
 * Fields without a potential handler retain lazy layout admission. */
class GeometryNotification
{
    FVM_Context *context_;                              /* Borrowed owner, alive through synchronous dispatch. */
    Field *field_;                                      /* Native resource rooted by plan_. */
    FVM_Object *object_;                                /* Source identity, never the temporary candidate. */
    FVM_TextFieldScrollPlan plan_;                      /* [GC:] Roots recipients before publication. */
    bool observed_, changed_;                           /* Candidate admission and delivery are independent. */
    unsigned long scroll_, horizontal_;                 /* Candidate clamped offsets. */
    GeometryNotification(const GeometryNotification &); /* Active roots cannot be copied. */
    GeometryNotification &operator=(const GeometryNotification &); /* Unique transaction ownership. */

  public:


    /* [GC:] Establish a rooted plan before any candidate allocation. */
    GeometryNotification(FVM_Context *context, FVM_Object *object)
        : context_(context), field_((Field *)object->resource), object_(object), plan_(context, object),
          observed_(false), changed_(false), scroll_(1), horizontal_(0)
    {
    }


    /* Detect potential observers by native descriptors only, including inherited handlers. */
    FVM_Result prepare(PreparedGeometry &geometry, const Style &style, const char *text, size_t size)
    {
        if (context_->swf_loaded && context_->swf_info.version < FVM_TEXT_LISTENER_MIN_VERSION)
        {
            return FVM_OK;
        }
        FVM_Result probe = fvm_textfield_observer_present(context_, object_, &observed_);
        if (probe != FVM_OK || !observed_)
        {
            return probe;
        }
        FVM_TextFieldScrollInfo before, after;
        FVM_Result result = scroll_geometry(context_, field_, before);
        if (result != FVM_OK)
        {
            return result;
        }
        Field candidate;
        candidate.current = style;
        candidate.text = text;
        candidate.text_size = size;
        candidate.width = geometry.width;
        candidate.height = geometry.height;
        candidate.multiline = geometry.multiline;
        candidate.wrap = geometry.wrap;
        candidate.password = geometry.password;
        candidate.scroll = field_->scroll;
        candidate.hscroll = field_->hscroll;
        result = scroll_geometry(context_, &candidate, after, geometry.html);
        if (result != FVM_OK)
        {
            return result;
        }
        scroll_ = after.scroll;
        horizontal_ = after.hscroll;
        changed_ = before.scroll != after.scroll || before.hscroll != after.hscroll ||
                   before.maxscroll != after.maxscroll || before.maxhscroll != after.maxhscroll ||
                   before.bottom_scroll != after.bottom_scroll;
        if (changed_)
        {
            result = plan_.prepare();
            if (result != FVM_OK)
            {
                return result;
            }
        }
        /* Transfer the measured cache only after every prepublication check succeeds. */
        fvm_text_layout_destroy(geometry.owned.layout);
        geometry.owned.layout = candidate.layout;
        candidate.layout = 0;
        return FVM_OK;
    }


    /* Geometry-only edits borrow the current content/style without copying native ownership. */
    FVM_Result prepare(PreparedGeometry &geometry)
    {
        return prepare(geometry, field_->current, field_->text, field_->text_size);
    }


    /* Publish geometry and clamp together, then deliver without overwriting nested edits. */
    FVM_Result commit(PreparedGeometry &geometry)
    {
        geometry.commit(*field_);
        if (observed_)
        {
            field_->scroll = scroll_;
            field_->hscroll = horizontal_;
        }
        return changed_ ? plan_.dispatch() : FVM_OK;
    }
};


/* Read extent. */
static FVM_Result
get_extent(FVM_Context *c, FVM_Object *self, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    if (n < 1 || n > 2 || a[0].type != FVM_VALUE_STRING)
    {
        return FVM_UNSUPPORTED;
    }
    Style style;
    style.font = c->default_font;
    FVM_Result result = merge_style(c, self, style);
    if (result != FVM_OK)
    {
        return result;
    }
    double width = 0;
    if (n == 2)
    {
        result = number(c, a[1], width);
        if (result != FVM_OK || width <= 0)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }

    /* Initialization / Инициализация локального состояния. */
    LayoutOwner layout;
    FVM_FontMetrics font_metrics;
    result = build_layout(c, style, a[0].string, fvm_string_size(a[0]), width, true, &layout.layout, &font_metrics);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_TextLayoutMetrics metrics;
    result = fvm_text_layout_metrics(layout.layout, &metrics);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *object = 0;
    result = fvm_object_create(c, &object);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Initialization / Инициализация локального состояния. */
    const char *names[] = {"ascent", "descent", "width", "height", "textFieldWidth", "textFieldHeight"};
    const double values[] = {font_metrics.ascent,
                             font_metrics.descent,
                             metrics.advance_width,
                             metrics.height,
                             metrics.advance_width + FVM_TEXT_FIELD_GUTTER + style.left_margin + style.right_margin +
                                 style.block_indent,
                             metrics.height + FVM_TEXT_FIELD_GUTTER};
    for (size_t i = 0; i < 6; ++i)
    {
        FVM_Value value;
        fvm_value_number(&value, values[i]);
        object->properties[names[i]] = value;
    }
    object_value(out, object);
    return FVM_OK;
}


/* Create format. */
static FVM_Result
create_format(FVM_Context *c, FVM_Object *prototype, unsigned int n, const FVM_Value *args, FVM_Object **out)
{
    *out = 0;
    if (n > 13)
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *object = 0;
    FVM_Result result = fvm_object_create(c, &object);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Computation / Вычисление и обновление состояния. */
    object->resource_kind = TEXT_FORMAT;
    object->prototype = prototype;
    FVM_NativeEntry method;

    /* Computation / Вычисление и обновление состояния. */
    method.callback = get_extent;
    object->methods["getTextExtent"] = method;

    /* Initialization / Инициализация локального состояния. */
    FVM_Value null_value;
    fvm_value_undefined(&null_value);
    null_value.type = FVM_VALUE_NULL;
    for (size_t i = 0; i < sizeof(properties) / sizeof(properties[0]); ++i)
    {
        object->properties[properties[i]] = null_value;
    }
    FVM_Value kerning_default;
    fvm_value_boolean(&kerning_default, 0);
    object->properties["kerning"] = kerning_default;
    for (unsigned int i = 0; i < n; ++i)
    {
        if (args[i].type != FVM_VALUE_UNDEFINED)
        {
            result = fvm_object_set(c, object, properties[i], &args[i]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    *out = object;
    return FVM_OK;
}


/* Compute and return format constructor. */
static FVM_Result
format_constructor(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *args, FVM_Value *out, void *userdata)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *klass = (FVM_Object *)userdata, *object = 0;
    FVM_Value prototype;
    FVM_Result result = fvm_object_get(c, klass, "prototype", &prototype);
    if (result != FVM_OK)
    {
        return result;
    }
    if (prototype.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = create_format(c, prototype.object, n, args, &object);
    if (result == FVM_OK)
    {
        object_value(out, object);
    }
    return result;
}


/* Compute and return style format. */
static FVM_Result style_format(FVM_Context *c, const Style &style, FVM_Value *out)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value klass, prototype;
    FVM_Result result = fvm_get_global(c, "TextFormat", &klass);
    if (result != FVM_OK || klass.type != FVM_VALUE_OBJECT || klass.object->resource_kind != TEXT_FORMAT_CLASS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_object_get(c, klass.object, "prototype", &prototype);
    if (result != FVM_OK || prototype.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *object = 0;
    result = create_format(c, prototype.object, 0, 0, &object);
    if (result != FVM_OK)
    {
        return result;
    }


    /* [GC:] Keep both fresh managed snapshots reachable while native property storage allocates. */
    FVM_ObjectRootScope format_root(c, object);
    FVM_Object *tabs = 0;
    result = fvm_array_create_like(c, 0, (unsigned long)style.tab_stops.size(), &tabs, true);
    if (result != FVM_OK)
    {
        return result;
    }


    FVM_ObjectRootScope tabs_root(c, tabs);
    FVM_Value v;
    for (size_t i = 0; i < style.tab_stops.size(); ++i)
    {
        fvm_value_number(&v, style.tab_stops[i]);
        result = fvm_array_store_own(c, tabs, (unsigned long)i, v);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    object_value(&v, tabs);
    object->properties["tabStops"] = v;
    fvm_value_string(&v, style.font.c_str());
    result = fvm_object_set(c, object, "font", &v);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_number(&v, style.size);
    object->properties["size"] = v;
    fvm_value_number(&v, style.leading);
    object->properties["leading"] = v;
    fvm_value_number(&v, style.letter_spacing);
    object->properties["letterSpacing"] = v;
    fvm_value_number(&v, style.indent);
    object->properties["indent"] = v;
    fvm_value_number(&v, style.left_margin);
    object->properties["leftMargin"] = v;
    fvm_value_number(&v, style.right_margin);
    object->properties["rightMargin"] = v;
    fvm_value_number(&v, style.block_indent);
    object->properties["blockIndent"] = v;
    fvm_value_number(&v, style.color);
    object->properties["color"] = v;
    fvm_value_boolean(&v, (style.variant & FVM_TEXT_FONT_BOLD) != 0);
    object->properties["bold"] = v;
    fvm_value_boolean(&v, (style.variant & FVM_TEXT_FONT_ITALIC) != 0);
    object->properties["italic"] = v;
    fvm_value_boolean(&v, style.underline);
    object->properties["underline"] = v;
    fvm_value_boolean(&v, style.kerning);
    object->properties["kerning"] = v;
    fvm_value_boolean(&v, 0);
    object->properties["bullet"] = v;
    fvm_value_string(&v, "");
    object->properties["target"] = v;
    object->properties["url"] = v;

    /* Initialization / Инициализация локального состояния. */
    const char *align = style.alignment == FVM_TEXT_ALIGN_LEFT     ? "left"
                        : style.alignment == FVM_TEXT_ALIGN_CENTER ? "center"
                        : style.alignment == FVM_TEXT_ALIGN_RIGHT  ? "right"
                                                                   : "justify";
    fvm_value_string(&v, align);
    result = fvm_object_set(c, object, "align", &v);
    if (result != FVM_OK)
    {
        return result;
    }
    object_value(out, object);
    return FVM_OK;
}

/* Public field indices count UTF-16 units. The current string model stores only
 * Unicode scalars, so a boundary inside a surrogate pair cannot be represented.
 * Validate the entire string and never publish a partial offset on failure. */


/* Compute and return text boundary. */
static FVM_Result text_boundary(const char *text, size_t bytes, size_t index, size_t &byte, size_t &length)
{

    /* Initialization / Инициализация локального состояния. */
    size_t offset = 0, units = 0, found = 0;
    bool boundary = index == 0;
    while (offset < bytes)
    {
        unsigned long cp;
        if (fvm_utf8_read(text, bytes, &offset, &cp) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        size_t next = units + (cp > 0xffff ? 2 : 1);
        if (index > units && index < next)
        {
            return FVM_UNSUPPORTED;
        }
        units = next;
        if (index == units)
        {
            found = offset;
            boundary = true;
        }
    }
    if (!boundary)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Computation / Вычисление и обновление состояния. */
    byte = found;
    length = units;
    return FVM_OK;
}


/* Compute and return text index. */
static FVM_Result text_index(FVM_Context *c, const FVM_Value &value, size_t &index)
{

    /* Initialization / Инициализация локального состояния. */
    double d;
    FVM_Result result = number(c, value, d);
    if (result != FVM_OK)
    {
        return result;
    }
    /* 4096 supported scalars can occupy at most 8192 UTF-16 units. */
    if (!finite_range(d, 0, FVM_TEXT_FIELD_MAX_UNITS) || d != std::floor(d))
    {
        return FVM_INVALID_ARGUMENT;
    }
    index = (size_t)d;
    return FVM_OK;
}


/* Compute and return text range. */
#include "text_preview_methods.inc"


static FVM_Result text_range(FVM_Context *c,
                             const char *text,
                             size_t bytes,
                             unsigned int n,
                             const FVM_Value *args,
                             size_t &begin,
                             size_t &end,
                             size_t &length)
{

    /* Initialization / Инициализация локального состояния. */
    size_t first, last, ignored;
    FVM_Result result = text_index(c, args[0], first);
    if (result != FVM_OK)
    {
        return result;
    }
    last = first + 1;
    if (n == 2)
    {
        result = text_index(c, args[1], last);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (last < first)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = text_boundary(text, bytes, first, begin, length);
    if (result != FVM_OK)
    {
        return result;
    }
    return text_boundary(text, bytes, last, end, ignored);
}


/* Compute and return replace text. */
static FVM_Result
replace_text(FVM_Context *c, FVM_Object *self, unsigned int n, const FVM_Value *args, FVM_Value *out, void *)
{
    if (!self || self->resource_kind != TEXT_FIELD || !self->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (n != 3 || args[2].type != FVM_VALUE_STRING)
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    Field *field = (Field *)self->resource;
    size_t begin, end, length;
    FVM_Result result = text_range(c, field->text, field->text_size, 2, args, begin, end, length);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Initialization / Инициализация локального состояния. */
    const char *replacement = args[2].string;
    size_t bytes = field->text_size, inserted = fvm_string_size(args[2]), count;
    if (inserted > FVM_TEXT_FIELD_MAX_BYTES)
    {
        return FVM_UNSUPPORTED;
    }
    if (fvm_utf8_validate(replacement, inserted, &count) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t total = bytes - (end - begin) + inserted;
    if (total > FVM_TEXT_FIELD_MAX_BYTES)
    {
        return FVM_UNSUPPORTED;
    }
    if (begin == end && !inserted)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    try
    {
        fvm_detail::vector<char> joined;
        joined.resize(total + 1);
        std::memcpy(joined.begin(), field->text, begin);
        std::memcpy(joined.begin() + begin, replacement, inserted);
        std::memcpy(joined.begin() + begin + inserted, field->text + end, bytes - end);
        joined[total] = 0;
        if (fvm_utf8_validate(joined.begin(), total, &count) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (count > FVM_TEXT_FIELD_MAX_SCALARS)
        {
            return FVM_UNSUPPORTED;
        }
        /* Preserve the base current format, using the future format for an empty field.
         * The managed HTML edit below handles formatting at the insertion boundary. */
        Style next = length ? field->current : field->future;


        PreparedGeometry geometry(*field);
        result = fvm_text_html_replace(c, self, bytes, begin, end, inserted, geometry.html);
        if (result != FVM_OK)
        {
            return result;
        }
        result = prepare_field_geometry(c, next, joined.begin(), total, geometry);
        if (result != FVM_OK)
        {
            return result;
        }


        GeometryNotification notification(c, self);
        result = notification.prepare(geometry, next, joined.begin(), total);
        if (result != FVM_OK)
        {
            return result;
        }
        char *owned = new (std::nothrow) char[total + 1];
        if (!owned)
        {
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(owned, joined.begin(), total + 1);
        try
        {
            /* [GC:] Register owned bytes and their counted length together; failed insertion leaves
             * caller cleanup active. */
            fvm_context_adopt_string(c, owned, total);
        }
        catch (...)
        {
            delete[] owned;
            return FVM_OUT_OF_MEMORY;
        }
        if (geometry.html)
        {
            FVM_Value value;
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_OBJECT;
            value.object = geometry.html;
            self->properties[FVM_TEXT_HTML_STATE] = value;
        }
        /* All validation/allocation completes before changing the field. Old
         * context-owned text snapshots and aliased replacement strings survive. */
        field->text = owned;
        field->text_size = total;
        field->current.swap(next);
        fvm_value_undefined(out);
        result = notification.commit(geometry);
        return result == FVM_OK ? fvm_textfield_push(c, self) : result;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Read the attached field's depth, or detach a script-created
 * field through the same transaction that updates the parent's depth table.
 * RU: Прочитать глубину размещённого поля или убрать поле, созданное
 * скриптом, через транзакцию таблицы глубин родителя. */
static FVM_Result field_timeline(FVM_Context *context, FVM_Object *field, bool remove, FVM_Value *out)
{
    using namespace fvm_movieclip_storage;
    fvm_value_undefined(out);
    FVM_Object *node = 0;
    if (private_object(field, "_text_owner", node) != FVM_OK || !parent(node))
    {
        return FVM_OK;
    }
    if (node->owner != context || fvm_movieclip_text_field(node) != field)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0;
    FVM_Result got = state(node, data);
    long depth;
    if (got == FVM_OK)
    {
        got = depth_field(data, depth);
    }
    if (got != FVM_OK)
    {
        return got;
    }
    if (!remove)
    {
        fvm_value_number(out, depth);
        return FVM_OK;
    }
    if (depth < 0 || data->properties.find("scene_symbol") != data->properties.end())
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_movieclip_scene_remove(context, node);
    if (result == FVM_OK)
    {
        context->stage_update_pending = true;
    }
    return result;
}


/* Compute and return field method. */
static FVM_Result
field_method(FVM_Context *c, FVM_Object *self, unsigned int n, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    if (!self || self->resource_kind != TEXT_FIELD || !self->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    Field *field = (Field *)self->resource;
    const char *name = (const char *)userdata;
    if (!std::strcmp(name, "getDepth") || !std::strcmp(name, "removeTextField"))
    {
        return field_timeline(c, self, name[0] == 'r', out);
    }
    bool future = std::strcmp(name, "getNewTextFormat") == 0 || std::strcmp(name, "setNewTextFormat") == 0;
    if (name[0] == 'g')
    {
        size_t begin = 0;
        size_t end = field->text_size;
        if (n)
        {
            if (future || n > 2)
            {
                return FVM_UNSUPPORTED;
            }
            size_t length;
            FVM_Result result = text_range(c, field->text, field->text_size, n, args, begin, end, length);
            if (result != FVM_OK)
            {
                return result;
            }
            if (begin == end)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        FVM_Result result = style_format(c, future ? field->future : field->current, out);
        if (result == FVM_OK && !future && begin < end)
        {
            result = fvm_text_html_format(self, field->text_size, begin, end, field->current.color,
                field->current.underline, field->current.size, out->object);
        }
        return result;
    }
    if (!n || n > 3 || (future && n != 1) || args[n - 1].type != FVM_VALUE_OBJECT)
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    const char *const text = field->text;
    const size_t bytes = field->text_size;
    size_t begin = 0;
    size_t end = bytes;
    if (n > 1)
    {
        size_t length;
        const FVM_Result result = text_range(c, text, bytes, n - 1, args, begin, end, length);
        if (result != FVM_OK)
        {
            return result;
        }
        if (begin == end)
        {
            fvm_value_undefined(out);
            return FVM_OK;
        }
    }
    const bool range_only = begin != 0 || end != bytes;
    unsigned paints = 0;
    Style next = future ? field->future : field->current;
    FVM_Result result = merge_style(c, args[n - 1].object, next, self, &paints, range_only);
    if (result != FVM_OK)
    {
        return result;
    }
    if (n > 1 && (field->text != text || field->text_size != bytes))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *ranges = 0;
    if (!future && paints)
    {
        const FVM_TextRangeUnderline underline = next.underline ? FVM_TEXT_UNDERLINE_ON : FVM_TEXT_UNDERLINE_OFF;
        const FVM_TextHTMLRun paint = {begin, end, range_only ? next.color : FVM_TEXT_HTML_DEFAULT_RGB,
            range_only ? underline : FVM_TEXT_UNDERLINE_INHERIT, 0, fvm_detail::string(), 0};
        result = fvm_text_range_paint(c, self, field->text_size, begin, n == 1 ? field->text_size : end,
            paint, paints, ranges);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (range_only)
    {
        if (ranges)
        {
            fvm_text_range_publish(self, ranges);
            c->stage_update_pending = true;
        }
        fvm_value_undefined(out);
        return FVM_OK;
    }
    FVM_ObjectRootScope range_root(c, ranges);
    result = validate_style_font(c, next);
    if (result != FVM_OK)
    {
        return result;
    }


    PreparedGeometry geometry(*field);
    if (!future)
    {
        if (ranges)
        {
            geometry.html = ranges;
        }
        result = prepare_field_geometry(c, next, field->text, field->text_size, geometry);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (future)
    {
        field->future.swap(next);
    }
    else
    {


        GeometryNotification notification(c, self);
        result = notification.prepare(geometry, next, field->text, field->text_size);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_text_range_publish(self, ranges);
        field->current.swap(next);
        fvm_value_undefined(out);
        return notification.commit(geometry);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}


/* Compute and return unsupported. */
static FVM_Result unsupported(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    return FVM_UNSUPPORTED;
}


/* [GC:] EN: Switch the live field between its authored and device outlines only
 * after the new layout succeeds. Both current and insertion styles follow the face.
 * RU: Переключить поле между встроенным и системным шрифтами после успешной
 * подготовки раскладки. Вид шрифта меняется и в текущем формате, и в формате вставки. */
static FVM_Result switch_embedded_face(FVM_Context *context, FVM_Object *object, Field &field, bool enabled)
{
    if (embedded_mode(context, object, field.current) == enabled)
    {
        return FVM_OK;
    }
    Style next = field.current, future = field.future;
    FVM_Object *catalog = fvm_text_catalog(object);
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator original =
        object->properties.find(FVM_TEXT_FIELD_EMBEDDED_KEY);
    const bool authored = original != object->properties.end() && original->second.type == FVM_VALUE_OBJECT;
    if (catalog && !authored)
    {
        FVM_Result status = select_scoped_style(context, catalog, next, enabled);
        if (status == FVM_OK)
        {
            status = select_scoped_style(context, catalog, future, enabled);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    else if (enabled)
    {
        if (!authored)
        {
            return FVM_UNSUPPORTED;
        }
        const FVM_Result result = fvm_text_open_outline_template(context, original->second.object, next.font,
            next.variant, next.source_key);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        next.source_key = font_source_key(next.font.c_str(), next.font.size(), next.variant);
        if (context->fonts.find(next.source_key) == context->fonts.end())
        {
            next.font = context->default_font;
            next.source_key = next.font;
            next.variant = FVM_TEXT_FONT_REGULAR;
        }
    }
    if (!catalog || authored)
    {
        future.font = next.font;
        future.source_key = next.source_key;
        future.variant = next.variant;
    }
    PreparedGeometry geometry(field);
    geometry.embedded = enabled;
    FVM_Result result = validate_style_font(context, future);
    if (result == FVM_OK)
    {
        result = prepare_field_geometry(context, next, field.text, field.text_size, geometry, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    GeometryNotification notification(context, object);
    result = notification.prepare(geometry, next, field.text, field.text_size);
    if (result != FVM_OK)
    {
        return result;
    }
    const fvm_detail::map<fvm_detail::string, FVM_Value>::iterator mode =
        object->properties.find(FVM_TEXT_FIELD_EMBED_MODE_KEY);
    if (mode != object->properties.end())
    {
        fvm_value_boolean(&mode->second, enabled);
    }
    field.current.swap(next);
    field.future.swap(future);
    context->stage_update_pending = true;
    return notification.commit(geometry);
}


/* Read field. */
static FVM_Result
field_get(FVM_Context *c, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *userdata)
{
    if (self->resource_kind != TEXT_FIELD || !self->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    Field *field = (Field *)self->resource;
    const char *name = (const char *)userdata;
    if (!std::strcmp(name, "condenseWhite"))
    {
        fvm_value_boolean(out, fvm_text_html_condense(self));
        return FVM_OK;
    }
    if (!std::strcmp(name, "embedFonts"))
    {
        fvm_value_boolean(out, embedded_mode(c, self, field->current));
        return FVM_OK;
    }
    if (!std::strcmp(name, "password"))
    {
        fvm_value_boolean(out, field->password);
        return FVM_OK;
    }
    if (!std::strcmp(name, "restrict"))
    {
        const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator rule =
            self->properties.find(FVM_TEXT_FIELD_RESTRICTION_KEY);
        if (rule == self->properties.end())
        {
            fvm_value_undefined(out);
            out->type = FVM_VALUE_NULL;
        }
        else
        {
            *out = rule->second;
        }
        return FVM_OK;
    }
    if (!std::strcmp(name, "scroll") || !std::strcmp(name, "hscroll") || !std::strcmp(name, "maxscroll") ||
        !std::strcmp(name, "maxhscroll") || !std::strcmp(name, "bottomScroll"))
    {
        FVM_TextFieldScrollInfo info;
        FVM_Result result = scroll_geometry(c, field, info);
        if (result != FVM_OK)
        {
            return result;
        }
        field->scroll = info.scroll;
        field->hscroll = info.hscroll;
        fvm_value_number(out,
                         !std::strcmp(name, "scroll")       ? info.scroll
                         : !std::strcmp(name, "hscroll")    ? info.hscroll
                         : !std::strcmp(name, "maxscroll")  ? info.maxscroll
                         : !std::strcmp(name, "maxhscroll") ? info.maxhscroll
                                                            : info.bottom_scroll);
        return FVM_OK;
    }
    if (std::strcmp(name, "autoSize") == 0)
    {
        return fvm_value_string(out,
                                !field->auto_size_left                    ? "none"
                                : field->anchor == FVM_TEXT_ANCHOR_RIGHT  ? "right"
                                : field->anchor == FVM_TEXT_ANCHOR_CENTER ? "center"
                                                                          : "left");
    }
    if (std::strcmp(name, "_x") == 0 || std::strcmp(name, "_y") == 0)
    {
        fvm_value_number(out, std::strcmp(name, "_x") == 0 ? field->x : field->y);
        return FVM_OK;
    }
    if (!std::strcmp(name, "text") || !std::strcmp(name, "htmlText"))
    {
        const FVM_Result sync = fvm_textfield_pull(c, self);
        if (sync != FVM_OK)
        {
            return sync;
        }
    }
    if (!std::strcmp(name, "htmlText"))
    {
        return fvm_text_html_get(c, self, field->text, field->text_size, field->current.underline, out);
    }
    if (std::strcmp(name, "text") == 0)
    {
        return fvm_value_string_bytes(out, field->text, field->text_size);
    }
    if (std::strcmp(name, "multiline") == 0)
    {
        fvm_value_boolean(out, field->multiline);
    }
    else if (std::strcmp(name, "wordWrap") == 0)
    {
        fvm_value_boolean(out, field->wrap);
    }
    else if (std::strcmp(name, "_width") == 0)
    {
        fvm_value_number(out, field->width);
    }
    else if (std::strcmp(name, "_height") == 0)
    {
        fvm_value_number(out, field->height);
    }
    else if (std::strcmp(name, "textColor") == 0)
    {
        fvm_value_number(out, field->current.color);
    }
    else if (std::strcmp(name, "length") == 0)
    {
        size_t offset = 0, size = field->text_size, units = 0;
        while (offset < size)
        {
            unsigned long cp;
            if (fvm_utf8_read(field->text, size, &offset, &cp) != FVM_UTF8_OK)
            {
                return FVM_ERROR;
            }
            units += cp > 0xffff ? 2 : 1;
        }
        fvm_value_number(out, (double)units);
    }
    else
    {
        FVM_Result result = ensure_layout(c, field);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_TextLayoutMetrics metrics;
        result = fvm_text_layout_metrics(field->layout, &metrics);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_number(out, std::strcmp(name, "textWidth") == 0 ? metrics.advance_width : metrics.height);
    }
    return FVM_OK;
}


/* Update field. */
static FVM_Result
field_set(FVM_Context *c, FVM_Object *self, unsigned int n, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    if (self->resource_kind != TEXT_FIELD || !self->resource || n != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    Field *field = (Field *)self->resource;
    const char *name = (const char *)userdata;
    if (!std::strcmp(name, "condenseWhite"))
    {
        FVM_Value enabled;
        const FVM_Result result = fvm_exec_to_boolean(c, args, &enabled);
        if (result != FVM_OK)
        {
            return result;
        }
        if (enabled.boolean)
        {
            self->properties[FVM_TEXT_HTML_CONDENSE] = enabled;
        }
        else
        {
            self->properties.erase(FVM_TEXT_HTML_CONDENSE);
        }
        fvm_value_undefined(out);
        return FVM_OK;
    }
    if (!std::strcmp(name, "embedFonts"))
    {
        FVM_Value enabled;
        const FVM_Result result = fvm_exec_to_boolean(c, args, &enabled);
        fvm_value_undefined(out);
        return result == FVM_OK ? switch_embedded_face(c, self, *field, enabled.boolean != 0) : result;
    }
    if (!std::strcmp(name, "password"))
    {
        FVM_Value mask;
        FVM_Result result = fvm_exec_to_boolean(c, args, &mask);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_undefined(out);
        if (field->password == (mask.boolean != 0))
        {
            return FVM_OK;
        }
        PreparedGeometry geometry(*field);
        geometry.password = mask.boolean != 0;
        result = prepare_field_geometry(c, field->current, field->text, field->text_size, geometry);
        if (result != FVM_OK)
        {
            return result;
        }
        GeometryNotification notification(c, self);
        result = notification.prepare(geometry);
        if (result != FVM_OK)
        {
            return result;
        }
        if (mask.boolean)
        {
            self->properties[FVM_TEXT_FIELD_PASSWORD_KEY] = mask;
        }
        else
        {
            self->properties.erase(FVM_TEXT_FIELD_PASSWORD_KEY);
        }
        c->stage_update_pending = true;
        return notification.commit(geometry);
    }
    if (!std::strcmp(name, "restrict"))
    {
        fvm_value_undefined(out);
        if (args->type == FVM_VALUE_NULL || args->type == FVM_VALUE_UNDEFINED)
        {
            self->properties.erase(FVM_TEXT_FIELD_RESTRICTION_KEY);
            return FVM_OK;
        }
        FVM_Value rule;
        const FVM_Result result = fvm_exec_to_string(c, args, &rule);
        if (result != FVM_OK)
        {
            return result;
        }
        if (fvm_string_size(rule) > FVM_TEXT_FIELD_MAX_BYTES ||
            fvm_utf8_validate(rule.string, fvm_string_size(rule), 0) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return fvm_object_set(c, self, FVM_TEXT_FIELD_RESTRICTION_KEY, &rule);
    }
    if (!std::strcmp(name, "scroll") || !std::strcmp(name, "hscroll"))
    {
        double requested;
        FVM_Result result = number(c, args[0], requested);
        if (result != FVM_OK)
        {
            return result;
        }
        /* Conversion may execute user code; inspect current geometry only after it returns. */
        FVM_TextFieldScrollInfo info;
        result = scroll_geometry(c, field, info);
        if (result != FVM_OK)
        {
            return result;
        }
        bool vertical = !std::strcmp(name, "scroll");
        double minimum = vertical ? 1 : 0;
        double maximum = vertical ? info.maxscroll : info.maxhscroll;
        requested = requested < minimum ? minimum : requested > maximum ? maximum : std::floor(requested);
        unsigned long next_scroll = vertical ? (unsigned long)requested : info.scroll;
        unsigned long next_hscroll = vertical ? info.hscroll : (unsigned long)requested;
        bool changed = next_scroll != info.scroll || next_hscroll != info.hscroll;
        if (!changed)
        {
            field->scroll = next_scroll;
            field->hscroll = next_hscroll;
            fvm_value_undefined(out);
            return FVM_OK;
        }


        FVM_TextFieldScrollPlan notification(c, self);
        result = notification.prepare();
        if (result != FVM_OK)
        {
            return result;
        }
        field->scroll = next_scroll;
        field->hscroll = next_hscroll;
        fvm_value_undefined(out);
        return notification.dispatch();
    }
    if (!std::strcmp(name, "text") || !std::strcmp(name, "htmlText"))
    {
        if (args[0].type != FVM_VALUE_STRING)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_Value contents = args[0];
        FVM_Object *html = 0;
        bool kerning = field->future.kerning;
        double markup_size = field->future.size;
        if (!std::strcmp(name, "htmlText"))
        {
            FVM_TextHTMLMode mode;
            FVM_Result parsed = fvm_text_html_mode(c, self, mode);
            if (parsed == FVM_OK && mode != FVM_TEXT_HTML_PLAIN)
            {
                if (fvm_text_html_version(c) == FVM_TEXT_HTML_CURRENT_SIZE_VERSION)
                {
                    markup_size = field->current.size;
                }
                parsed = fvm_text_html_prepare(c, args[0], contents, html, kerning, mode,
                    static_cast<unsigned long>(markup_size));
            }
            if (parsed != FVM_OK)
            {
                return parsed;
            }
        }
        size_t size = fvm_string_size(contents), count = 0;
        if (size > FVM_TEXT_FIELD_MAX_BYTES || fvm_utf8_validate(contents.string, size, &count) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (count > FVM_TEXT_FIELD_MAX_SCALARS)
        {
            return FVM_UNSUPPORTED;
        }
        /* Loaded assignment of identical content preserves both current formatting and layout.
         * Compare counted bytes so a different suffix after NUL still performs a real edit. */
        if (!html && c->swf_loaded && size == field->text_size && !std::memcmp(contents.string, field->text, size))
        {
            fvm_value_undefined(out);
            return FVM_OK;
        }
        Style next = field->future;
        if (html)
        {
            next.size = markup_size;
        }
        if (html && (!c->swf_loaded || c->swf_info.version >= FVM_TEXT_HTML_KERNING_MIN_VERSION))
        {
            next.kerning = kerning;
        }


        PreparedGeometry geometry(*field);
        geometry.html = html;
        FVM_Result result = prepare_field_geometry(c, next, contents.string, size, geometry);
        if (result != FVM_OK)
        {
            return result;
        }


        GeometryNotification notification(c, self);
        result = notification.prepare(geometry, next, contents.string, size);
        if (result != FVM_OK)
        {
            return result;
        }
        const fvm_detail::string markup(FVM_TEXT_HTML_STATE);
        if (html)
        {
            FVM_Value value;
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_OBJECT;
            value.object = html;
            self->properties[markup] = value;
        }
        else
        {
            self->properties.erase(markup);
        }
        field->current.swap(next);
        field->text = contents.string;
        field->text_size = size;
        fvm_value_undefined(out);
        result = notification.commit(geometry);
        return result == FVM_OK ? fvm_textfield_push(c, self) : result;
    }
    else if (std::strcmp(name, "multiline") == 0 || std::strcmp(name, "wordWrap") == 0)
    {
        if (args[0].type != FVM_VALUE_BOOLEAN)
        {
            return FVM_UNSUPPORTED;
        }


        PreparedGeometry geometry(*field);
        if (std::strcmp(name, "multiline") == 0)
        {
            geometry.multiline = args[0].boolean != 0;
        }
        else
        {
            geometry.wrap = args[0].boolean != 0;
        }
        FVM_Result result = prepare_field_geometry(c, field->current, field->text, field->text_size, geometry);
        if (result != FVM_OK)
        {
            return result;
        }


        GeometryNotification notification(c, self);
        FVM_Result notify_result = notification.prepare(geometry);
        if (notify_result != FVM_OK)
        {
            return notify_result;
        }
        fvm_value_undefined(out);
        return notification.commit(geometry);
    }
    else if (std::strcmp(name, "autoSize") == 0)
    {
        bool automatic;
        if (args[0].type == FVM_VALUE_BOOLEAN)
        {
            automatic = args[0].boolean != 0;
        }
        else if (style_keyword(args[0], "left") || style_keyword(args[0], "center") || style_keyword(args[0], "right"))
        {
            automatic = true;
        }
        else if (style_keyword(args[0], "none"))
        {
            automatic = false;
        }
        else
        {
            return FVM_UNSUPPORTED;
        }


        PreparedGeometry geometry(*field);
        geometry.automatic = automatic;
        geometry.anchor = style_keyword(args[0], "right")    ? FVM_TEXT_ANCHOR_RIGHT
                          : style_keyword(args[0], "center") ? FVM_TEXT_ANCHOR_CENTER
                                                             : FVM_TEXT_ANCHOR_LEFT;
        if (automatic)
        {
            FVM_Result result = prepare_field_geometry(c, field->current, field->text, field->text_size, geometry);
            if (result != FVM_OK)
            {
                return result;
            }
        }


        GeometryNotification notification(c, self);
        FVM_Result notify_result = notification.prepare(geometry);
        if (notify_result != FVM_OK)
        {
            return notify_result;
        }
        fvm_value_undefined(out);
        return notification.commit(geometry);
    }
    else
    {
        double d;
        FVM_Result result = number(c, args[0], d);
        if (result != FVM_OK)
        {
            return result;
        }
        if (std::strcmp(name, "_x") == 0 || std::strcmp(name, "_y") == 0)
        {
            if (!finite_range(d, -FVM_TEXT_FIELD_MAX_POSITION, FVM_TEXT_FIELD_MAX_POSITION))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (std::strcmp(name, "_x") == 0)
            {
                field->x = d;
            }
            else
            {
                field->y = d;
            }
        }
        else if (std::strcmp(name, "textColor") == 0)
        {
            if (!finite_range(d, 0, 16777215) || d != std::floor(d))
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Object *ranges = 0;
            const FVM_TextHTMLRun inherited = {0, field->text_size, FVM_TEXT_HTML_DEFAULT_RGB,
                FVM_TEXT_UNDERLINE_INHERIT, 0, fvm_detail::string(), 0};
            result = fvm_text_range_paint(c, self, field->text_size, 0, field->text_size,
                inherited, FVM_TEXT_PAINT_COLOR, ranges);
            if (result != FVM_OK)
            {
                return result;
            }
            fvm_text_range_publish(self, ranges);
            field->current.color = field->future.color = (unsigned long)d;
        }
        else
        {
            if (!finite_range(d, 0, FVM_TEXT_FIELD_MAX_EXTENT))
            {
                return FVM_INVALID_ARGUMENT;
            }


            PreparedGeometry geometry(*field);
            if (field->auto_size_left && (std::strcmp(name, "_width") != 0 || !field->wrap))
            {
                return FVM_UNSUPPORTED;
            }
            if (std::strcmp(name, "_width") == 0)
            {
                geometry.width = d;
            }
            else
            {
                geometry.height = d;
            }
            result = prepare_field_geometry(c, field->current, field->text, field->text_size, geometry);
            if (result != FVM_OK)
            {
                return result;
            }


            GeometryNotification notification(c, self);
            result = notification.prepare(geometry);
            if (result != FVM_OK)
            {
                return result;
            }
            fvm_value_undefined(out);
            return notification.commit(geometry);
        }
    }
    fvm_value_undefined(out);
    return FVM_OK;
}
} // namespace


/* Map a native text callback to its stable serialization identifier. */
unsigned long fvm_text_callback_id(FVM_NativeFunction callback)
{
    if (callback == fvm_textfield_add_listener)
    {
        return FVM_TEXT_LISTENER_CALLBACK_ADD;
    }
    if (callback == fvm_textfield_remove_listener)
    {
        return FVM_TEXT_LISTENER_CALLBACK_REMOVE;
    }
    if (callback == field_scalar_count)
    {
        return FVM_TEXT_CALLBACK_SCALAR_COUNT;
    }
    if (callback == field_selection_preview)
    {
        return FVM_TEXT_CALLBACK_SELECTION_PREVIEW;
    }
    if (callback == fvm_textfield_replace_selection)
    {
        return FVM_TEXT_CALLBACK_REPLACE_SELECTION;
    }
    if (callback == field_view_line_capacity)
    {
        return FVM_TEXT_CALLBACK_VIEW_LINE_CAPACITY;
    }
    if (callback == field_caret_x)
    {
        return FVM_TEXT_CALLBACK_CARET_X;
    }
    if (callback == format_constructor)
    {
        return 206;
    }
    if (callback == get_extent)
    {
        return 200;
    }
    if (callback == field_method)
    {
        return 201;
    }
    if (callback == field_get)
    {
        return 202;
    }
    if (callback == field_set)
    {
        return 203;
    }
    if (callback == replace_text)
    {
        return 204;
    }
    if (callback == unsupported)
    {
        return 205;
    }
    return 0;
}


/* Restore a native text callback from its stable serialization identifier. */
FVM_NativeFunction fvm_text_callback_from_id(unsigned long id)
{
    if (id == FVM_TEXT_LISTENER_CALLBACK_ADD)
    {
        return fvm_textfield_add_listener;
    }
    if (id == FVM_TEXT_LISTENER_CALLBACK_REMOVE)
    {
        return fvm_textfield_remove_listener;
    }
    if (id == FVM_TEXT_CALLBACK_SCALAR_COUNT)
    {
        return field_scalar_count;
    }
    if (id == FVM_TEXT_CALLBACK_SELECTION_PREVIEW)
    {
        return field_selection_preview;
    }
    if (id == FVM_TEXT_CALLBACK_REPLACE_SELECTION)
    {
        return fvm_textfield_replace_selection;
    }
    if (id == FVM_TEXT_CALLBACK_VIEW_LINE_CAPACITY)
    {
        return field_view_line_capacity;
    }
    if (id == FVM_TEXT_CALLBACK_CARET_X)
    {
        return field_caret_x;
    }
    if (id == 206)
    {
        return format_constructor;
    }
    if (id == 200)
    {
        return get_extent;
    }
    if (id == 201)
    {
        return field_method;
    }
    if (id == 202)
    {
        return field_get;
    }
    if (id == 203)
    {
        return field_set;
    }
    if (id == 204)
    {
        return replace_text;
    }
    if (id == 205)
    {
        return unsupported;
    }
    return 0;
}


/* Compute and return standard text install. */
extern "C" FVM_Result fvm_standard_text_install(FVM_Context *c)
{ /* [GC:] Учитываем флаг активной сборки и предотвращаем повторный вход. */
    if (!c || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (c->standard_text_library)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_Value format, field;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator ctor =
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            c->constructors.find("TextFormat");
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (fvm_get_global(c, "TextFormat", &format) != FVM_OK || format.type != FVM_VALUE_OBJECT ||
            /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            format.object->resource_kind != TEXT_FORMAT_CLASS ||
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            fvm_get_global(c, "TextField", &field) != FVM_OK || field.type != FVM_VALUE_OBJECT ||
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            field.object->resource_kind != TEXT_FIELD_CLASS || ctor == c->constructors.end() ||
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            ctor->second.callback != format_constructor || ctor->second.root != format.object)
        { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OK;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    const char *names[] = {"TextFormat", "TextField"};
    for (size_t i = 0; i < 2; ++i)
    {
        if (c->global->properties.find(names[i]) != c->global->properties.end() ||
            c->global->accessors.find(names[i]) != c->global->accessors.end() ||
            c->constructors.find(names[i]) != c->constructors.end() ||
            c->functions.find(names[i]) != c->functions.end() ||
            c->script_functions.find(names[i]) != c->script_functions.end() ||
            c->stack_functions.find(names[i]) != c->stack_functions.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_detail::map<fvm_detail::string, FVM_Value> globals = c->global->properties;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_detail::map<fvm_detail::string, FVM_NativeEntry> constructors = c->constructors;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_Object *classes[2], *prototypes[2];
        /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
        for (size_t i = 0; i < 2; ++i)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Result result = fvm_object_create(c, &classes[i]);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return result;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            result = fvm_object_create(c, &prototypes[i]);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return result;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            classes[i]->resource_kind = i == 0 ? TEXT_FORMAT_CLASS : TEXT_FIELD_CLASS;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Value v;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            object_value(&v, prototypes[i]);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            classes[i]->properties["prototype"] = v;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            classes[i]->attributes["prototype"] = 3;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            object_value(&v, classes[i]);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            prototypes[i]->properties["constructor"] = v;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            prototypes[i]->attributes["constructor"] = 1;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            globals[names[i]] = v;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_NativeEntry ctor;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        ctor.callback = format_constructor;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        ctor.userdata = classes[0];
        /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
        ctor.root = classes[0];
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        constructors["TextFormat"] = ctor;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        classes[0]->constructable = ctor;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        classes[0]->invocable = ctor;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_NativeEntry field_constructor;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        field_constructor.callback = unsupported;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        classes[1]->invocable = field_constructor;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        classes[1]->constructable = field_constructor;
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (c->standard_library)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Value function, object;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Result result = fvm_get_global(c, "Function", &function);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (result == FVM_OK)
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                result = fvm_get_global(c, "Object", &object);
            }
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return result;
            }
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (function.type != FVM_VALUE_OBJECT || object.type != FVM_VALUE_OBJECT)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Value function_proto, object_proto;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            result = fvm_object_get(c, function.object, "prototype", &function_proto);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (result == FVM_OK)
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                result = fvm_object_get(c, object.object, "prototype", &object_proto);
            }
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (result != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return result;
            }
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (function_proto.type != FVM_VALUE_OBJECT || object_proto.type != FVM_VALUE_OBJECT)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return FVM_INVALID_ARGUMENT;
            }
            /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            for (size_t i = 0; i < 2; ++i)
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                classes[i]->prototype = function_proto.object;
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                prototypes[i]->prototype = object_proto.object;
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                classes[i]->attributes["prototype"] = 3;
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                prototypes[i]->attributes["constructor"] = 1;
                /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
            }
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        c->global->properties.swap(globals);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        c->constructors.swap(constructors);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        c->standard_text_library = true;
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OK;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Register an independently owned face in one family/style slot, transactionally. */
extern "C" FVM_Result fvm_standard_text_register_font_variant(
    FVM_Context *c, const char *name, unsigned int variant, const void *bytes, size_t size, long index)
{ /* [GC:] Context-owned sources cannot change during teardown or collection. */
    if (!c || !name || !*name || std::strlen(name) > FVM_TEXT_FONT_MAX_NAME || (variant & ~FVM_TEXT_FONT_VARIANTS) ||
        c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (index < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        const fvm_detail::string key = font_source_key(name, std::strlen(name), variant);
        return fvm_text_register_source(c, key, variant ? 0 : name, bytes, size, index);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Preserve the original API as registration of the regular family slot. */
extern "C" FVM_Result
fvm_standard_text_register_font(FVM_Context *c, const char *name, const void *bytes, size_t size, long index)
{
    return fvm_standard_text_register_font_variant(c, name, FVM_TEXT_FONT_REGULAR, bytes, size, index);
}


/* [GC:] EN: Publish a live TextField using the device or private outline slot.
 * RU: Опубликовать живой TextField с системным или встроенным шрифтом. */
static FVM_Result create_field(FVM_Context *c, const char *font_name, const fvm_detail::string *key,
    unsigned int variant, double width, double height, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    /* [GC:] Учитываем фазу освобождения ресурсов сборщиком. */
    if (!c || !c->standard_text_library || c->destroying || c->gc_releasing ||
        !finite_range(width, 0, FVM_TEXT_FIELD_MAX_EXTENT) || !finite_range(height, 0, FVM_TEXT_FIELD_MAX_EXTENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Field *field = 0;
    try
    {
        field = new Field;
        field->current.font = font_name ? font_name : c->default_font.c_str();
        field->current.source_key = key ? *key : field->current.font;
        field->current.variant = variant;
        field->future = field->current;
        field->width = width;
        field->height = height;
        FontOwner font;
        FVM_Result result = open_font(c, field->current, &font.font);
        if (result != FVM_OK)
        {
            delete field;
            return result;
        }
        FVM_Object *object = 0;
        result = fvm_object_create(c, &object);
        if (result != FVM_OK)
        {
            delete field;
            return result;
        }
        object->resource_kind = TEXT_FIELD;
        object->resource = field;
        object->release_resource = release_field;
        field->owner = object;
        field = 0; /* The GC-owned object now owns all native resources. */
        FVM_Value klass, prototype;
        result = fvm_get_global(c, "TextField", &klass);
        if (result != FVM_OK || klass.type != FVM_VALUE_OBJECT || klass.object->resource_kind != TEXT_FIELD_CLASS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = fvm_object_get(c, klass.object, "prototype", &prototype);
        if (result != FVM_OK || prototype.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        object->prototype = prototype.object;
        const char *names[] = {"text",
                               "multiline",
                               "wordWrap",
                               "_width",
                               "_height",
                               "textColor",
                               "autoSize",
                               "_x",
                               "_y",
                               "length",
                               "textWidth",
                               "textHeight"};
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            result = fvm_object_define_accessor_rooted(c,
                                                       object,
                                                       names[i],
                                                       field_get,
                                                       i < FVM_TEXT_FIELD_WRITABLE_PROPERTIES ? field_set : 0,
                                                       (void *)names[i],
                                                       0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const char *methods[] = {"getTextFormat", "getNewTextFormat", "setTextFormat", "setNewTextFormat"};
        for (size_t i = 0; i < 4; ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = field_method;
            entry.userdata = (void *)methods[i];
            object->methods[methods[i]] = entry;
        }
        FVM_NativeEntry replace;
        replace.callback = replace_text;
        object->methods["replaceText"] = replace;
        FVM_NativeEntry preview;
        preview.callback = field_scalar_count;
        object->methods["getScalarCount"] = preview;
        preview.callback = field_selection_preview;
        object->methods["setSelectionPreview"] = preview;
        preview.callback = field_view_line_capacity;
        object->methods["getViewLineCapacity"] = preview;
        preview.callback = field_caret_x;
        object->methods["getCaretX"] = preview;
        const char *scroll_names[] = {"scroll", "hscroll", "maxscroll", "maxhscroll", "bottomScroll"};
        for (size_t i = 0; i < sizeof(scroll_names) / sizeof(scroll_names[0]); ++i)
        {
            result = fvm_object_define_accessor_rooted(c,
                                                       object,
                                                       scroll_names[i],
                                                       field_get,
                                                       i < FVM_TEXT_FIELD_SCROLL_WRITABLE_COUNT ? field_set : 0,
                                                       (void *)scroll_names[i],
                                                       0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        result = fvm_object_define_accessor_rooted(c, object, "htmlText", field_get, field_set,
            (void *)"htmlText", 0);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value property;
        fvm_value_string(&property, "dynamic");
        object->properties["type"] = property;
        const char *switches[] = {"html", "border", "background"};
        fvm_value_boolean(&property, 0);
        for (size_t i = 0; i < sizeof(switches) / sizeof(switches[0]); ++i)
        {
            object->properties[switches[i]] = property;
        }
        fvm_value_boolean(&property, 1);
        object->properties["selectable"] = property;
        object->properties["_visible"] = property;
        fvm_value_number(&property, 100);
        object->properties["_alpha"] = property;
        fvm_value_number(&property, 0);
        object->properties["maxChars"] = property;
        object->properties["borderColor"] = property;
        fvm_value_number(&property, 0xffffff);
        object->properties["backgroundColor"] = property;
        fvm_value_string(&property, "");
        object->properties["variable"] = property;
        const char *input_policy[] = {"password", "restrict", "embedFonts", "condenseWhite"};
        for (size_t i = 0; i < sizeof(input_policy) / sizeof(input_policy[0]); ++i)
        {
            result = fvm_object_define_accessor_rooted(c, object, input_policy[i], field_get, field_set,
                (void *)input_policy[i], 0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const char *unimplemented[] = {"antiAliasType", "gridFitType",
                                       "sharpness", "thickness", "filters"};
        for (size_t i = 0; i < sizeof(unimplemented) / sizeof(unimplemented[0]); ++i)
        {
            if (!std::strcmp(unimplemented[i], "filters") && fvm_clip_filters_install_textfield(c, object))
            {
                continue;
            }
            result = fvm_object_define_accessor_rooted(c, object, unimplemented[i], unsupported, unsupported, 0, 0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        FVM_NativeEntry listener;
        listener.callback = fvm_textfield_add_listener;
        object->methods["addListener"] = listener;
        listener.callback = fvm_textfield_remove_listener;
        object->methods["removeListener"] = listener;
        FVM_NativeEntry selection;
        selection.callback = fvm_textfield_replace_selection;
        object->methods["replaceSel"] = selection;
        const char *scene_methods[] = {"removeTextField", "getDepth"};
        for (size_t i = 0; i < sizeof(scene_methods) / sizeof(scene_methods[0]); ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = field_method;
            entry.userdata = (void *)scene_methods[i];
            object->methods[scene_methods[i]] = entry;
        }
        *out = object;
        return FVM_OK;
    }
    catch (...)
    {
        delete field;
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Create a device-font field using the caller's registered family.
 * RU: Создать поле с системным шрифтом зарегистрированного семейства. */
extern "C" FVM_Result
fvm_textfield_create(FVM_Context *c, const char *font_name, double width, double height, FVM_Object **out)
{
    return create_field(c, font_name, 0, FVM_TEXT_FONT_REGULAR, width, height, out);
}


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Result fvm_textfield_create_scoped(FVM_Context *context, FVM_Object *clip_state, double width, double height,
    FVM_Object **out)
{
    FVM_Object *catalog = fvm_text_clip_catalog(clip_state);
    if (!context || !out || !finite_range(width, 0, FVM_TEXT_FIELD_MAX_EXTENT) ||
        !finite_range(height, 0, FVM_TEXT_FIELD_MAX_EXTENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    /* A device-font movie can create its first field without an authored font catalog. */
    FVM_Result result = catalog || !context->standard_text_library ? fvm_standard_text_install(context) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *field = 0;
    if (catalog && context->default_font.empty())
    {
#if defined(MAC)
        const fvm_detail::string family("Times");
#else
        const fvm_detail::string family("Times New Roman");
#endif
        fvm_detail::string key;
        result = fvm_text_resolve_outline(context, catalog, family, FVM_TEXT_FONT_REGULAR, true, key);
        if (result == FVM_OK)
        {
            result = create_field(context, family.c_str(), &key, FVM_TEXT_FONT_REGULAR, width, height, &field);
        }
    }
    else
    {
        result = fvm_textfield_create(context, 0, width, height, &field);
    }
    if (result == FVM_OK)
    {
        fvm_text_bind_catalog(field, clip_state, false);
        Field &data = *static_cast<Field *>(field->resource);
        data.current.leading = data.future.leading = 0;
        *out = field;
    }
    return result;
}


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Result fvm_textfield_create_embedded(FVM_Context *context, FVM_Object *face, double width, double height,
    FVM_Object **out)
{
    if (!context || !out || !finite_range(width, 0, FVM_TEXT_FIELD_MAX_EXTENT) ||
        !finite_range(height, 0, FVM_TEXT_FIELD_MAX_EXTENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    fvm_detail::string family, key;
    unsigned int variant = 0;
    FVM_Result result = fvm_text_open_outline_template(context, face, family, variant, key);
    FVM_Object *field = 0;
    if (result == FVM_OK)
    {
        result = create_field(context, family.c_str(), &key, variant, width, height, &field);
    }
    if (result == FVM_OK)
    {
        FVM_Value source;
        object_value(&source, face);
        field->properties[FVM_TEXT_FIELD_EMBEDDED_KEY] = source;
        field->attributes[FVM_TEXT_FIELD_EMBEDDED_KEY] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        *out = field;
    }
    return result;
}


/* [GC:] Owner-only field query retains no managed references after returning copied scalars. */
extern "C" FVM_Result fvm_textfield_scroll_info(FVM_Context *context, FVM_Object *object, FVM_TextFieldScrollInfo *out)
{
    if (!context || !object || object->owner != context || object->resource_kind != TEXT_FIELD || !object->resource ||
        !out || out->struct_size != sizeof(*out) || context->destroying || context->gc_collecting ||
        context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        Field *field = (Field *)object->resource;
        FVM_TextFieldScrollInfo info;
        FVM_Result result = scroll_geometry(context, field, info);
        if (result != FVM_OK)
        {
            return result;
        }
        field->scroll = info.scroll;
        field->hscroll = info.hscroll;
        *out = info;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Unwrapped native layout has unlimited width; apply the field's gutter-relative
 * alignment once to both glyph outlines and underline bars. */
static double field_line_shift(const Field *field, const FVM_TextLayoutLine &line)
{
    double left = field->current.left_margin + field->current.block_indent;
    if (field->wrap && field->multiline)
    {
        return left;
    }
    double available =
        field->width - FVM_TEXT_FIELD_GUTTER - left - field->current.right_margin - line.advance - line.x;
    if (available <= 0)
    {
        return left;
    }
    if (field->current.alignment == FVM_TEXT_ALIGN_CENTER)
    {
        return left + available / 2;
    }
    return left + (field->current.alignment == FVM_TEXT_ALIGN_RIGHT ? available : 0);
}


#include "text_display.inc"

namespace
{
const char *field_selectors[] = {"getTextFormat",
                                 "getNewTextFormat",
                                 "setTextFormat",
                                 "setNewTextFormat",
                                 "text",
                                 "multiline",
                                 "wordWrap",
                                 "_width",
                                 "_height",
                                 "textColor",
                                 "autoSize",
                                 "_x",
                                 "_y",
                                 "length",
                                 "textWidth",
                                 "textHeight",
                                 "scroll",
                                 "hscroll",
                                 "maxscroll",
                                 "maxhscroll",
                                 "bottomScroll",
                                 "htmlText",
                                 "password",
                                 "restrict",
                                 "embedFonts",
                                 "condenseWhite",
                                 "getDepth",
                                 "removeTextField"};


/* Capture snapshot of style. */
void snapshot_style(FVM_Context *context, const Style &style, FVM_TextStyleState &out)
{

    /* Computation / Вычисление и обновление состояния. */
    out.font = style.font;
    out.size = style.size;
    out.leading = style.leading;
    out.letter_spacing = style.letter_spacing;
    out.tab_stops = style.tab_stops;
    out.indent = style.indent;
    out.left_margin = style.left_margin;
    out.right_margin = style.right_margin;
    out.block_indent = style.block_indent;
    out.color = style.color;
    out.alignment = (style.alignment == FVM_TEXT_ALIGN_JUSTIFY ? 0UL : (unsigned long)style.alignment) |
                    (style.alignment == FVM_TEXT_ALIGN_JUSTIFY ? FVM_TEXT_STYLE_JUSTIFY : 0UL) |
                    (style.kerning ? 0UL : FVM_TEXT_STYLE_NO_KERNING) |
                    (style.letter_spacing != 0 ? FVM_TEXT_STYLE_HAS_SPACING : 0UL) |
                    (style.left_margin || style.right_margin || style.block_indent ? FVM_TEXT_STYLE_HAS_INSETS : 0UL) |
                    (style.indent != 0 ? FVM_TEXT_STYLE_HAS_INDENT : 0UL) |
                    (!style.tab_stops.empty() ? FVM_TEXT_STYLE_HAS_TABS : 0UL) |
                    (style.underline ? FVM_TEXT_STYLE_UNDERLINE : 0UL) |
                    (style.variant & FVM_TEXT_FONT_BOLD ? FVM_TEXT_STYLE_BOLD : 0UL) |
                    (style.variant & FVM_TEXT_FONT_ITALIC ? FVM_TEXT_STYLE_ITALIC : 0UL);
    out.source = *context->fonts.find(style.source_key)->second;
}


/* Restore style. */
FVM_Result restore_style(FVM_Context *context, const FVM_TextStyleState &src, Style &out)
{
    if (src.tab_stops.size() > FVM_TEXT_STYLE_MAX_TABS ||
        (!src.tab_stops.empty() != ((src.alignment & FVM_TEXT_STYLE_HAS_TABS) != 0)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < src.tab_stops.size(); ++i)
    {
        if (!finite_range(src.tab_stops[i], 0, FVM_TEXT_STYLE_MAX_TAB_STOP) ||
            src.tab_stops[i] != std::floor(src.tab_stops[i]) || (i && src.tab_stops[i] <= src.tab_stops[i - 1]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (!finite_range(src.indent, -FVM_TEXT_STYLE_MAX_INDENT, FVM_TEXT_STYLE_MAX_INDENT) ||
        src.indent != std::floor(src.indent) ||
        ((src.indent != 0) != ((src.alignment & FVM_TEXT_STYLE_HAS_INDENT) != 0)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (src.indent < 0 && ((context->swf_loaded && context->swf_info.version < FVM_TEXT_INDENT_NEGATIVE_MIN_VERSION) ||
                           src.left_margin + src.block_indent + src.indent < 0))
    {
        return FVM_UNSUPPORTED;
    }
    if (!finite_range(src.left_margin, 0, FVM_TEXT_STYLE_MAX_INSET) || src.left_margin != std::floor(src.left_margin) ||
        !finite_range(src.right_margin, 0, FVM_TEXT_STYLE_MAX_INSET) ||
        src.right_margin != std::floor(src.right_margin) ||
        !finite_range(src.block_indent, 0, FVM_TEXT_STYLE_MAX_INSET) ||
        src.block_indent != std::floor(src.block_indent) ||
        ((src.left_margin != 0 || src.right_margin != 0 || src.block_indent != 0) !=
         ((src.alignment & FVM_TEXT_STYLE_HAS_INSETS) != 0)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (src.font.empty() || src.font.size() > FVM_TEXT_FONT_MAX_NAME ||
        std::memchr(src.font.c_str(), 0, src.font.size()) || !finite_range(src.size, 1, 4096) ||
        !finite_range(src.leading, -4096, 4096) ||
        !finite_range(src.letter_spacing, -FVM_TEXT_STYLE_MAX_SPACING, FVM_TEXT_STYLE_MAX_SPACING) ||
        ((src.letter_spacing != 0) != ((src.alignment & FVM_TEXT_STYLE_HAS_SPACING) != 0)) || src.color > 16777215UL ||
        (src.alignment & ~FVM_TEXT_STYLE_FLAGS) > 2 ||
        ((src.alignment & FVM_TEXT_STYLE_JUSTIFY) && (src.alignment & ~FVM_TEXT_STYLE_FLAGS)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((src.alignment & FVM_TEXT_STYLE_JUSTIFY) && !justify_available(context))
    {
        return FVM_UNSUPPORTED;
    }
    unsigned int variant = (src.alignment & FVM_TEXT_STYLE_BOLD ? FVM_TEXT_FONT_BOLD : 0U) |
                           (src.alignment & FVM_TEXT_STYLE_ITALIC ? FVM_TEXT_FONT_ITALIC : 0U);
    fvm_detail::string key;
    if (src.source.index == FVM_TEXT_EMBEDDED_FACE_INDEX)
    {
        const FVM_Result result = fvm_text_register_embedded_source(context, src.font, variant,
            src.source.bytes.begin(), src.source.bytes.size(), key);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        key = font_source_key(src.font.c_str(), src.font.size(), variant);
        const fvm_detail::map<fvm_detail::string, FVM_FontSource *>::const_iterator existing = context->fonts.find(key);
        if (existing != context->fonts.end())
        {
            const FVM_FontSource &face = *existing->second;
            if (face.index != src.source.index || face.bytes.size() != src.source.bytes.size() ||
                (face.bytes.size() && std::memcmp(face.bytes.begin(), src.source.bytes.begin(), face.bytes.size())))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else
        {
            const FVM_Result result = fvm_standard_text_register_font_variant(
                context, src.font.c_str(), variant, src.source.bytes.begin(), src.source.bytes.size(), src.source.index);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }

    /* Computation / Вычисление и обновление состояния. */
    out.font = src.font;
    out.source_key = key;
    out.variant = variant;
    out.size = src.size;
    out.leading = src.leading;
    out.letter_spacing = src.letter_spacing;
    out.tab_stops = src.tab_stops;
    out.indent = src.indent;
    out.left_margin = src.left_margin;
    out.right_margin = src.right_margin;
    out.block_indent = src.block_indent;
    out.color = src.color;
    out.alignment = src.alignment & FVM_TEXT_STYLE_JUSTIFY ? FVM_TEXT_ALIGN_JUSTIFY
                                                           : (FVM_TextAlignment)(src.alignment & ~FVM_TEXT_STYLE_FLAGS);
    out.underline = (src.alignment & FVM_TEXT_STYLE_UNDERLINE) != 0;
    out.kerning = (src.alignment & FVM_TEXT_STYLE_NO_KERNING) == 0;
    return FVM_OK;
}
} // namespace


/* Compute and return text callback selector. */
const char *fvm_text_callback_selector(FVM_NativeFunction callback, void *userdata)
{
    unsigned long id = fvm_text_callback_id(callback);
    if (id < 201 || id > 203 || !userdata)
    {
        return 0;
    }
    const char *name = (const char *)userdata;
    for (size_t i = 0; i < sizeof(field_selectors) / sizeof(field_selectors[0]); ++i)
    {
        const bool method = i < FVM_TEXT_FIELD_METHOD_SELECTORS || !std::strcmp(field_selectors[i], "getDepth") ||
            !std::strcmp(field_selectors[i], "removeTextField");
        if (!std::strcmp(name, field_selectors[i]) && ((id == 201) == method) &&
            (id != 203 || !std::strcmp(name, "htmlText") || !std::strcmp(name, "password") ||
             !std::strcmp(name, "restrict") || !std::strcmp(name, "embedFonts") || !std::strcmp(name, "condenseWhite") ||
             i < FVM_TEXT_FIELD_WRITABLE_SELECTORS ||
             (i >= FVM_TEXT_FIELD_SCROLL_SELECTOR_FIRST &&
              i < FVM_TEXT_FIELD_SCROLL_SELECTOR_FIRST + FVM_TEXT_FIELD_SCROLL_WRITABLE_COUNT)))
        {
            return field_selectors[i];
        }
    }
    return 0;
}


/* Compute and return text callback userdata. */
void *fvm_text_callback_userdata(unsigned long id, const char *name)
{
    return (void *)fvm_text_callback_selector(fvm_text_callback_from_id(id), (void *)name);
}


/* [GC:] Upgrade only the rootless retired built-in geometry stubs. Host callbacks,
 * custom userdata and captured roots retain their original graph semantics. */
void fvm_textfield_upgrade_accessor(const char *name, FVM_AccessorEntry &entry)
{
    const char *scroll_names[] = {"scroll", "hscroll", "maxscroll", "maxhscroll", "bottomScroll"};
    for (size_t i = 0; name && i < sizeof(scroll_names) / sizeof(scroll_names[0]); ++i)
    {
        if (!std::strcmp(name, scroll_names[i]) && entry.getter == unsupported && entry.setter == unsupported &&
            !entry.userdata && !entry.root)
        {
            entry.getter = field_get;
            entry.setter = i < FVM_TEXT_FIELD_SCROLL_WRITABLE_COUNT ? field_set : 0;
            entry.userdata = (void *)scroll_names[i];
            return;
        }
    }
    if (name && (!std::strcmp(name, "autoSize") || !std::strcmp(name, "_x") || !std::strcmp(name, "_y") ||
                 !std::strcmp(name, "password") || !std::strcmp(name, "restrict") || !std::strcmp(name, "embedFonts") ||
                 !std::strcmp(name, "condenseWhite")) &&
        entry.getter == unsupported && entry.setter == unsupported && !entry.userdata && !entry.root)
    {
        entry.getter = field_get;
        entry.setter = field_set;
        entry.userdata = fvm_text_callback_userdata(fvm_text_callback_id(field_get), name);
    }
}


/* [GC:] EN/RU: See text_state.hpp. / См. text_state.hpp. */
bool fvm_textfield_upgrade_scene_method(const char *name, FVM_NativeEntry &entry)
{
    if (!name || entry.callback != unsupported || entry.userdata || entry.root || entry.collector_entry ||
        (std::strcmp(name, "getDepth") && std::strcmp(name, "removeTextField")))
    {
        return false;
    }
    entry.callback = field_method;
    entry.userdata = fvm_text_callback_userdata(fvm_text_callback_id(field_method), name);
    return true;
}


/* [GC:] EN/RU: See text_state.hpp. / См. text_state.hpp. */
bool fvm_textfield_upgrade_filters(FVM_Context *context, FVM_Object *object, const char *name,
    const FVM_AccessorEntry &entry)
{
    return name && !std::strcmp(name, "filters") && entry.getter == unsupported && entry.setter == unsupported &&
        !entry.root && !entry.userdata && fvm_clip_filters_install_textfield(context, object);
}


/* [GC:] Retain native TextField text only when its owning managed object is reachable. */
const char *fvm_textfield_string_root(const FVM_Object *object)
{ /* [GC:] Other native kinds and released fields do not own context text buffers. */
    return object && object->resource_kind == TEXT_FIELD && object->resource ? ((Field *)object->resource)->text : 0;
}


/* Capture snapshot of textfield size. */
size_t fvm_textfield_snapshot_size(FVM_Object *object)
{
    Field *field = (Field *)object->resource;
    if (!field)
    {
        return (size_t)-1;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Context *context = object->owner;
    fvm_detail::map<fvm_detail::string, FVM_FontSource *>::iterator a = context->fonts.find(field->current.source_key);
    fvm_detail::map<fvm_detail::string, FVM_FontSource *>::iterator b = context->fonts.find(field->future.source_key);
    if (a == context->fonts.end() || b == context->fonts.end())
    {
        return (size_t)-1;
    }
    return FVM_TEXT_FIELD_SNAPSHOT_OVERHEAD +
           FVM_TEXT_STYLE_TAB_WIRE_HEADER *
               ((field->current.tab_stops.empty() ? 0 : 1) + (field->future.tab_stops.empty() ? 0 : 1)) +
           FVM_TEXT_STYLE_TAB_WIRE_BYTES * (field->current.tab_stops.size() + field->future.tab_stops.size()) +
           field->text_size + field->current.font.size() + field->future.font.size() + a->second->bytes.size() +
           b->second->bytes.size();
}


/* Capture snapshot of textfield. */
FVM_Result fvm_textfield_snapshot(FVM_Object *object, FVM_TextFieldState &out)
{
    Field *field = (Field *)object->resource;
    if (!field || fvm_textfield_snapshot_size(object) == (size_t)-1)
    {
        return FVM_UNSUPPORTED;
    }

    FVM_TextFieldScrollInfo info;
    info.scroll = field->scroll;
    info.hscroll = field->hscroll;
    if (field->scroll != 1 || field->hscroll != 0)
    {
        FVM_Result result = scroll_geometry(object->owner, field, info);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    /* Computation / Вычисление и обновление состояния. */
    snapshot_style(object->owner, field->current, out.current);
    snapshot_style(object->owner, field->future, out.future);
    out.text = fvm_detail::string(field->text, field->text_size);
    out.width = field->width;
    out.height = field->height;
    out.multiline = field->multiline;
    out.wrap = field->wrap;
    out.auto_size_left = field->auto_size_left;
    out.x = field->x;
    out.y = field->y;
    out.anchor = field->auto_size_left ? field->anchor : FVM_TEXT_ANCHOR_LEFT;
    out.scroll = info.scroll;
    out.hscroll = info.hscroll;
    return FVM_OK;
}


/* Restore textfield. */
FVM_Result fvm_textfield_restore(FVM_Context *context, FVM_Object *object, const FVM_TextFieldState &state, bool password)
{
    if (!context->standard_text_library)
    {
        return FVM_UNSUPPORTED;
    }
    size_t scalar_count = 0;
    /* Validate the same storage envelope as editing before allocating native state or fonts. */
    if (!finite_range(state.scroll, 1, FVM_TEXT_FIELD_MAX_SCROLL_LINES) || state.scroll != std::floor(state.scroll) ||
        !finite_range(state.hscroll, 0, FVM_TEXT_FIELD_MAX_SCROLL_PIXELS) ||
        state.hscroll != std::floor(state.hscroll) || !finite_range(state.width, 0, FVM_TEXT_FIELD_MAX_EXTENT) ||
        !finite_range(state.height, 0, FVM_TEXT_FIELD_MAX_EXTENT) ||
        !finite_range(state.x, -FVM_TEXT_FIELD_MAX_POSITION, FVM_TEXT_FIELD_MAX_POSITION) ||
        !finite_range(state.y, -FVM_TEXT_FIELD_MAX_POSITION, FVM_TEXT_FIELD_MAX_POSITION) ||
        state.anchor > FVM_TEXT_ANCHOR_RIGHT || (!state.auto_size_left && state.anchor != FVM_TEXT_ANCHOR_LEFT) ||
        state.text.size() > FVM_TEXT_FIELD_MAX_BYTES ||
        fvm_utf8_validate(state.text.c_str(), state.text.size(), &scalar_count) != FVM_UTF8_OK ||
        scalar_count > FVM_TEXT_FIELD_MAX_SCALARS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Field *field = new Field;
    field->owner = object;
    try
    {
        FVM_Result result = restore_style(context, state.current, field->current);
        if (result == FVM_OK)
        {
            result = restore_style(context, state.future, field->future);
        }
        if (result != FVM_OK)
        {
            delete field;
            return result;
        }
        /* Validate metrics as a normal field edit does, then discard layout caches. */
        Style *styles[] = {&field->current, &field->future};
        for (size_t i = 0; i < 2; ++i)
        {
            FontOwner font;
            result = open_font(context, *styles[i], &font.font);
            if (result != FVM_OK)
            {
                delete field;
                return result;
            }
            if (styles[i]->underline)
            {
                FVM_FontUnderlineMetrics underline;
                result = fvm_font_underline_metrics(font.font, &underline);
                if (result != FVM_OK)
                {
                    delete field;
                    return result;
                }
            }
            FVM_FontMetrics metrics;
            result = fvm_font_metrics(font.font, &metrics);
            if (result != FVM_OK ||
                !finite_range(metrics.ascent + metrics.descent + styles[i]->leading, 1.0 / 64, 1000000))
            {
                delete field;
                return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
            }
        }
        /* Restore uses the same tracked-current admission as ordinary edits,
         * before retaining text bytes or attaching any field to the receiver. */
        field->width = state.width;
        field->height = state.height;
        field->multiline = state.multiline;
        field->password = password;
        field->wrap = state.wrap;
        field->auto_size_left = state.auto_size_left;
        field->x = state.x;
        field->y = state.y;
        field->anchor = state.anchor;


        PreparedGeometry geometry(*field);
        /* Serialized dimensions are already anchored. Validate/rebuild the local
         * layout without moving the stored origin, including tolerated subpixels. */
        geometry.anchor = FVM_TEXT_ANCHOR_LEFT;
        result = prepare_field_geometry(context, field->current, state.text.c_str(), state.text.size(), geometry);
        if (result != FVM_OK)
        {
            delete field;
            return result;
        }
        if (state.auto_size_left && (std::fabs(geometry.width - state.width) > FVM_TEXT_FIELD_GEOMETRY_TOLERANCE ||
                                     std::fabs(geometry.height - state.height) > FVM_TEXT_FIELD_GEOMETRY_TOLERANCE))
        {
            delete field;
            return FVM_INVALID_ARGUMENT;
        }
        field->scroll = (unsigned long)state.scroll;
        field->hscroll = (unsigned long)state.hscroll;
        if (field->scroll != 1 || field->hscroll != 0)
        { /* Borrow only the temporary state while checking geometry before publication. */
            field->text = state.text.c_str();
            field->text_size = state.text.size();
            FVM_TextFieldScrollInfo info;
            result = scroll_geometry(context, field, info);
            if (result != FVM_OK || info.scroll != field->scroll || info.hscroll != field->hscroll)
            {
                delete field;
                return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
            }
        }
        fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::iterator legacy_auto =
            object->accessors.find("autoSize");
        geometry.anchor = state.anchor; /* Publish the original policy after measurement. */
        fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::iterator legacy_x = object->accessors.find("_x");
        fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::iterator legacy_y = object->accessors.find("_y");
        char *text = new char[state.text.size() + 1];
        std::memcpy(text, state.text.c_str(), state.text.size() + 1);
        try
        {
            /* [GC:] Register owned bytes and their counted length together; failed insertion leaves
             * caller cleanup active. */
            fvm_context_adopt_string(context, text, state.text.size());
        }
        catch (...)
        {
            delete[] text;
            throw;
        }
        field->text = text;
        field->text_size = state.text.size();
        geometry.commit(*field);
        if (legacy_auto != object->accessors.end())
        {
            fvm_textfield_upgrade_accessor("autoSize", legacy_auto->second);
        }
        if (legacy_x != object->accessors.end())
        {
            fvm_textfield_upgrade_accessor("_x", legacy_x->second);
        }
        if (legacy_y != object->accessors.end())
        {
            fvm_textfield_upgrade_accessor("_y", legacy_y->second);
        }
        object->resource = field;
        object->release_resource = release_field;
        return FVM_OK;
    }
    catch (...)
    {
        delete field;
        throw;
    }
}
