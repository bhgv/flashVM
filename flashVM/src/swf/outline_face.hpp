/* Copyright (c) 2026 bhgv
 * EN: Normalize an embedded SWF face for the shared native text layout engine.
 * RU: Нормализация встроенного шрифта SWF для общего движка раскладки.
 */
#ifndef FVM_SWF_OUTLINE_FACE_HPP
#define FVM_SWF_OUTLINE_FACE_HPP /* Protect the private face encoder. */
#include "font.hpp"


/* EN: Encode SWF glyphs and metrics as a self-contained in-memory sfnt. The
 * caller owns bytes. No file, device-font family or host state is needed.
 * RU: Записать глифы и метрики SWF в самостоятельный sfnt в памяти. Буфер
 * принадлежит вызывающему. Файл, системное семейство и состояние хоста не нужны. */
FVM_Result fvm_swf_outline_face(const FVM_SWFFont &font, fvm_detail::vector<unsigned char> &bytes);
#endif
