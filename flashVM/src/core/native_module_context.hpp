/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner teardown notification for host-owned native module handles.
 * RU: Уведомление о завершении контекста для handle нативных модулей хоста.
 */
#ifndef FVM_NATIVE_MODULE_CONTEXT_HPP
#define FVM_NATIVE_MODULE_CONTEXT_HPP
struct FVM_Context;


/* [GC:] EN: Detach all retained module handles just before owner deletion,
 * after workers and managed objects have been released. No OS unload, no
 * extension calls, no allocation. Only the owner thread invokes this.
 * RU: Отсоединить handle модулей непосредственно перед удалением владельца,
 * после освобождения потоков и управляемых объектов. Без выгрузки ОС,
 * вызовов расширений и выделений. Вызывается только в потоке владельца. */
void fvm_native_module_context_detach(FVM_Context *context);
#endif
