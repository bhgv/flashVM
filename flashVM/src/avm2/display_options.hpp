/* Copyright (c) 2026 bhgv
 * EN: Resolve Flash Player 9 option classes and their immutable constants.
 * RU: Разрешать классы параметров Flash Player 9 и их неизменяемые константы.
 */
#ifndef FVM_AVM2_DISPLAY_OPTIONS_HPP
#define FVM_AVM2_DISPLAY_OPTIONS_HPP
#include "names.hpp"
#include "flashvm/avm2_api_profile.h"

namespace fvm_avm2
{
class Script; /* Calling movie and owner work scope. */


/* EN: Match a counted local name in the approved package set.
 * RU: Найти короткое имя с длиной в разрешённом наборе пакетов. */
GlobalNative option_class_id(const FVM_Value &name, unsigned int packages);


/* EN: Return the static qualified spelling for id, or null for other classes.
 * RU: Вернуть статическое полное имя id либо null для остальных классов. */
const char *option_class_name(GlobalNative id);


/* EN: Share SWF 10 class gates across name resolution and property queries.
 * RU: Общий допуск классов SWF 10 для разрешения имён и запросов свойств. */
inline bool text_engine_option_class(GlobalNative id)
{
    return id >= NativeBreakOpportunity && id <= NativeTypographicCase;
}


/* EN: These option classes support reflection on their fixed constants.
 * RU: У этих классов доступны запросы о неизменяемых константах. */
inline bool swf10_option_class(GlobalNative id)
{
    return text_engine_option_class(id) || id == NativeGraphicsPathCommand ||
        id == NativeGraphicsPathWinding || id == NativeTriangleCulling || id == NativeCompressionAlgorithm;
}


/* EN: Recognize option classes whose instance has an ordinary native prototype.
 * RU: Распознать классы параметров с обычным нативным прототипом экземпляра. */
bool option_constructor_class(GlobalNative id);


/* EN: Match supported option instances to their sealed reference types.
 * RU: Сопоставить экземпляры классов констант с их закрытыми типами ссылок. */
Type option_reference_type(GlobalNative id);


/* [GC:] EN: Construct an empty option instance with its native class prototype.
 * RU: Создать пустой экземпляр класса констант с его нативным прототипом. */
FVM_Result construct_option(Script &script, const FVM_Value &klass, GlobalNative id, size_t count, FVM_Value &out);


/* EN: Validate a converted FTE property against its own selector class.
 * RU: Проверить приведённое свойство FTE по константам его класса. */
bool text_engine_option_value(GlobalNative id, const FVM_Value &value);


/* EN: Read the constant selected by key on id. Unknown members return NOT_FOUND.
 * RU: Прочитать константу класса id по ключу key. Для неизвестного имени вернуть NOT_FOUND. */
FVM_Result read_option_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out, FVM_AVM2ApiProfile level = FVM_AVM2_API_FP9);
}
#endif
