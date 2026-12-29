/* FlashVM: SWF file parsing and model access: decode.
 * File: src/swf/decode.hpp.
 */

#ifndef FLASHVM_SWF_DECODE_HPP
/* Define FLASHVM SWF DECODE HPP constant or compilation switch. */
#define FLASHVM_SWF_DECODE_HPP
#include "flashvm/swf.h"
#include "../details/vector.hpp"

struct FVM_AVM2Movie; /* Optional plan for a context-owned AVM2 movie. */


/* EN: Decode into canonical FWS under a size limit. With avm2, prepare eager
 * initializers borrowing those bytes. scope is an optional rooted application domain.
 * Only explicit AIR roots pass a nonzero air_version. Discard the plan on failure.
 * RU: Декодировать в FWS в пределах лимита. При наличии avm2 подготовить
 * инициализаторы, заимствующие байты FWS. scope — необязательный удерживаемый домен
 * приложений. Ненулевой air_version только для явного корня AIR. При ошибке отменить план. */
FVM_Result fvm_swf_decode(const void *, size_t, size_t, fvm_detail::vector<unsigned char> &, FVM_SWFInfo *,
                         FVM_AVM2Movie *avm2 = 0, FVM_Object *scope = 0, unsigned int air_version = 0);


/* EN: Validate canonical FWS and copy header metadata without copying the input.
 * RU: Проверить канонический FWS и прочитать заголовок без копирования входных байтов. */
FVM_Result fvm_swf_inspect_canonical(const unsigned char *, size_t, FVM_SWFInfo *);


/* EN: Import context's validated canonical SWF with flags into a private, unpinned root.
 * The owning caller must publish or pin out on success. No script runs.
 * RU: Импортировать проверенный SWF контекста с flags в частный неудерживаемый корень.
 * При успехе владелец публикует либо удерживает out. Без исполнения скрипта. */
FVM_Result fvm_movieclip_import_loaded(FVM_Context *context, unsigned long flags, FVM_Object **out);
#endif
