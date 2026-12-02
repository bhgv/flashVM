/* Copyright (c) 2026 bhgv
 * EN: Private style-bank decoder shared by SWF shape record readers.
 * RU: Внутренний декодер таблиц стилей фигур SWF.
 */
#ifndef FVM_SWF_SHAPE_STYLES_HPP
#define FVM_SWF_SHAPE_STYLES_HPP /* Guard style-bank declarations. */
#include "shape.hpp"
#include "reader.hpp"


/* EN: Append fill and stroke banks to the owned vectors. Read tag-specific styles
 * from reader and return current bank sizes. Discard the banks on failure.
 * RU: Добавить очередные таблицы заливок и обводок. Разметка зависит от tag.
 * Вернуть размеры текущих таблиц. При ошибке отбросить накопленные стили. */
FVM_Result fvm_swf_read_styles(FVM_SWFReader &reader, unsigned int tag,
    fvm_detail::vector<FVM_SWFShapePaint> &fills, fvm_detail::vector<FVM_SWFShapePaint> &lines,
    unsigned long &fill_count, unsigned long &line_count);
#endif
