/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-local ApplicationDomain memory bindings and minimum size.
 * RU: Привязка памяти ApplicationDomain в контексте владельца и минимальный размер.
 */
#ifndef FVM_AVM2_DOMAIN_MEMORY_HPP
#define FVM_AVM2_DOMAIN_MEMORY_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{
class Script;
struct ByteArray;
const unsigned int MinDomainMemory = 1024U; /* Minimum usable bytes in the Player 10 profile. */


/* EN: Use the active declaring movie, not the current stage/root version.
 * RU: Использовать версию активного объявляющего фильма, а не сцены/корня. */
bool domain_memory_supported(FVM_Context *context);


/* [GC:] EN: Read the explicitly assigned ByteArray (null for implicit scratch).
 * RU: Прочитать явно присвоенный ByteArray (null для внутреннего буфера). */
FVM_Value domain_memory_value(FVM_Object &domain);


/* [GC:] EN: Replace rooted domain's memory with rooted input or null. Failure
 * leaves the binding and both buffers unchanged.
 * RU: Заменить память удерживаемого домена на удерживаемый input либо null.
 * При ошибке привязка и оба буфера остаются прежними. */
FVM_Result set_domain_memory(FVM_Object &domain, const FVM_Value &input);


/* [GC:] EN: Resolve the declaring domain's current buffer, creating a private
 * zero-initialized scratch buffer lazily. Borrow out only until a safe point.
 * RU: Получить текущий буфер объявляющего домена, лениво создавая нулевой
 * приватный буфер. Заимствовать out только до безопасной точки. */
FVM_Result current_domain_memory(Script &script, ByteArray *&out);


/* [GC:] EN: Check proposed length before mutating a subscribed ByteArray.
 * RU: Проверить новый размер до изменения ByteArray с подписками доменов. */
FVM_Result check_domain_memory_length(FVM_Context *context, ByteArray &bytes, size_t length);
}
#endif
