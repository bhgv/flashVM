/* Copyright (c) 2026 bhgv
 * EN: Adaptive delivery of ordered UniBus messages over a base port and dedicated TCP/TLS batches.
 * RU: Адаптивная доставка сообщений UniBus через основной порт и отдельные пакеты TCP/TLS.
 */
#ifndef STYXRPC_MESSAGE_LANES_H
#define STYXRPC_MESSAGE_LANES_H
#include "styxrpc/bulk_tcp.h"
#include "styxrpc/messages.h"
#include "flashvm/sorder.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_MESSAGE_LANES_TYPE "styxrpc.unibus.lanes" /* Base port coordination and data. / Управление и данные. */
#define STYXRPC_MESSAGE_LANES_VERSION 1U                /* Negotiated schema version. / Версия схемы. */
#define STYXRPC_MESSAGE_LANES_TYPES 2U                  /* Lane and TCP control registrations. / Две регистрации. */
#define STYXRPC_MESSAGE_LANES_PARALLEL_TYPE "styxrpc.unibus.lanes.parallel" /* Optional capability. / Возможность. */
#define STYXRPC_MESSAGE_LANES_PARALLEL_VERSION 1U        /* Slot count schema. / Схема числа каналов. */
#define STYXRPC_MESSAGE_LANES_PAYLOAD_MAX (STYXRPC_MESSAGE_PAYLOAD_MAX - 1U - FVM_SORDER_PREFIX_MAX - 3U * FVM_SRECORD_INTEGER_MAX) /* Per ordered body. / Данные записи. */

typedef struct StyxRpcMessageLanes StyxRpcMessageLanes; /* Owner-thread controller. / Контроллер владельца. */

typedef struct StyxRpcMessageLanesConfig
{
    const char *listen_address;     /* Numeric local TCP bind address. / Локальный IP. */
    const char *peer_address;       /* Numeric destination address. / IP назначения. */
    const unsigned char *session_key; /* Fresh shared 32 bytes from trusted setup. / Новый общий ключ сессии. */
    unsigned side;                 /* Opposite peers choose 0 and 1. / Стороны выбирают 0 и 1. */
    const uint32_t *tags;          /* Borrowed at create, copied allowed application tags. / Разрешённые теги. */
    size_t tag_count;              /* Number of unique nonzero tags. / Число уникальных ненулевых тегов. */
    size_t queue_bytes;            /* Maximum retained encoded TX bytes, including retries. / Байты очереди. */
    size_t batch_bytes;            /* Maximum encoded bytes in one incoming or outgoing batch. / Байты пакета. */
    uint32_t batch_records;        /* Maximum records per batch. / Записи пакета. */
    uint32_t reorder_window;       /* Maximum forward displacement per tag. / Окно перестановки. */
    uint32_t high_records;         /* Enable at this many pending records, or 0 to disable. / Порог по очереди. */
    uint32_t high_age_ms;          /* Enable at this wait in milliseconds, or 0 to disable. / Порог задержки. */
    uint32_t high_rtt_ms;          /* Round-trip trigger in milliseconds, or 0 to disable. / Порог RTT. */
    uint32_t probe_interval_ms;    /* Positive probe spacing if RTT trigger enabled. / Интервал замеров. */
    uint32_t retry_ms;             /* Pause new offers after refusal or failure. / Пауза после отказа. */
    size_t io_buffer_bytes;        /* Per-worker application buffer in bytes. / Буфер работника. */
    int idle_ms;                   /* TCP setup and socket inactivity timeout. / Тайм-аут сокета в мс. */
    int (*recv)(void *, uint32_t tag, uint64_t ordinal, const void *, size_t); /* Owner callback, 1 accepts. / Приём. */
    void (*notify)(void *);        /* Optional worker signal, no port calls. / Сигнал работника. */
    void *state;                   /* Borrowed until close. / Заимствуется до close. */
} StyxRpcMessageLanesConfig;


/* EN: Copy config and return an owned controller or NULL on invalid config/allocation failure.
 * No socket or worker starts here. The application owns the callback state through close.
 * RU: Скопировать config, вернуть свой контроллер либо NULL при неверных настройках/сбое.
 * Сокеты и работники пока не запускаются. Контекст колбэков действует до close. */
StyxRpcMessageLanes *styxrpc_message_lanes_create(const StyxRpcMessageLanesConfig *config);


