/* Copyright (c) 2026 bhgv
 * EN: Internal display-list queries for a standard TextField.
 * RU: Внутренние запросы списка отображения для штатного TextField.
 */
#ifndef FVM_TEXT_DISPLAY_HPP
#define FVM_TEXT_DISPLAY_HPP
#include "flashvm/standard_text.h"
#include "text_html.hpp"


/* EN: Propose a Unicode scalar insertion point in field-local pixels, or -1 outside.
 * RU: Вернуть позицию вставки в локальных пикселях поля либо -1 за его пределами. */
FVM_Result fvm_textfield_scalar_at(FVM_Context *, FVM_Object *, double x, double y, long &index);


/* EN: Export detached preview paths and their two RGB colors. Empty previews return null paths.
 * RU: Выдать отдельные контуры предпросмотра и два цвета RGB. Пустой результат содержит null. */
FVM_Result fvm_textfield_preview_paths(FVM_Context *, FVM_Object *, FVM_Path **selection, FVM_Path **caret,
    double &selection_rgb, double &caret_rgb);


/* EN: Copy paintable contours for field in context on its owner thread. A
 * nonnull ranges array selects count source byte spans. On success out owns
 * a detached path and partially visible contours keep their original shape.
 * RU: Скопировать видимые контуры field в потоке владельца context. Ненулевой
 * ranges задаёт count диапазонов байтов. При успехе out владеет отдельным
 * контуром. Частично видимые контуры сохраняют форму. */
FVM_Result fvm_textfield_visible_path(FVM_Context *, FVM_Object *, const FVM_TextPathRange *ranges,
    size_t count, FVM_Path **out);


/* EN: Copy the visible glyphs for count HTML ranges, including their chosen
 * underline style or the field's underline. The owner receives an owned path.
 * RU: Скопировать видимые глифы count диапазонов HTML с их подчёркиванием
 * или общим подчёркиванием поля. Поток владельца получает отдельный контур. */
FVM_Result fvm_textfield_html_visible_path(FVM_Context *, FVM_Object *, const FVM_TextPathRange *ranges,
    size_t count, FVM_TextRangeUnderline underline, FVM_Path **out);
#endif
