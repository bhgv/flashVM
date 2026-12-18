/* Copyright (c) 2026 bhgv
 * EN: Parse bounded TextField HTML and retain UTF-8 size, color and underline spans.
 * RU: Разбор ограниченного HTML поля TextField с хранением размеров, цвета и подчёркивания.
 */
#ifndef FVM_TEXT_HTML_HPP
#define FVM_TEXT_HTML_HPP /* Guard text markup declarations. */
#include "../core/runtime.hpp"

#define FVM_TEXT_HTML_DEFAULT_RGB 0x1000000UL /* Use the field's current uniform ink. */
#define FVM_TEXT_HTML_MAX_NESTING 64U        /* Bound nested font color changes. */
#define FVM_TEXT_HTML_MAX_BYTES 65536U       /* Bound source markup before plain-text limits. */
#define FVM_TEXT_HTML_STATE "_html_state"    /* Managed original markup and ordered spans. */
#define FVM_TEXT_HTML_IMAGES "images"       /* Managed image descriptors in the HTML state. */
#define FVM_TEXT_HTML_IMAGE_SOURCE "src"    /* Original counted source URL or linkage name. */
#define FVM_TEXT_HTML_IMAGE_OBJECT "image"  /* Native instance or reentrant-construction sentinel. */
#define FVM_TEXT_HTML_IMAGE_WIDTH "width"   /* Requested width, or zero to use the media width. */
#define FVM_TEXT_HTML_IMAGE_HEIGHT "height" /* Requested height, or zero to use the media height. */
#define FVM_TEXT_HTML_IMAGE_HSPACE "hspace" /* Horizontal clearance, in pixels. */
#define FVM_TEXT_HTML_IMAGE_VSPACE "vspace" /* Vertical clearance, in pixels. */
#define FVM_TEXT_HTML_IMAGE_RIGHT "right"   /* True for a float against the right margin. */
#define FVM_TEXT_HTML_IMAGE_INFO "info"    /* LoaderInfo when the image loads an external asset. */
#define FVM_TEXT_HTML_IMAGE_INTRINSIC_WIDTH "intrinsicWidth"   /* Measured display symbol width. */
#define FVM_TEXT_HTML_IMAGE_INTRINSIC_HEIGHT "intrinsicHeight" /* Measured display symbol height. */
#define FVM_TEXT_HTML_CONDENSE "_html_condense" /* Managed Boolean condenseWhite setting. */
#define FVM_TEXT_HTML_STYLESHEET "_avm2StyleSheet" /* Managed StyleSheet used by AS3 markup parsing. */
#define FVM_TEXT_HTML_KERNING_MIN_VERSION 8U  /* FONT kerning attribute on authored SWF text. */
#define FVM_TEXT_HTML_TRIM_LEADING_MIN_VERSION 8U /* Condense leading whitespace in SWF 8. */
#define FVM_TEXT_HTML_MAX_SIZE 4096U        /* Largest size accepted from existing retained text spans. */
#define FVM_TEXT_HTML_FLASH_MAX_SIZE 127U   /* Legacy FONT size limit after parsing a signed decimal. */
#define FVM_TEXT_HTML_CURRENT_SIZE_VERSION 7U /* Flash 7 markup uses the field's current size. */
#define FVM_TEXT_HTML_SIZED "sized"         /* A layout override exists. Keep the saved graph key. */


/* EN: Select interpretation of htmlText and its whitespace rules.
 * RU: Выбор интерпретации htmlText и правил обработки пробелов. */
enum FVM_TextHTMLMode
{
    FVM_TEXT_HTML_PLAIN,          /* The HTML property is disabled for this SWF field. */
    FVM_TEXT_HTML_MARKUP,         /* Parse markup with literal whitespace. */
    FVM_TEXT_HTML_CONDENSE_SPANS, /* Condense each text node in the older SWF profile. */
    FVM_TEXT_HTML_CONDENSE_LINES  /* Condense across tags and omit leading line whitespace. */
};


/* EN: Select the line-break policy independently of markup whitespace processing.
 * RU: Выбрать правила разрывов строк независимо от обработки пробелов в разметке. */
enum FVM_TextHTMLBreaks
{
    FVM_TEXT_HTML_LEGACY_BREAKS,   /* Existing AVM1 block and break handling. */
    FVM_TEXT_HTML_AS3_SINGLELINE, /* Ignore markup-generated breaks in a single-line field. */
    FVM_TEXT_HTML_AS3_MULTILINE   /* Emit separators at breaks and paragraph/list ends. */
};


