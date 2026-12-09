/* Copyright (c) 2026 bhgv
 * EN: Explicit links from static AVM2 public names to existing FlashVM services.
 * RU: Явные привязки публичных имён AVM2 к существующим службам FlashVM.
 */
#ifndef FVM_AVM2_HOST_BINDINGS_HPP
#define FVM_AVM2_HOST_BINDINGS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Get the installed class object for this FlashVM extension.
 * RU: Получить объект установленного класса расширения FlashVM. */
FVM_Result native_class(FVM_Context *context, GlobalNative id, FVM_Value &out);


/* EN: Check the native resource identity for a supported AS3 extension type.
 * RU: Проверить идентификатор нативного ресурса для типа расширения AS3. */
bool native_instance(FVM_Context *context, Type type, const FVM_Value &value);


/* [GC:] EN: Construct an approved native class. args borrow the active operand stack.
 * RU: Создать экземпляр поддерживаемого класса. args заимствуют активный стек. */
FVM_Result construct_native(FVM_Context *context, const FVM_Value &klass,
                            unsigned int count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Read a public member from an approved native receiver.
 * RU: Прочитать публичное свойство поддерживаемого нативного получателя. */
FVM_Result get_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Update a named Table entry using its normal access rules.
 * RU: Записать именованное поле Table по его обычным правилам доступа. */
FVM_Result set_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, const FVM_Value &value);


/* EN: Report whether the root base exposes the exact public name.
 * RU: Проверить, есть ли точное публичное имя у базового класса корня. */
bool has_document_property(const FVM_Value &name, bool movieclip);


/* EN: Read the public scalar name on the live root owned by context.
 * movieclip permits the read-only timeline fields. Write out only on success.
 * RU: Прочитать публичное свойство name корня context. movieclip разрешает
 * поля таймлайна. Записать out только при успехе. */
FVM_Result get_document_property(FVM_Context *context, FVM_Object *root, const FVM_Value &name, bool movieclip,
                                 FVM_Value &out);


/* EN: Coerce and write a supported public transform property on the authenticated root.
 * RU: Преобразовать и записать публичное свойство преобразования проверенного корня. */
FVM_Result set_document_property(FVM_Context *context, FVM_Object *root, const FVM_Value &name, bool movieclip,
                                 const FVM_Value &value);


/* [GC:] EN: Call an allowed method on a Channel, Mutex or Table.
 * RU: Вызвать поддерживаемый метод Channel, Mutex или Table. */
FVM_Result call_native(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name,
                        unsigned int count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Send joined, counted scalar arguments to the existing trace sink.
 * RU: Передать скалярные аргументы одной строкой с длиной в текущий вывод trace. */
FVM_Result trace_native(FVM_Context *context, size_t count, const FVM_Value *args);
}
#endif
