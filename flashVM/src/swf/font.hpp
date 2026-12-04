/* Copyright (c) 2026 bhgv
 * EN: Track embedded glyph outlines while reading a single SWF dictionary.
 * RU: Хранение контуров встроенных глифов при разборе словаря SWF.
 */
#ifndef FVM_SWF_FONT_HPP
#define FVM_SWF_FONT_HPP /* Guard the temporary font dictionary. */
#include "edit_text.hpp"
#include "shape.hpp"
#include "text_tags.h"
#include "../details/hash_table.hpp"


/* EN: Move the second character horizontally by this adjustment to the first advance.
 * RU: Сдвинуть второй символ поправкой к шагу первого. */
struct FVM_SWFFontPair
{
    unsigned int left; /* First character code in the face. */
    unsigned int right; /* Second character code in the face. */
    long adjustment; /* Signed increment in the face's own font units. */
};


/* EN: Own the contours indexed by glyph number in one embedded font.
 * RU: Владеть контурами по номеру глифа в одном встроенном шрифте. */
struct FVM_SWFFont
{
    unsigned int id; /* Dictionary character ID. */
    unsigned int tag; /* Wire font generation, which determines the outline scale. */
    unsigned int flags; /* DefineFont2/3 layout and family style bits. */
    long ascent; /* Authored distance above the baseline in font units. */
    long descent; /* Authored distance below the baseline in font units. */
    long leading; /* Authored interline space in font units. */
    fvm_detail::string name; /* Counted font family from DefineFont2/3. */
    fvm_detail::vector<unsigned int> codes; /* Character code paired with each glyph. */
    fvm_detail::vector<long> advances; /* Optional signed advances in glyph order. */
    fvm_detail::vector<FVM_SWFFontPair> pairs; /* Optional adjustment table in source order. */
    fvm_detail::vector<fvm_detail::vector<FVM_PathCommand> > glyphs; /* Cached outlines in units divided by 20. */


    /* EN: Prepare an empty font for decoding. / RU: Подготовить пустой шрифт к разбору. */
    FVM_SWFFont() : id(0), tag(0), flags(0), ascent(0), descent(0), leading(0)
    {
    }


    /* EN: Relocate a decoded font and its owned tables. / RU: Перенести разобранный шрифт и его таблицы. */
    void take(FVM_SWFFont &from)
    {
        id = from.id;
        tag = from.tag;
        flags = from.flags;
        ascent = from.ascent;
        descent = from.descent;
        leading = from.leading;
        name.swap(from.name);
        codes.swap(from.codes);
        advances.swap(from.advances);
        pairs.swap(from.pairs);
        glyphs.swap(from.glyphs);
    }
};


/* EN: Track fonts and work limits across every text symbol in the source.
 * RU: Хранить шрифты и учитывать объём разбора всех текстов исходного SWF. */
struct FVM_SWFTextResources
{
    fvm_detail::map<unsigned long, FVM_SWFFont> fonts; /* Previously decoded fonts, by ID. */
    fvm_detail::map<unsigned long, FVM_SWFEditText> fields; /* Valid authored device TextField definitions. */
    fvm_detail::map<unsigned long, bool> texts;        /* Previously decoded text IDs for CSM settings. */
    size_t glyph_count;                              /* Total cached outline entries, including empty glyphs. */
    size_t outline_commands;                          /* Accumulated font path commands. */
    size_t text_commands;                             /* Accumulated expanded glyph path commands. */


    /* EN: All outline and text storage is charged from zero.
     * RU: Учёт контуров и текста начинается с нуля. */
    FVM_SWFTextResources() : glyph_count(0), outline_commands(0), text_commands(0)
    {
    }
};


/* EN: Decode the font identified by tag from size bytes. resources owns the total
 * work counter for valid glyphs and out receives the font only on success.
 * RU: Разобрать шрифт по tag из size байтов. resources учитывает контуры,
 * out получает шрифт при успехе. */
FVM_Result fvm_swf_read_font(const unsigned char *bytes, size_t size, unsigned int tag,
    FVM_SWFTextResources &resources, FVM_SWFFont &out);


/* EN: Validate a matching font information or alignment-zone record. The
 * current outline renderer does not use code maps, device metrics or zones.
 * RU: Проверить запись кодов или зон шрифта. Контурный вывод пока не использует
 * таблицы кодов, метрики для системных шрифтов и зоны. */
FVM_Result fvm_swf_read_font_info(const unsigned char *bytes, size_t size, unsigned int tag,
    const FVM_SWFTextResources &resources);


/* EN: Expand positioned glyph runs to an ordinary vector definition in out.
 * The caller supplies prior font definitions and imports the managed graph.
 * RU: Перенести размещённые глифы в векторный ресурс out.
 * Вызывающий передаёт ранее определённые шрифты и строит управляемый граф. */
FVM_Result fvm_swf_read_static_text(const unsigned char *bytes, size_t size, unsigned int tag,
    FVM_SWFTextResources &resources, FVM_SWFShape &out);


/* EN: Validate a full SWF 8 text render-settings record for a known text ID.
 * RU: Проверить запись параметров текста SWF 8 для известного ID. */
FVM_Result fvm_swf_read_text_settings(const unsigned char *bytes, size_t size,
    const FVM_SWFTextResources &resources);
#endif
