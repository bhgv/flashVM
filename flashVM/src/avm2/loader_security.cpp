/* Copyright (c) 2026 bhgv
 * EN: Reject validated AVM1 byte sources when the context disables AVM1 loading.
 * RU: Отклонить проверенные байты AVM1, если контекст запрещает загрузку AVM1.
 */
#include "loader_security.hpp"
#include "host_bindings.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../swf/decode.hpp"
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See loader_security.hpp. / См. loader_security.hpp. */
bool avm1_loading_disabled(FVM_Context *context)
{
    FVM_Value value;
    return fvm_movieclip_storage::field(context->global, FVM_AVM2_DISABLE_AVM1_KEY, value) == FVM_OK &&
        value.type == FVM_VALUE_BOOLEAN && value.boolean;
}


/* [GC:] EN/RU: See loader_security.hpp. / См. loader_security.hpp. */
FVM_Result check_loader_bytes_policy(FVM_Context *context, const unsigned char *data, size_t size)
{
    if (!avm1_loading_disabled(context) || size < 8 || std::memcmp(data + 1, "WS", 2) ||
        (data[0] != 'F' && data[0] != 'C'))
    {
        return FVM_OK;
    }
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    fvm_detail::vector<unsigned char> canonical;
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    const FVM_Result result = fvm_swf_decode(data, size, limit, canonical, &info);
    if (result != FVM_OK)
    {
        /* EN: Malformed input follows the loader's ordinary asynchronous error path.
         * RU: Неверный ввод обрабатывается обычным асинхронным путём ошибок загрузчика. */
        return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
    }
    /* EN: A parse without an AVM2 plan succeeds only for an AVM1 movie.
     * RU: Разбор без плана AVM2 завершается успешно только для фильма AVM1. */
    return raise_error(context, NativeSecurityError, "AVM1 movie loading is disabled", FVM_AVM2_DISABLED_AVM1_ERROR);
}
}
