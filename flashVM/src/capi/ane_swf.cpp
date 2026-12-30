/* Copyright (c) 2026 bhgv
 * EN: Check an ANE ActionScript library in isolation with the normal AVM2
 * verifier. Discard its temporary plan without installing or running it.
 * RU: Проверить библиотеку ActionScript из ANE штатным верификатором AVM2.
 * Освободить временный план без установки или запуска.
 */
#include "ane_archive_private.h"
#include "../swf/air_profile.hpp"
#include "../swf/decode.hpp"
#include "../avm2/initializer.hpp"


/* EN: Inspect the exact borrowed input of size bytes. Only this metadata probe
 * recognizes an AIR header automatically. Keep runtime admission independent.
 * RU: Проверить заимствованный буфер длиной size. Автоматическое распознавание
 * заголовка AIR действует только при проверке, допуск в среду независим. */
extern "C" FVM_Result fvm_ane_check_swf(const unsigned char *data, size_t size)
{
    if (size < 8)
    {
        return FVM_ERROR;
    }
    try
    {
        fvm_detail::vector<unsigned char> decoded;
        FVM_AVM2Movie plan;
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        const unsigned int air = fvm_air::retained(data[3]) ? data[3] : 0;
        const FVM_Result result = fvm_swf_decode(data, size, FVM_SWF_DEFAULT_LIMIT,
            decoded, &info, &plan, 0, air);
        if (result != FVM_OK)
        {
            return result == FVM_INVALID_ARGUMENT ? FVM_ERROR : result;
        }
        return plan.enabled && !plan.abc_blocks.empty() ? FVM_OK : FVM_UNSUPPORTED;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
