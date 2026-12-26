/* Copyright (c) 2026 bhgv
 * EN: Explicit links from static AVM2 public names to existing FlashVM services.
 * RU: Явные привязки публичных имён AVM2 к существующим службам FlashVM.
 */
#ifndef FVM_AVM2_HOST_BINDINGS_HPP
#define FVM_AVM2_HOST_BINDINGS_HPP
#include "names.hpp"

class FVM_ExecutionWorkScope; /* Shared budget for native scene queries. */

namespace fvm_avm2
{
class Script; /* Owner of a bound AVM2 method. */


/* EN: Identify an installed native Channel, Mutex or Table class token.
 * RU: Распознать установленный класс Channel, Mutex или Table. */
GlobalNative installed_extension_class(FVM_Context *context, const FVM_Object *object);


/* EN: Report a public resource field without reading a native or remote cell.
 * RU: Проверить наличие открытого поля ресурса без чтения нативной или удалённой ячейки. */
bool has_extension_field(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name);


/* EN: Read the type of a class installed by FlashVM rather than a synthetic token.
 * RU: Найти тип класса, установленного FlashVM в глобальном объекте. */
Type extension_class_type(GlobalNative id);


/* EN: Check the native Table identity, including copies from a transferred graph.
 * RU: Проверить идентичность Table, включая копии из переданного графа. */
bool extension_table_instance(FVM_Context *context, const FVM_Object *object);


/* EN: Authenticate the context's own native Async namespace.
 * RU: Проверить, что объект обозначает нативное пространство Async этого контекста. */
bool extension_async_namespace(FVM_Context *context, const FVM_Object *object);


/* EN: Match an allowed native extension method on the actual receiver. A synthetic
 * method is implemented by call_native itself. NO_METHOD denotes absence.
 * RU: Найти доступный нативный метод расширения у фактического получателя.
 * Синтетический метод выполняет сам call_native. NO_METHOD обозначает отсутствие. */
size_t extension_method_arity(FVM_Context *context, FVM_Object *object, const FVM_Value &name, bool &synthetic);


/* EN: Check a visible extension method without allocating a bound function or invoking it.
 * RU: Проверить видимый метод расширения без создания связанной функции и вызова. */
bool has_extension_method(FVM_Context *context, FVM_Object *object, const FVM_Value &name);


/* [GC:] EN: Bind the native method named by key for receiver and script. Return
 * NOT_FOUND if the method is absent or shadowed, leaving out untouched.
 * RU: Связать нативный метод key с получателем receiver и скриптом script.
 * Вернуть NOT_FOUND без записи в out, если метод отсутствует или перекрыт. */
FVM_Result read_extension_method(Script &script, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out);


/* EN: Get the installed class object for this FlashVM extension.
 * RU: Получить объект установленного класса расширения FlashVM. */
FVM_Result native_class(FVM_Context *context, GlobalNative id, FVM_Value &out);


/* EN: Identify a native error class by its counted spelling and package.
 * RU: Найти класс нативной ошибки по имени с длиной и пакету. */
GlobalNative error_class(const FVM_Value &name, bool packaged);


/* EN: Map an approved native error class to its exact reference type.
 * RU: Сопоставить класс нативной ошибки с её точным типом. */
Type error_type(GlobalNative id);


/* EN: Return the exact qualified class name, or null for non-error classes.
 * RU: Вернуть точное полное имя класса либо ноль для остальных классов. */
const char *error_class_name(GlobalNative id);


/* EN: Read the concrete native class of an Error value.
 * RU: Прочитать фактический нативный класс объекта Error. */
GlobalNative error_value_id(const FVM_Object &error);


/* EN: Check error identity, including Error and the IOError base of EOFError.
 * RU: Проверить тип ошибки, включая Error и базовый IOError для EOFError. */
bool matches_error(const FVM_Object *object, Type type);


/* [GC:] EN: Construct a native error with an optional message and error ID.
 * RU: Создать нативную ошибку с необязательным сообщением и номером. */
FVM_Result construct_error(FVM_Context *context, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Raise the typed error through the ordinary exception channel.
 * RU: Поднять типизированную ошибку через штатный канал исключений. */
FVM_Result raise_error(FVM_Context *context, GlobalNative id, const char *message, int number);


/* [GC:] EN: Format an Error's own public name and message.
 * RU: Сформировать строку из публичного имени и сообщения Error. */
FVM_Result error_to_string(FVM_Context *context, FVM_Object *error, FVM_Value &out);


/* EN: Check the native resource identity for a supported AS3 extension type.
 * RU: Проверить идентификатор нативного ресурса для типа расширения AS3. */
bool native_instance(FVM_Context *context, Type type, const FVM_Value &value);


/* [GC:] EN: Construct an approved native class. args borrow the active operand stack.
 * RU: Создать экземпляр поддерживаемого класса. args заимствуют активный стек. */
FVM_Result construct_native(FVM_Context *context, const FVM_Value &klass,
                            unsigned int count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Capture a private cell or an own data member from rooted arguments.
 * RU: Захватить приватную ячейку или собственный член из удерживаемых аргументов. */
FVM_Result construct_reference(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Read a public member from an approved native receiver.
 * RU: Прочитать публичное свойство поддерживаемого нативного получателя. */
FVM_Result get_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Update a named Table entry using its normal access rules.
 * RU: Записать именованное поле Table по его обычным правилам доступа. */
FVM_Result set_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, const FVM_Value &value);


/* EN: Match an allowed native Array method by exact name.
 * RU: Сопоставить точное имя с допустимым нативным методом Array. */
bool native_array_method(const FVM_Value &name);


/* [GC:] EN: Invoke a supported AS3-qualified Array method on the actual receiver.
 * RU: Вызвать поддерживаемый метод Array из пространства AS3 на исходном объекте. */
FVM_Result call_array_builtin(FVM_Context *context, FVM_Object *owner, const FVM_Value &name,
    unsigned int count, const FVM_Value *args, FVM_Value &out);


/* EN: Recognize public native containers without exposing internal resource slots.
 * RU: Распознать публичный контейнер без доступа к внутренним слотам ресурса. */
bool native_data_object(FVM_Context *context, const FVM_Object *object);


/* [GC:] EN: Resolve an evaluated public key on an approved native receiver.
 * If assigned is present, store that value. Otherwise return the member in out.
 * RU: Разрешить вычисленный публичный ключ поддерживаемого получателя.
 * При наличии assigned записать значение. Иначе вернуть член в out. */
FVM_Result late_native(Script &script, const FVM_Value &receiver, const FVM_Value &key,
    const FVM_Value *assigned, FVM_Value &out);


/* EN: Report whether a native display base exposes the exact public property in the calling SWF version.
 * RU: Проверить наличие точного публичного свойства нативной базы сцены в версии вызывающего SWF. */
bool has_display_property(FVM_Object *clip, const FVM_Value &name, bool movieclip, unsigned int version);


/* EN: Read the public scalar name on a live display object owned by context.
 * movieclip permits the read-only timeline fields. Write out only on success.
 * RU: Прочитать публичное свойство name объекта сцены context. movieclip разрешает
 * поля таймлайна. Записать out только при успехе. */
FVM_Result get_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 FVM_ExecutionWorkScope &work, FVM_Value &out, unsigned int version);


/* EN: Coerce and write a supported transform of the authenticated display object.
 * RU: Преобразовать и записать свойство преобразования проверенного объекта сцены. */
FVM_Result set_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 const FVM_Value &value, unsigned int version);


/* EN: Match an allowed native display method by its counted public name.
 * RU: Сопоставить допустимый нативный метод сцены по публичному имени с длиной. */
bool has_display_method(FVM_Object *clip, const FVM_Value &name, unsigned int version);


/* [GC:] EN: Read a native display property or bind a display method when allowed.
 * RU: Прочитать нативное свойство или привязать метод отображения, если это разрешено. */
FVM_Result read_display_member(Script &script, const FVM_Value &receiver, const FVM_Value &name,
                               bool methods, FVM_Value &out);


/* [GC:] EN: Call an allowed method on a Channel, Mutex or Table.
 * RU: Вызвать поддерживаемый метод Channel, Mutex или Table. */
FVM_Result call_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name,
                        unsigned int count, const FVM_Value *args, FVM_Value &out);
}
#endif
