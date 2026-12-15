/* Copyright (c) 2026 bhgv
 * EN: Preserve intrinsic stage metadata in an imported SWF dictionary.
 * RU: Хранить исходные метаданные сцены в словаре загруженного SWF.
 */
#ifndef FVM_SWF_STAGE_HEADER_HPP
#define FVM_SWF_STAGE_HEADER_HPP
#include "frame_rate.h"
#include "reader.hpp"
#include "stage_constants.h"
#include "../core/runtime.hpp"
#include "../standard/movieclip_provenance_constants.h"
#include "flashvm/swf.h"

namespace fvm_swf
{


/* EN: Save authored dimensions and frame rate from validated bytes and info
 * on the rooted movie dictionary, independent of current display bounds.
 * RU: Сохранить размеры и частоту кадров из проверенных bytes и info в
 * удерживаемом словаре фильма независимо от текущих границ объекта сцены. */
inline void retain_stage_header(FVM_Object &library, const fvm_detail::vector<unsigned char> &bytes, const FVM_SWFInfo &info)
{
    FVM_SWFReader reader(bytes.begin() + FVM_SWF_STAGE_RECT_OFFSET, bytes.size() - FVM_SWF_STAGE_RECT_OFFSET);
    const unsigned int bits = static_cast<unsigned int>(reader.bits(FVM_SWF_STAGE_WIDTH_BITS));
    const long left = reader.signed_bits(bits);
    const long right = reader.signed_bits(bits);
    const long top = reader.signed_bits(bits);
    const long bottom = reader.signed_bits(bits);
    const bool valid = reader.good() && left <= right && top <= bottom;
    const long width = valid ? (right - left) / FVM_SWF_TWIPS_PER_PIXEL : 0;
    const long height = valid ? (bottom - top) / FVM_SWF_TWIPS_PER_PIXEL : 0;
    fvm_value_number(&library.properties[FVM_MOVIECLIP_LIBRARY_WIDTH_NAME], width);
    fvm_value_number(&library.properties[FVM_MOVIECLIP_LIBRARY_HEIGHT_NAME], height);
    fvm_value_number(&library.properties[FVM_MOVIECLIP_LIBRARY_RATE_NAME], info.frame_rate_fixed8 / FVM_SWF_RATE_SCALE);
}
}
#endif