/* EN: Underline choice for a range of text, independent of the field default.
 * RU: Настройка подчёркивания диапазона независимо от формата всего поля. */
enum FVM_TextRangeUnderline
{
    FVM_TEXT_UNDERLINE_INHERIT, /* Use the field default. */
    FVM_TEXT_UNDERLINE_ON,      /* Explicitly underline the range. */
    FVM_TEXT_UNDERLINE_OFF      /* Suppress underlining within the range. */
};


/* EN: Fields supplied by a TextFormat paint update.
 * RU: Свойства оформления, переданные в изменении TextFormat. */
enum FVM_TextPaintChange
{
    FVM_TEXT_PAINT_COLOR = 1U,    /* The update supplies a color. */
    FVM_TEXT_PAINT_UNDERLINE = 2U, /* The update supplies an underline choice. */
    FVM_TEXT_PAINT_SIZE = 4U,      /* Whole-field format drops HTML size overrides. */
    FVM_TEXT_PAINT_FACE = 8U,      /* Whole-field format drops HTML face overrides. */
    FVM_TEXT_PAINT_BOLD = 16U,     /* Whole-field format drops the HTML bold bit. */
    FVM_TEXT_PAINT_ITALIC = 32U    /* Whole-field format drops the HTML italic bit. */
};


/* EN: One contiguous plain-text range with the active HTML paint style.
 * RU: Один диапазон открытого текста с действующим оформлением HTML. */
struct FVM_TextHTMLRun
{
    size_t first;       /* Inclusive UTF-8 byte boundary. */
    size_t last;        /* Exclusive UTF-8 byte boundary. */
    unsigned long rgb;  /* RGB24 or FVM_TEXT_HTML_DEFAULT_RGB. */
    FVM_TextRangeUnderline underline; /* Inherited or explicit underline. */
    unsigned long size; /* Absolute pixel size, zero to inherit. */
    fvm_detail::string face; /* Authored family, empty to inherit. */
    unsigned int variant; /* Bold and italic bits added by HTML nesting. */
};


/* EN: Retain a parsed HTML image and its placement attributes.
 * RU: Сохранить разобранное изображение HTML и атрибуты его размещения. */
struct FVM_TextHTMLImage
{
    fvm_detail::string id;     /* Case-sensitive authored identifier. */
    fvm_detail::string source; /* URL or linkage name, decoded from markup. */
    size_t byte;              /* Byte offset of the image marker in the plain text. */
    double width;             /* Requested width in pixels, or zero. */
    double height;            /* Requested height in pixels, or zero. */
    double hspace;            /* Horizontal clearance on each side. */
    double vspace;            /* Vertical clearance on each side. */
    bool right;               /* Whether to align against the right margin. */
};


struct FVM_TextLayoutImage;


/* EN: Collect sizes for resolved images in logical text order. The input state may be null.
 * RU: Собрать размеры готовых изображений в порядке текста. Допускается null в state. */
void fvm_text_html_layout_images(FVM_Object *state, fvm_detail::vector<FVM_TextLayoutImage> &images);


/* EN: Compare the layout-changing properties of two adjacent ranges.
 * RU: Сравнить влияющие на раскладку свойства соседних диапазонов. */
inline bool fvm_text_html_same_font(const FVM_TextHTMLRun &a, const FVM_TextHTMLRun &b)
{
    return a.size == b.size && a.face == b.face && a.variant == b.variant;
}


/* EN: Resolve a span's underline against the uniform field style.
 * RU: Вычислить подчёркивание диапазона с учётом общего формата поля. */
inline bool fvm_text_range_underlined(FVM_TextRangeUnderline style, bool inherited)
{
    return style == FVM_TEXT_UNDERLINE_INHERIT ? inherited : style == FVM_TEXT_UNDERLINE_ON;
}


/* EN: Parse markup to plain text and paint spans. Replace inherited kerning
 * only if all actual text has the same effective kerning setting.
 * RU: Разобрать разметку на текст и диапазоны оформления. Заменить
 * унаследованный кернинг, если он одинаков для всего текста. */
FVM_Result fvm_text_html_parse(const char *source, size_t size, fvm_detail::vector<char> &plain,
    fvm_detail::vector<FVM_TextHTMLRun> &runs, bool &kerning, FVM_TextHTMLMode mode,
    unsigned long base_size, FVM_TextHTMLBreaks breaks, const FVM_Object *sheet = 0,
    fvm_detail::vector<FVM_TextHTMLImage> *images = 0);


