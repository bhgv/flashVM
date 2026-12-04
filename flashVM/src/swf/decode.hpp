/* FlashVM: SWF file parsing and model access: decode.
 * File: src/swf/decode.hpp.
 */

#ifndef FLASHVM_SWF_DECODE_HPP
/* Define FLASHVM SWF DECODE HPP constant or compilation switch. */
#define FLASHVM_SWF_DECODE_HPP
#include "flashvm/swf.h"
#include "../details/vector.hpp"

/* Decode into canonical FWS bytes. The limit is applied before allocation. */


/* Decode swf. */
FVM_Result fvm_swf_decode(const void *, size_t, size_t, fvm_detail::vector<unsigned char> &, FVM_SWFInfo *);


/* EN: Validate canonical FWS and copy header metadata without copying the input.
 * RU: Проверить канонический FWS и прочитать заголовок без копирования входных байтов. */
FVM_Result fvm_swf_inspect_canonical(const unsigned char *, size_t, FVM_SWFInfo *);


/* EN: Import context's validated canonical SWF into a private, unpinned root.
 * The owning caller must publish or pin out on success. No script runs.
 * RU: Импортировать проверенный SWF контекста в частный неудерживаемый корень.
 * При успехе владелец публикует либо удерживает out. Без исполнения скрипта. */
FVM_Result fvm_movieclip_import_loaded(FVM_Context *context, FVM_Object **out);
#endif
