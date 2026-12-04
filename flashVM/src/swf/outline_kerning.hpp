/* Copyright (c) 2026 bhgv
 * EN: Encode authored horizontal pair adjustments for the common text engine.
 * RU: Кодирование заданных авторами поправок пар для общего движка текста.
 */
#ifndef FVM_SWF_OUTLINE_KERNING_HPP
#define FVM_SWF_OUTLINE_KERNING_HPP /* Protect the private kerning table conversion. */
#include "font.hpp"


/* EN: Write sfnt kerning bytes from font's pairs and the borrowed Unicode-to-glyph map.
 * An empty result means no resolvable nonzero pair exists. The caller owns table.
 * RU: Записать sfnt-таблицу из пар шрифта и таблицы кодов. Пустой результат
 * означает отсутствие разрешимых ненулевых пар. Буфер принадлежит вызывающему. */
void fvm_swf_outline_kerning(const FVM_SWFFont &font, const fvm_detail::vector<unsigned int> &glyphs,
    fvm_detail::vector<unsigned char> &table);
#endif
