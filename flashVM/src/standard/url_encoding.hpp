/* FlashVM: version-aware AS1/AS2 URL global callbacks installed with standard objects. */
#ifndef FVM_STANDARD_URL_ENCODING_HPP
#define FVM_STANDARD_URL_ENCODING_HPP /* Guard the private URL callback declarations. */
#include "flashvm/value.h"


/* Encode counted VM bytes, retaining only ASCII letters/digits; absent input returns undefined. */
FVM_Result fvm_builtin_escape(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* Decode canonical %HH/plus input; malformed escapes or invalid decoded WTF-8 are unsupported. */
FVM_Result fvm_builtin_unescape(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Forward getURL arguments to the registered URL service on the AVM1 owner.
 * RU: Передать аргументы getURL службе URL в потоке-владельце AVM1. */
FVM_Result fvm_builtin_get_url(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Encode one value as a legacy HTML form field, including spaces as plus signs.
 * RU: Закодировать значение для прежней HTML-формы, включая пробелы в виде плюсов. */
FVM_Result fvm_form_escape(FVM_Context *, const FVM_Value &, FVM_Value *);


/* [GC:] Only these codecs may collect during rooted ToString coercion after graph restoration. */
inline bool fvm_url_collector_callback(FVM_NativeFunction callback)
{
    return callback == fvm_builtin_escape || callback == fvm_builtin_unescape || callback == fvm_builtin_get_url;
}
#endif