/* [GC:] EN: Read the field's whitespace switch and HTML mode on the context owner.
 * RU: Прочитать состояние пробелов и режим HTML поля в потоке владельца. */
bool fvm_text_html_condense(const FVM_Object *field);
FVM_Result fvm_text_html_mode(FVM_Context *, const FVM_Object *field, FVM_TextHTMLMode &mode);
/* EN: Report the caller's source version for markup policy.
 * RU: Получить версию исходника вызывающего кода для разбора разметки. */
unsigned int fvm_text_html_version(FVM_Context *);


/* [GC:] EN: Prepare counted plain text and managed HTML metadata before editing the field.
 * RU: Подготовить строку и управляемые параметры HTML до изменения поля. */
FVM_Result fvm_text_html_prepare(FVM_Context *, const FVM_Value &source, FVM_Value &plain, FVM_Object *&state,
    bool &kerning, FVM_TextHTMLMode mode, unsigned long base_size, FVM_TextHTMLBreaks breaks,
    const FVM_Object *sheet = 0);


/* [GC:] EN: Read validated paint runs from a field's managed HTML record.
 * RU: Прочитать проверенные диапазоны оформления из управляемой записи поля. */
FVM_Result fvm_text_html_runs(FVM_Object *field, size_t bytes, fvm_detail::vector<FVM_TextHTMLRun> &runs);


/* [GC:] EN: Read size overrides from the prepared HTML graph; null means none.
 * RU: Прочитать переопределения размера из подготовленного графа HTML. */
FVM_Result fvm_text_html_sized_runs(FVM_Context *, FVM_Object *state, size_t bytes,
    fvm_detail::vector<FVM_TextHTMLRun> &runs);


/* [GC:] EN: Read effective color, underline and size over [first,last) in a field
 * of bytes UTF-8 bytes. Modify the new format, using null for mixed values
 * and inheriting missing properties from the uniform field style.
 * RU: Прочитать действующий цвет, подчёркивание и размер [first,last) поля из
 * bytes байтов UTF-8. Обновить format, применяя null для разных значений
 * и наследуя отсутствующие свойства из общей настройки. */
FVM_Result fvm_text_html_format(FVM_Object *field, size_t bytes, size_t first, size_t last, unsigned long rgb,
    bool underline, double size, FVM_Object *format);


/* [GC:] EN: Stage the paint changes at UTF-8 bytes [first,last) in a field
 * of bytes bytes. Apply just the selected FVM_TextPaintChange bits from paint.
 * Set state to the new managed range graph, or null when no update is needed.
 * RU: Подготовить изменения оформления [first,last) поля длиной bytes байтов
 * UTF-8. Использовать только отмеченные свойства paint. Вернуть в state
 * новый управляемый граф диапазонов или null при отсутствии изменений. */
FVM_Result fvm_text_range_paint(FVM_Context *, FVM_Object *field, size_t bytes, size_t first, size_t last,
    const FVM_TextHTMLRun &paint, unsigned changes, FVM_Object *&state);


/* [GC:] EN: Publish the prepared ranges to field if state contains an update.
 * RU: Опубликовать подготовленные диапазоны поля, если state содержит изменение. */
void fvm_text_range_publish(FVM_Object *field, FVM_Object *state);


/* [GC:] EN: Stage paint ranges for a replacement, using supplied insertion runs when present.
 * RU: Подготовить диапазоны замены с переданным оформлением вставки при его наличии. */
FVM_Result fvm_text_html_replace(FVM_Context *, FVM_Object *field, size_t bytes,
    size_t first, size_t last, size_t inserted, FVM_Object *&state,
    const fvm_detail::vector<FVM_TextHTMLRun> *insert_runs = 0);


/* [GC:] EN: Return authored markup, or reconstruct escaped text and surviving styles.
 * RU: Вернуть исходную разметку либо восстановить экранированный текст и оформление. */
FVM_Result fvm_text_html_get(FVM_Context *, FVM_Object *field, const char *text, size_t size, bool underline,
    FVM_Value *out);


/* [GC:] EN: Copy counted bytes into the context's string heap.
 * RU: Скопировать строку заданной длины в кучу контекста. */
FVM_Result fvm_text_owned_bytes(FVM_Context *, const char *bytes, size_t size, FVM_Value &out);
#endif
