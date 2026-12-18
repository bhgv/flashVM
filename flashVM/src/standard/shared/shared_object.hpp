/* Copyright (c) 2026 bhgv
 * EN: Standard SharedObject binding and local-scope operations.
 * RU: Стандартный SharedObject и операции с локальной областью.
 */
#ifndef FVM_SHARED_OBJECT_HPP
#define FVM_SHARED_OBJECT_HPP /* Private SharedObject declarations. */
#include "sol.hpp"

#define FVM_SHARED_OBJECT_CLASS_VERSION 0x0008U /* SharedObject's class object is visible starting in SWF5. */


/* [GC:] EN: Stage the built-in class and retain the standard AMF decoder factories.
 * RU: Подготовить встроенный класс и сохранить стандартные фабрики декодера AMF. */
FVM_Result fvm_shared_object_stage(FVM_Context *, fvm_detail::map<fvm_detail::string, FVM_Value> &);


/* [GC:] EN: Open a cached local instance. Borrow klass and argv. The mode sets the writing format
 * for a newly opened instance. accept_amf3 enables decoding AMF3 SOL for AVM2.
 * RU: Открыть локальный экземпляр из кэша. Заимствовать klass и argv. mode задаёт формат
 * записи нового экземпляра. accept_amf3 включает чтение AMF3 SOL для AVM2. */
FVM_Result fvm_shared_object_local(FVM_Context *, FVM_Object *klass, unsigned int argc, const FVM_Value *argv,
    unsigned int mode, bool accept_amf3, FVM_Value *out);


/* EN: Read or assign the writing mode of an existing local record using mode.
 * RU: Прочитать или установить через mode формат записи открытого локального объекта. */
FVM_Result fvm_shared_object_encoding(FVM_Context *, FVM_Object *instance, unsigned int *mode, bool assign);


/* [GC:] EN: Flush changed records through the live host and release all native records.
 * RU: Записать изменённые записи через живой хост и освободить нативные записи. */
void fvm_shared_objects_close(FVM_Context *);


/* EN: Map callbacks to stable serialized IDs. / RU: Сопоставить обработчики со стабильными ID. */
unsigned long fvm_shared_object_callback_id(FVM_NativeFunction);


/* EN: Restore only an owned native callback ID. / RU: Восстановить только известный ID обработчика. */
FVM_NativeFunction fvm_shared_object_callback_from_id(unsigned long);


/* [GC:] EN: Resolve a permitted name and caller scope into a counted host key.
 * FVM_NOT_FOUND means the name, path or secure request was declined.
 * RU: Преобразовать допустимое имя и область вызова в ключ хоста заданной длины.
 * FVM_NOT_FOUND означает отказ по имени, пути или защищённому запросу. */
FVM_Result fvm_shared_object_key(FVM_Context *, unsigned int, const FVM_Value *, fvm_detail::string &name,
    fvm_detail::string &key, fvm_detail::string &older_key);
#endif
