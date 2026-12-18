/* Copyright (c) 2026 bhgv
 * [GC:] EN: Interpose AS3 Loader values and run requests at the movie owner's safe point.
 * RU: Подключать значения AS3 Loader и исполнять запросы в безопасной точке владельца фильма.
 */
#ifndef FVM_AVM2_LOADER_HPP
#define FVM_AVM2_LOADER_HPP
#include "names.hpp"

struct FVM_AVM2Movie; /* Managed, verified movie domain. */
class FVM_ExecutionWorkScope; /* Shared budget of the current tick. */

namespace fvm_avm2
{
class Script; /* Current AVM2 script and its movie. */


/* EN: Check whether id has a movie-local builtin class token.
 * RU: Проверить, имеет ли id токен встроенного класса в домене фильма. */
bool builtin_class_defined(GlobalNative id);


/* [GC:] EN: Get the domain's stable builtin class token, or return UNSUPPORTED for id.
 * RU: Получить постоянный токен встроенного класса в домене либо вернуть UNSUPPORTED. */
FVM_Result builtin_class(FVM_AVM2Movie &movie, GlobalNative id, FVM_Value &out);


/* EN: Identify a built-in class token by managed kind and exact class ID.
 * RU: Распознать токен класса по типу ресурса и идентификатору класса. */
GlobalNative builtin_class_id(FVM_Context *context, const FVM_Value &value);


/* [GC:] EN: Construct a Loader or URLRequest in script's domain with rooted arguments.
 * RU: Создать Loader или URLRequest в домене script с удерживаемыми аргументами. */
FVM_Result construct_loader(Script &script, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Return the stable LoaderInfo of a native Loader, or null for other clips.
 * RU: Вернуть постоянный LoaderInfo нативного Loader либо null для другого клипа. */
FVM_Object *loader_info(FVM_Object *clip);


/* EN: Test whether a same-context reference satisfies a supported AS3 loader or event type.
 * RU: Проверить соответствие ссылки из контекста типу загрузчика или события. */
bool loader_instance(FVM_Context *context, Type type, const FVM_Value &value);


/* [GC:] EN: Read a public loader/event property. NOT_FOUND leaves other property dispatch available.
 * RU: Прочитать публичное поле загрузчика или события. NOT_FOUND разрешает обычный поиск. */
FVM_Result read_loader(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Write URLRequest.url; NOT_FOUND means another receiver/property.
 * RU: Записать URLRequest.url. NOT_FOUND означает другого получателя или поле. */
FVM_Result write_loader(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name,
                        const FVM_Value &value);


/* [GC:] EN: Enqueue loader work or edit listeners. URL replacement may notify listeners
 * with the borrowed available bytes and call depth. NOT_FOUND allows ordinary dispatch.
 * RU: Поставить запрос в очередь или обновить слушателей. При замене URL события
 * используют переданные лимит available и глубину. NOT_FOUND разрешает обычный вызов. */
FVM_Result call_loader(Script &script, const FVM_Value &receiver, const FVM_Value &name, size_t count,
                       const FVM_Value *args, FVM_Value &out, size_t available, unsigned int depth);


/* [GC:] EN: Process the current bounded batch outside AVM2 activation. New jobs wait for the next tick.
 * RU: Обработать ограниченную порцию вне активации AVM2. Новые запросы ждут следующего такта. */
FVM_Result pump_loader(FVM_Context *context, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Invalidate the old movie's loader work after a canonical root switch.
 * RU: Снять запросы старого фильма после смены главного корня. */
void reset_loader(FVM_Context *context);
}
#endif
