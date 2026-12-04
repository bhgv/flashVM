/* Copyright (c) 2026 bhgv
 * EN: Native template for a TextField authored on the SWF timeline.
 * RU: Шаблон TextField, заданного на шкале SWF.
 */
#ifndef FVM_SWF_EDIT_TEXT_HPP
#define FVM_SWF_EDIT_TEXT_HPP /* Guard the normalized authoring template. */
#include "flashvm/path.h"
#include "../details/string.hpp"
#include "import_assets.hpp"


/* EN: Own the initial contents and the layout values of a plain text field.
 * RU: Владеть начальным текстом и параметрами раскладки поля. */
struct FVM_SWFEditText
{
    unsigned int id;                 /* Dictionary ID used by placements. */
    unsigned int font_id;            /* Referenced local or imported family ID, zero for no reference. */
    unsigned int flags;              /* Packed DefineEditText flags in specification order. */
    unsigned int alignment;          /* Left, right, center or justify from the authored layout. */
    unsigned int max_chars;          /* Maximum accepted input length, zero for no authored cap. */
    unsigned int opacity;            /* Initial text alpha byte from the authored RGBA. */
    unsigned long rgb;               /* Initial RGB text color. */
    FVM_PathBounds bounds;           /* Local rectangle, in pixels. */
    double size;                     /* Initial font height in pixels. */
    double left_margin;              /* Inset from the left field edge. */
    double right_margin;             /* Inset from the right field edge. */
    double indent;                   /* First line paragraph indent. */
    double leading;                  /* Extra space between baselines, in pixels. */
    fvm_detail::string font;          /* Requested device family, or empty for the host default. */
    fvm_detail::string variable;    /* Authored AVM1 variable name, empty for an unbound field. */
    fvm_detail::string initial_text; /* Owned NUL-free initial value from the record. */


    /* EN: Prepare the defaults for fields omitted by the author.
     * RU: Подготовить значения для полей, опущенных автором. */
    FVM_SWFEditText() : id(0), font_id(0), flags(0), alignment(0), max_chars(0), opacity(255), rgb(0),
        size(12), left_margin(0), right_margin(0), indent(0), leading(0)
    {
        bounds.x_min = bounds.x_max = bounds.y_min = bounds.y_max = 0;
    }
};

struct FVM_SWFTextResources; /* Native-only prior font dictionary owned by the importer. */
struct FVM_SWFFont; /* Validated native font tables and outline paths. */


/* EN: Decode one bounded DefineEditText template using prior embedded font names.
 * RU: Разобрать ограниченный DefineEditText с именами ранее определённых шрифтов. */
FVM_Result fvm_swf_read_edit_text(const unsigned char *bytes, size_t size, unsigned int version,
    const FVM_SWFTextResources &resources, FVM_SWFEditText &out);


/* [GC:] EN: Retain a shared, immutable face in the same graph as the TextField templates.
 * RU: Сохранить общий неизменяемый шрифт в графе шаблонов TextField. */
FVM_Result fvm_swf_build_outline_face(FVM_Context *context, const FVM_SWFFont &font, FVM_Object **out);


/* [GC:] EN: Build a catalog of decoded and imported faces indexed by this SWF's
 * IDs. The owner can retain it independently of the source timelines.
 * RU: Собрать каталог разобранных и импортированных шрифтов по ID текущего
 * SWF. Владелец может удерживать его отдельно от исходных шкал. */
FVM_Result fvm_swf_build_font_catalog(FVM_Context *context, const FVM_SWFTextResources &resources,
    const fvm_detail::vector<fvm_swf::ImportedSymbol> &imports, FVM_Object **out);


/* [GC:] EN: Build a dictionary definition with an immutable template and optional font.
 * RU: Построить ресурс словаря с неизменяемым шаблоном и необязательным шрифтом. */
FVM_Result fvm_swf_build_edit_text(FVM_Context *context, const FVM_SWFEditText &text, FVM_Object *face,
    FVM_Object **out);
#endif
