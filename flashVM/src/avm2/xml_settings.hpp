/* Copyright (c) 2026 bhgv
 * EN: Expose the XML constructor's context-wide E4X settings.
 * RU: Предоставить настройки E4X конструктора XML на уровне контекста.
 */
#ifndef FVM_AVM2_XML_SETTINGS_HPP
#define FVM_AVM2_XML_SETTINGS_HPP
#include "../core/runtime.hpp"

namespace fvm_avm2
{


/* EN: Read one typed setting, or return NOT_FOUND for an unrelated name.
 * RU: Прочитать типизированную настройку или вернуть NOT_FOUND для другого имени. */
FVM_Result read_xml_setting(const FVM_XmlSettings &, const FVM_Value &name, FVM_Value &out);


/* EN: Apply a typed assignment to the named setting in context.
 * RU: Применить типизированное присваивание к настройке context. */
FVM_Result write_xml_setting(FVM_Context *context, const FVM_Value &name, const FVM_Value &value);


/* EN: Return the declared arity for an XML settings method or the no-method sentinel.
 * RU: Вернуть число параметров метода настроек XML либо признак отсутствия метода. */
size_t xml_settings_arity(const FVM_Value &name);
}
#endif