/* EN: Write two registrations into types with distinct nonzero send tags. Copy them into the
 * base port spec, on both ends. Return 1 on success. Controller must outlive the registrations.
 * RU: Записать в types две регистрации с разными ненулевыми тегами отправки. Добавить их
 * в настройки обоих концов базового порта. Вернуть 1 при успехе. Контроллер живёт дольше регистраций. */
int styxrpc_message_lanes_types(StyxRpcMessageLanes *lanes,
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES], uint32_t lane_tag, uint32_t tcp_tag);


/* EN: Before binding the controller, reserve up to max_lanes per direction and
 * cap incoming encoded staging at receive_bytes. Return 1 and write a third
 * registration to capability, or return 0 without changing either object.
 * The nonzero send_tag must be free on the port. Both peers must advertise the
 * extra registration to use multiple lanes. One epoch per application tag.
 * RU: До привязки контроллера выделить до max_lanes каналов на направление
 * и ограничить входной буфер receive_bytes. При успехе вернуть 1 и заполнить
 * третью регистрацию capability. Ненулевой send_tag свободен в порту.
 * Несколько каналов работают, когда обе стороны добавили эту регистрацию. */
int styxrpc_message_lanes_parallel(StyxRpcMessageLanes *lanes, uint32_t max_lanes,
    size_t receive_bytes, uint32_t send_tag, StyxRpcMessageType *capability);


/* EN: Configure an additional per-tag byte-pressure trigger before the first
 * step. Zero disables it; a positive encoded-byte threshold must fit one
 * configured batch. This is a scheduling threshold, never a message size quota.
 * RU: Настроить дополнительный порог давления по байтам тега до первого step.
 * Ноль выключает; положительный порог кодированных байтов должен помещаться
 * в настроенный пакет. Это порог планирования, не предел размера сообщения. */
int styxrpc_message_lanes_size_trigger(StyxRpcMessageLanes *lanes, size_t high_bytes);


/* EN: Queue a copy on an allowed application tag at monotonic now_ms. OK owns the copy,
 * MORE means the byte budget is occupied, INVALID means invalid input or terminal error.
 * Owner thread only. No transport I/O. Keeps the same ordinal across retry and fallback.
 * RU: Скопировать запись разрешённого тега с монотонным now_ms. OK сохраняет копию,
 * MORE означает занятый бюджет, INVALID — ошибку. Только владелец, без сетевого I/O. */
StyxRpcStatus styxrpc_message_lanes_send(StyxRpcMessageLanes *lanes, uint32_t tag,
    const void *bytes, size_t size, uint64_t now_ms);


/* EN: Advance the controller from the base port owner, outside callbacks, at monotonic now_ms.
 * OK means local work progressed, MORE means wait or drive the port, INVALID is terminal.
 * Drive the normal message port separately. No wire wait. Use next_delay after MORE.
 * RU: Продвинуть обмен из владельца port вне колбэков с монотонным now_ms. OK — продвижение,
 * MORE — ожидание или обработка порта, INVALID — сбой. Цикл порта работает отдельно. */
StyxRpcStatus styxrpc_message_lanes_step(StyxRpcMessageLanes *lanes, StyxRpcMessagePort *port,
    uint64_t now_ms);


/* EN: After step returns MORE, get milliseconds until the next future controller
 * deadline, or -1 to wait exclusively for port, worker or application notification.
 * A deadline already attempted by step is not a polling interval: blocked output
 * must wait for credit. Owner only; use the same monotonic clock as step.
 * RU: После MORE получить миллисекунды до ближайшего будущего срока контроллера
 * или -1 для ожидания только сигнала порта, работника либо приложения.
 * Уже обработанный срок не становится интервалом опроса: при заполнении
 * выхода ждать кредита. Только владелец, те же монотонные часы, что в step. */
int styxrpc_message_lanes_next_delay(const StyxRpcMessageLanes *lanes, uint64_t now_ms);


/* EN: Retire port registrations first, then consume lanes and join its data workers. NULL is harmless.
 * RU: Сначала снять регистрации порта, затем освободить lanes и дождаться работников. NULL допустим. */
void styxrpc_message_lanes_close(StyxRpcMessageLanes *lanes);

#ifdef __cplusplus
}
#endif
#endif
