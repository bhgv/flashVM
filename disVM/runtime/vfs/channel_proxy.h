/* Copyright (c) 2026 bhgv
 * [GC:] EN: Local channel references and UniBus ops of a scoped Dis call.
 * RU: Локальные ссылки каналов и операции UniBus в пределах вызова Dis.
 */
#ifndef DVM_CHANNEL_PROXY_H
#define DVM_CHANNEL_PROXY_H
#include "channel_bus.h"
#include "cancel.h"
#include "returned_proxy.h"
#include "flashvm/srecord.h"

typedef struct DVM_LiveFields DVM_LiveFields; /* Caller-owned live field table. */

struct Channel; /* Dis heap object; never shared with the transport. */
typedef struct DVM_ChannelRoute DVM_ChannelRoute; /* Native immutable provider-side capability table. */


/* [GC:] EN: State owned by the active caller or its local decoder.
 * RU: Состояние принадлежит активному вызывающему или его декодировщику. */
typedef struct DVM_CallChannels
{
    struct Channel *objects[DVM_CHANNEL_BUS_SLOTS]; /* Owned and rooted until release. */
    DVM_ChannelSchema schemas[DVM_CHANNEL_BUS_SLOTS]; /* Exact exported or imported element types. */
    DVM_LiveFields *live_fields; /* Owned field table on a negotiated reverse route. */
    DVM_Cancel *live_scope; /* Borrowed stable identity of the local field service. */
    DVM_Provider *live_peer; /* Borrowed endpoint while decoding a channel element. */
    const unsigned char *live_token; /* Borrowed module lease token, NULL on the reverse PID route. */
    DVM_ChannelRoute *route; /* Owned decoding route until published to the call. */
    size_t count; /* Number of live entries. */
    int returning; /* Provider may encode only capabilities from the active call. */
    int resolving; /* Caller resolves reply keys to already exported originals. */
    DVM_Cancel *message; /* Borrowed exact provider scope while moving channel values. */
    DVM_Provider *reverse; /* Owned reverse Styx root of provider message service. */
    DVM_Provider *forward; /* Owned module UniBus endpoint for token-based imports. */
    DVM_Provider *control; /* Owned provider publication anchor for nested sends. */
    struct DVM_MessageImports *message_imports; /* Owned reverse message proxy cache. */
    int message_owner; /* Published provider lease, with reverse message grants. */
    DVM_ReturnedLease *persistent; /* Borrowed lease for nested message keys. */
    DVM_ReturnedImport *imports; /* Borrowed caller-owned persistent result staging. */
} DVM_CallChannels;

/* EN: Capture an exact reverse grant directory in cancellable native I/O.
 * RU: Захватить каталог точной встречной выдачи в отменяемой нативной операции. */
DVM_Provider *dvm_channel_grant_capture(DVM_Provider *root, uint32_t pid);


/* EN: Release all channel roots on the same admitted Dis resident.
 * RU: Снять все корни каналов на том же допущенном исполнителе Dis. */
void dvm_call_channels_release(DVM_CallChannels *channels);


/* [GC:] EN: Drop unpublished caller capabilities from first through the live tail.
 * RU: Освободить неопубликованные полномочия клиента от first до конца таблицы. */
void dvm_call_channels_truncate(DVM_CallChannels *channels, size_t first);

/* EN: Encode a borrowed channel of the declared type or nil. Retain each exported original.
 * RU: Кодировать заимствованный канал объявленного типа либо nil. Удержать каждый исходный канал. */
int dvm_call_channel_encode(DVM_CallChannels *channels, const char *type, void *value,
    void *bytes, size_t capacity, size_t *size);


/* EN: Decode a channel capability into an owned local proxy, reusing aliases.
 * RU: Декодировать полномочие в собственный локальный прокси, повторяя ссылки. */
int dvm_call_channel_decode(DVM_CallChannels *channels, const char *type,
    const FVM_SRecord *record, void **result);


/* EN: Publish the prepared immutable native route before running the provider's Dis.
 * RU: Опубликовать готовый нативный маршрут до запуска Dis провайдера. */
int dvm_call_channels_install(DVM_CallChannels *channels);


/* EN: Retain or release a native route across inherited process environments.
 * RU: Удержать или освободить маршрут в наследуемых окружениях процессов. */
int dvm_channel_route_retain(DVM_ChannelRoute *route);
void dvm_channel_route_release(DVM_ChannelRoute *route);


/* EN: Revoke operations and clear the call owner's slot, leaving child pins valid.
 * RU: Отозвать операции и обнулить слот владельца, сохранив ссылки дочерних потоков. */
void dvm_channel_route_end(DVM_ChannelRoute **route);


/* EN: Test an already validated live Channel for the private proxy mover.
 * RU: Проверить, использует ли проверенный живой Channel прокси-обработчик. */
int dvm_call_channel_is_proxy(struct Channel *channel);

/* EN: Allocate one managed proxy with its route left private for staged migration.
 * RU: Выделить управляемый прокси с маршрутом, который ещё предстоит подключить при переносе. */
struct Channel *dvm_channel_proxy_create(void);


/* EN: Forward one blocking Dis operation. On receive, set the mapped destination.
 * RU: Передать блокирующую операцию Dis. При приёме записать mapped назначение. */
void dvm_call_channel_operate(struct Channel *channel, const void *cell, int recv, void *operand);


/* EN: One already captured guard of a remote selection.
 * RU: Одна уже захваченная ветка удалённой операции выбора. */
typedef struct DVM_ProxyGuard
{
    struct Channel *channel; /* Borrowed, live proxy from the active frame. */
    void *operand; /* Mapped receive destination or borrowed send value. */
    unsigned index; /* Original Dis alt arm number. */
    int recv; /* True for receive. */
} DVM_ProxyGuard;


/* EN: Select one guard over UniBus. Return its original index or the fallback.
 * RU: Выбрать одну ветку через UniBus. Вернуть её индекс или запасную ветку. */
unsigned dvm_call_channel_alt(const DVM_ProxyGuard *guards, unsigned count, int block);


/* EN: Offer the first selected route's guards together for one source-clock window.
 * Return the original guard index, or fallback only after authoritative refusal.
 * RU: Предложить ветки первого выбранного маршрута на один интервал его часов.
 * Вернуть исходный индекс либо fallback только после ответа об отсутствии передачи. */
unsigned dvm_call_channel_alt_window(const DVM_ProxyGuard *guards, unsigned count, unsigned fallback);


/* EN: Drain one bounded round on the current caller, restoring GC wait mode.
 * RU: Выполнить один ограниченный проход у клиента, восстановив ожидание GC. */
int dvm_call_channel_progress(DVM_ChannelBus *bus, DVM_CallChannels *channels, int *native);

#endif
