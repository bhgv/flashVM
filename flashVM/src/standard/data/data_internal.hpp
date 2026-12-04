/* Copyright (c) 2026 bhgv
 * EN: Managed state and standard bindings for XML and LoadVars data transport.
 * RU: Управляемое состояние и стандартные методы загрузки XML и LoadVars.
 */
#ifndef FVM_AVM1_DATA_INTERNAL_HPP
#define FVM_AVM1_DATA_INTERNAL_HPP /* Internal declarations shared with the XML standard classes. */
#include "../../core/runtime.hpp"

#define FVM_LOADVARS_CLASS_VERSION 0x0080U /* Hide LoadVars before SWF6. */
#define FVM_DATA_MAX_BYTES (1024UL * 1024UL) /* Maximum counted response or encoded form size. */

namespace fvm_data
{


/* [GC:] EN: Attach an initialized private state to a fresh XML or LoadVars object.
 * RU: Добавить начальное закрытое состояние к новому объекту XML или LoadVars. */
FVM_Result initialize(FVM_Context *context, FVM_Object *object);


/* [GC:] EN: Install common load, status and byte-count members on a staged prototype.
 * RU: Установить общие методы загрузки, статуса и размера в подготовленный прототип. */
void bind(FVM_Object *prototype, bool xml);


/* [GC:] EN: Borrow private data-object state owned by the supplied context.
 * RU: Заимствовать закрытое состояние объекта данных из указанного контекста. */
FVM_Object *state(FVM_Context *context, FVM_Object *object);


/* [GC:] EN: Queue a counted request for target. Use get_flags on a GET and write acceptance to out.
 * RU: Поставить запрос к target в очередь. Применить get_flags для GET и записать результат в out. */
FVM_Result request(FVM_Context *context, FVM_Object *target, const FVM_Value &url, FVM_Value *out,
    const FVM_AVM1DataRequestInfo *post = 0, unsigned int get_flags = 0);


/* [GC:] EN: Collect validated headers from sender and queue its text body for target.
 * RU: Собрать проверенные заголовки отправителя и поставить тело запроса для получателя. */
FVM_Result post(FVM_Context *context, FVM_Object *sender, FVM_Object *target, const FVM_Value &url,
    const FVM_Value &body, FVM_Value *out);


/* [GC:] EN: Store request headers on the receiver via the ActionScript method.
 * RU: Сохранить заголовки запроса через метод ActionScript. */
FVM_Result add_header(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Decode form fields into target without invoking the legacy MovieClip onData notification.
 * RU: Разобрать поля формы в target без старого уведомления MovieClip.onData. */
FVM_Result decode_form(FVM_Context *context, FVM_Object *target, const void *input, size_t size);
}


/* [GC:] EN: Stage the LoadVars class alongside the other standard bindings.
 * RU: Подготовить класс LoadVars к публикации со стандартными привязками. */
FVM_Result fvm_loadvars_stage(FVM_Context *context, fvm_detail::map<fvm_detail::string, FVM_Value> &globals);


/* EN: Map data callback to its stable graph ID. / RU: Получить стабильный ID обработчика данных. */
unsigned long fvm_data_callback_id(FVM_NativeFunction callback);


/* EN: Resolve an owned data callback ID. / RU: Получить обработчик данных по его ID. */
FVM_NativeFunction fvm_data_callback_from_id(unsigned long id);


/* EN: Map LoadVars callback to its graph ID. / RU: Получить ID обработчика LoadVars. */
unsigned long fvm_loadvars_callback_id(FVM_NativeFunction callback);


/* EN: Resolve an owned LoadVars callback ID. / RU: Получить обработчик LoadVars по ID. */
FVM_NativeFunction fvm_loadvars_callback_from_id(unsigned long id);
#endif
