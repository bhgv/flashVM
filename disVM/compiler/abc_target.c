/* Copyright (c) 2026 bhgv
 * EN: Exact AS3 container admission and shared AUTO profile mapping.
 * RU: Допуск точного AS3-контейнера и общая таблица профилей AUTO.
 */
#include "engine_internal.h"
#include "swl.h"

#if DVM_AS3_TARGET_MAX != SWL_ABC_MAX_VERSION || DVM_AS3_TARGET_ZWS_MIN != SWL_ZWS_MIN_VERSION
#error "Compiler and linker target bounds disagree"
#endif


/* EN: Match the runtime's AUTO profile for one exact target container.
 * RU: Сопоставить точному контейнеру профиль AUTO runtime. */
unsigned dvm_as3_target_profile(unsigned version)
{
    switch (version)
    {
#define FVM_AS3_SWF_LEVEL(swf, automatic, ceiling) case swf: return automatic;
#include "../../common/as3profile/swf_levels.inc"
#undef FVM_AS3_SWF_LEVEL
    default: return 0;
    }
}


/* EN: Check the target syntax without entering the parser or a dependency resolver.
 * RU: Проверить синтаксис target до парсера и поиска зависимостей. */
int dvm_as3_target_valid(unsigned version, DvmAs3Encoding encoding)
{
    return version >= DVM_AS3_TARGET_MIN && version <= DVM_AS3_TARGET_MAX &&
        (encoding == DVM_AS3_FWS || encoding == DVM_AS3_CWS ||
            (encoding == DVM_AS3_ZWS && version >= DVM_AS3_TARGET_ZWS_MIN));
}


/* EN/RU: See compiler_engine.h. / См. compiler_engine.h. */
int dvm_as3_target_available(unsigned swf_version, DvmAs3Encoding encoding)
{
    return dvm_as3_target_valid(swf_version, encoding) &&
        (encoding != DVM_AS3_ZWS || swl_zws_available());
}
