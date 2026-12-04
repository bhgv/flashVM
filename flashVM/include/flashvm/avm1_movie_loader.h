/* Copyright (c) 2026 bhgv
 * EN: Owner-thread transport bridge for ActionScript MovieClipLoader.
 * RU: Интерфейс транспорта MovieClipLoader для потока-владельца.
 */
#ifndef FLASHVM_AVM1_MOVIE_LOADER_H
#define FLASHVM_AVM1_MOVIE_LOADER_H /* C89 movie loader declarations. */
#include "value.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_AVM1_MOVIE_LOAD_START 0U    /* A queued load has started. */
#define FVM_AVM1_MOVIE_LOAD_PROGRESS 1U /* A byte-count update during the load. */
#define FVM_AVM1_MOVIE_LOAD_COMPLETE 2U /* A complete resource has been installed. */
#define FVM_AVM1_MOVIE_LOAD_ERROR 3U    /* The provider or importer rejected the load. */
#define FVM_AVM1_MOVIE_LEVEL_MAX 2147483647UL /* Highest nonnegative signed AVM1 level. */

/* [GC:] EN: Accept a load or unload from the owner thread. Null URL selects unload.
 * A null loader selects level navigation without events. Copy the counted URL
 * and pin the borrowed loader (if supplied) and target when retaining them.
 * RU: Принять загрузку или выгрузку от потока-владельца. Null URL выбирает выгрузку.
 * При null loader выполняется навигация по уровню без событий. При удержании
 * скопировать URL и закрепить заимствованные loader (если задан) и target. */
typedef FVM_Result (*FVM_AVM1MovieRequest)(FVM_Context *, FVM_Object *, FVM_Object *, const char *, size_t, void *);


/* EN: Set the borrowed queue sink and userdata for a live context. Null disables requests.
 * RU: Назначить заимствованный обработчик очереди и userdata. Null отключает запросы. */
FVM_API FVM_Result fvm_avm1_set_movie_request(FVM_Context *, FVM_AVM1MovieRequest, void *);


/* [GC:] EN: Accept an operation for a borrowed native numbered root on the owner thread.
 * RU: Принять операцию для заимствованного нумерованного корня в потоке-владельце. */
typedef FVM_Result (*FVM_AVM1MovieLevelAction)(FVM_Context *, FVM_Object *, unsigned long, void *);


/* [GC:] EN: Resolve a counted _levelN selector and invoke action synchronously.
 * New roots are reserved only when create is nonzero and discarded if action fails.
 * Set matched to zero for a nonlevel selector without invoking action.
 * RU: Разрешить строку _levelN и синхронно вызвать action. Новый корень резервируется
 * при ненулевом create и освобождается при отказе. Для других строк вернуть matched=0. */
FVM_API FVM_Result fvm_avm1_movie_level_action(FVM_Context *, const FVM_Value *selector, int create,
                                              FVM_AVM1MovieLevelAction action, void *userdata, int *matched);


/* [GC:] EN: Deliver an event at a safe point for a pinned loader and target, with byte counts.
 * Deliver COMPLETE after content replacement. A nonnull error is required for ERROR.
 * COMPLETE with a null loader applies URL variables to a native numbered target.
 * HTTP status is zero when unavailable. The call may execute listeners synchronously.
 * RU: Доставить событие закреплённым loader и target в безопасной точке, со счётчиками байтов.
 * Вызывать COMPLETE после замены содержимого. Для ERROR нужна ненулевая строка ошибки.
 * COMPLETE с null loader устанавливает переменные URL для нумерованной цели.
 * Нулевой HTTP-статус означает отсутствие данных. Слушатели выполняются синхронно. */
FVM_API FVM_Result fvm_avm1_movie_load_event(FVM_Context *, FVM_Object *, FVM_Object *, unsigned int,
    size_t, size_t, const char *, unsigned int);

#ifdef __cplusplus
}
#endif
#endif
