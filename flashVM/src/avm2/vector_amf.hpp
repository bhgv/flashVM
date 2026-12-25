/* Copyright (c) 2026 bhgv
 * EN: Share the AMF3 Vector wire identity and version check across both codecs.
 * RU: Сопоставлять типы Vector и маркеры AMF3 с общей проверкой версии кодеками.
 */
#ifndef FVM_AVM2_VECTOR_AMF_HPP
#define FVM_AVM2_VECTOR_AMF_HPP
#include "amf3_ids.h"
#include "script.hpp"
#include "vector_value.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{


/* EN: Admit Vectors only for a known SWF 10+ caller. Unversioned transports
 * and local SOL have no Script and cannot establish the movie's type profile.
 * RU: Разрешать Vector только при известной версии SWF 10 и выше. Транспорт
 * и локальные SOL без Script не определяют профиль типов фильма. */
inline bool vector_amf_enabled(const Script *script)
{
    return script && script->movie.swf_version >= FVM_SWF_VERSION_10;
}


/* EN: Map a verified specialization to its AMF3 marker. Zero means unsupported.
 * RU: Вернуть маркер AMF3 проверенной специализации или ноль для неизвестного типа. */
inline unsigned char vector_amf_marker(Type type)
{
    switch (type)
    {
    case VectorIntType:
        return FVM_AMF3_VECTOR_INT;
    case VectorUIntType:
        return FVM_AMF3_VECTOR_UINT;
    case VectorNumberType:
        return FVM_AMF3_VECTOR_NUMBER;
    case VectorAnyType:
    case VectorObjectType:
        return FVM_AMF3_VECTOR_OBJECT;
    default:
        return 0;
    }
}
}
#endif
