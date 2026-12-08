/* Copyright (c) 2026 bhgv
 * EN: Copy counted preview SWF bytes from the display owner to a native buffer.
 * RU: Копировать байты SWF предпросмотра из владельца отображения в нативный буфер.
 */
#ifndef FVM_PAIRED_PREVIEW_BYTES_HPP
#define FVM_PAIRED_PREVIEW_BYTES_HPP
#include "../../standard/bitmap_state.hpp"
#include "flashvm/value.h"


/* EN: Copy a borrowed hex string into bytes up to the supplied binary limit.
 * RU: Скопировать заимствованную строку hex в пределах лимита двоичных байтов. */
bool fvm_paired_hex_bytes(const FVM_Value &text, size_t limit, fvm_detail::vector<unsigned char> &bytes);


/* EN: Decode the borrowed hex string into bytes after checking the SWF size and framing.
 * RU: Декодировать заимствованную строку hex после проверки размера и сигнатуры SWF. */
bool fvm_paired_preview_bytes(const FVM_Value &text, fvm_detail::vector<unsigned char> &bytes);
#endif
