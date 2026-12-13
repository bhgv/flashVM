/* Copyright (c) 2026 bhgv
 * EN: Keep authored outline faces in private text source slots.
 * RU: Хранение встроенных контурных шрифтов в закрытых ячейках раскладки.
 */
#ifndef FVM_TEXT_EMBEDDED_FONT_HPP
#define FVM_TEXT_EMBEDDED_FONT_HPP /* Guard owner-local face registration. */
#include "text_state.hpp"


/* EN: Register a validated local font source under key. Only regular device
 * faces receive a non-null default_name. The context owns the successful copy.
 * RU: Зарегистрировать шрифт контекста под key. Только обычный системный
 * шрифт получает непустой default_name. Контекст владеет созданной копией. */
FVM_Result fvm_text_register_source(FVM_Context *context, const fvm_detail::string &key,
    const char *default_name, const void *bytes, size_t size, long index);


/* EN: Register or reuse an identical embedded face and write its private key.
 * RU: Зарегистрировать или переиспользовать такой же встроенный шрифт и вернуть ключ. */
FVM_Result fvm_text_register_embedded_source(FVM_Context *context, const fvm_detail::string &name,
    unsigned int variant, const unsigned char *bytes, size_t size, fvm_detail::string &key);


/* [GC:] EN: Open the portable managed face template on its owning context.
 * RU: Открыть переносимый шаблон шрифта в контексте-владельце. */
FVM_Result fvm_text_open_outline_template(FVM_Context *context, FVM_Object *face, fvm_detail::string &name,
    unsigned int &variant, fvm_detail::string &key);


/* [GC:] EN: Borrow the font catalog retained by one TextField's source movie.
 * RU: Получить каталог шрифтов исходного фильма текстового поля. */
FVM_Object *fvm_text_catalog(const FVM_Object *field);


/* [GC:] EN: Borrow the catalog from the prepared source clip state.
 * RU: Получить каталог из подготовленного состояния исходного клипа. */
FVM_Object *fvm_text_clip_catalog(const FVM_Object *clip_state);


/* [GC:] EN: Retain the source catalog from clip state on the prepared field.
 * RU: Закрепить каталог исходного клипа в подготовленном поле. */
void fvm_text_bind_catalog(FVM_Object *field, FVM_Object *clip_state, bool embedded);


/* [GC:] EN: Resolve the family and style in the supplied catalog, then among AS3 registrations
 * in context. Use the empty outline source when requested or if the face is absent.
 * RU: Найти семейство и стиль в каталоге, затем среди регистраций AS3 в context.
 * При явном запросе или отсутствии шрифта использовать источник пустых контуров. */
FVM_Result fvm_text_resolve_outline(FVM_Context *context, FVM_Object *catalog, const fvm_detail::string &name,
    unsigned int variant, bool missing_only, fvm_detail::string &key);


/* [GC:] EN: Create a script field with the parent clip's source font scope.
 * RU: Создать поле из скрипта в области шрифтов родительского клипа. */
FVM_Result fvm_textfield_create_scoped(FVM_Context *context, FVM_Object *clip_state, double width, double height,
    FVM_Object **out);


/* [GC:] EN: Create a live field with the supplied SWF face and view dimensions.
 * RU: Создать живое текстовое поле с заданным шрифтом SWF и размерами. */
FVM_Result fvm_textfield_create_embedded(FVM_Context *context, FVM_Object *face, double width, double height,
    FVM_Object **out);
#endif
