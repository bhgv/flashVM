/* Copyright (c) 2026 bhgv
 * EN: Shared controller state for queueing, coordination and private batch workers.
 * RU: Состояние очереди, согласования и работников пакетов.
 */
#ifndef STYXRPC_MESSAGE_LANES_INTERNAL_H
#define STYXRPC_MESSAGE_LANES_INTERNAL_H
#include "styxrpc/message_lanes.h"
#include "order.h"

#define LANE_DATA 1U    /* One ordered packet follows. / Далее одна запись. */
#define LANE_INVITE 2U  /* Reserve the receiving epoch. / Предложение эпохи. */
#define LANE_READY 3U   /* Epoch accepted with overtaking credit. / Принятие с кредитом. */
#define LANE_REFUSE 4U  /* Request base delivery for this epoch. / Попросить доставку по базе. */
#define LANE_DROP 5U    /* Retire an unanswered invite. / Отозвать предложение. */
#define LANE_PROBE 6U   /* Base-port round-trip sample request. / Запрос замера RTT. */
#define LANE_ECHO 7U    /* Echo an exact probe identifier. / Подтверждение замера. */
#define LANE_INVITE_BYTES 33U /* Action, ID, tag, first ordinal, count and byte extent. / Размер предложения. */
#define LANE_REPLY_BYTES 13U  /* Action, ID and credit. / Размер ответа. */
#define LANE_PACKET_MAX (STYXRPC_MESSAGE_PAYLOAD_MAX - 1U) /* One byte for LANE_DATA. / Байт команды. */
#define LANE_BODY_MAX STYXRPC_MESSAGE_LANES_PAYLOAD_MAX /* Safe body bound. / Полезная нагрузка. */
#define LANE_RECORD_LIMIT (LANE_BODY_MAX + FVM_SRECORD_INTEGER_MAX) /* Body plus tag for decoder. / Данные и тег. */

typedef struct LanePacket
{
    struct LanePacket *next;      /* Next original packet. / Следующая запись. */
    uint64_t queued_ms;           /* Monotonic insertion time. / Момент постановки. */
    uint64_t ordinal;             /* Assigned once by the order LANE. / Присвоенный номер. */
    size_t size;                  /* Encoded packet bytes. / Байты записи. */
    unsigned char bytes[];        /* Exact immutable ordered frame. / Неизменная запись. */
} LanePacket;

typedef struct LaneEpoch
{
    uint64_t id;                 /* Directional batch incarnation. / Эпоха направления. */
    uint64_t first;              /* First included ordinal. / Первый порядковый номер. */
    uint32_t tag;                /* Single selected application tag. / Выбранный тег. */
    uint32_t count;              /* Number of complete packets. / Число записей. */
    size_t length;               /* Encoded byte extent. / Длина в байтах. */
    uint32_t credit;             /* Number of records allowed to overtake. / Число обгоняющих записей. */
    size_t position;             /* Worker byte offset in current TX node or RX buffer. / Позиция работника. */
    unsigned char *bytes;        /* Owned receive staging buffer. / Буфер приёмника. */
    size_t *offsets;              /* Worker-populated receive boundaries. / Границы принятых записей. */
    LanePacket *cursor;           /* Worker-only scan of immutable TX nodes. / Курсор списка отправки. */
    StyxRpcBulkTcp *tcp;          /* Owned exact-length transport. / Свой транспорт. */
    struct StyxRpcMessageLanes *owner; /* Borrowed for worker signalling. / Контекст сигнала. */
    LanePacket *first_packet;     /* Owned replay FIFO for the sender. / Очередь повтора. */
    uint64_t offered_ms;         /* Sender time when queued. / Момент постановки. */
    unsigned reply;              /* READY/REFUSE pending on RX or received on TX. / Ответ. */
    int announced;              /* Receiver's reply already queued. / Ответ в очереди. */
} LaneEpoch;

typedef struct LaneTag
{
    uint32_t id;           /* Allowed application tag. / Разрешённый тег. */
    uint64_t ordinal;      /* Next outbound number. / Следующий номер отправки. */
    uint64_t retry_after;  /* Next offer time following a failure. / Пауза после отказа. */
    LanePacket *head;      /* Unscheduled records for this tag. / Записи этого тега. */
    LanePacket **tail;     /* Append link for this tag. / Хвост очереди тега. */
    LanePacket *replay;    /* Exact original records that must use base. / Записи для повтора по базе. */
    LaneEpoch *tx;         /* Active offer or transfer. / Предложение или отправка. */
    LaneEpoch *rx;         /* Active accepted receive epoch. / Входящая эпоха. */
} LaneTag;

struct StyxRpcMessageLanes
{
    StyxRpcMessageLanesConfig config; /* Retained settings without borrowed input arrays. / Скопированные настройки. */
    StyxRpcMessagePort *port;     /* One borrowed carrier owner. / Один порт владельца. */
    StyxOrder *order;             /* Ordered send and receive state for all configured tags. / Порядок тегов. */
    LaneTag *tags;                /* Allowed tags, queues and directional epochs. / Состояние тегов. */
    unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES]; /* Per-session shared secret. / Ключ сессии. */
    char listen_address[46];      /* Copied IPv4/IPv6 literal including NUL. / Локальный IP. */
    char peer_address[46];        /* Copied destination literal including NUL. / IP назначения. */
    size_t base_next;             /* Round-robin tag for base sending. / Следующий тег базы. */
    size_t batch_next;            /* Round-robin tag for offering epochs. / Следующий тег пакета. */
    size_t queued_bytes;         /* Encoded bytes including retained active batch. / Байты с активным пакетом. */
    size_t high_bytes;           /* Per-tag batch byte trigger, 0 off. / Порог байтов тега. */
    size_t queued_records;       /* Records still pending scheduling. / Записи в общей очереди. */
    uint64_t outbound_id;        /* Last locally assigned epoch. / Последняя локальная эпоха. */
    uint64_t inbound_id;         /* Last peer epoch, retired or active. / Последняя удалённая эпоха. */
    uint64_t probe_id;           /* Latest local probe identity. / Последний местный замер. */
    uint64_t peer_probe;         /* Latest peer probe identity. / Последний удалённый замер. */
    uint64_t probe_since;        /* Time the current probe entered the base port. / Время постановки. */
    uint64_t probe_next;         /* Earliest next sample attempt. / Следующий замер. */
    uint64_t rtt_ms;             /* Last completed base-port sample. / Последний RTT порта. */
    uint64_t rtt_until;          /* Last instant that sample can trigger a batch. / Срок выборки. */
    LaneEpoch *tx;               /* Stable outbound slots through worker join. / Слоты отправки. */
    LaneEpoch *rx;               /* Stable inbound slots through worker join. / Слоты приёма. */
    size_t capacity;             /* Allocated slots in each direction. / Слоты на направление. */
    size_t send_limit;           /* Peer-advertised outgoing maximum. / Допуск отправки. */
    size_t receive_limit;        /* Total incoming encoded staging budget. / Общий бюджет приёма. */
    size_t receive_bytes;        /* Encoded bytes charged to active RX slots. / Байты входящих пакетов. */
    size_t tx_active;             /* Occupied TX slots. / Занятые исходящие слоты. */
    int parallel;               /* Optional registration requested locally. / Локальная возможность. */
    int advertised;             /* Local limit queued to a supporting peer. / Лимит отправлен. */
    int peer_parallel;           /* Unknown 0, absent -1 or advertised 1. / Возможность пары. */
    int peer_limit_seen;         /* Peer capacity set once. / Лимит пары получен. */
    int probing;                 /* One sent probe awaiting a reply. / Ожидание ответа. */
    int probe_echoed;            /* The reply arrived before the next owner step. / Пришёл ответ. */
    int echo_pending;            /* Peer probe reply awaiting space. / Ответ ожидает очереди. */
    int failed;                  /* Terminal coordinator failure. / Необратимый сбой. */
};

/* EN/RU: Queue one framed record on the borrowed base port. / Поставить запись в очередь порта. */
StyxRpcStatus styxrpc_lanes_base(StyxRpcMessageLanes *, const LanePacket *);
/* EN/RU: Admit one complete packet and deliver ready records on its tag. / Принять и выдать готовые записи тега. */
int styxrpc_lanes_deliver(StyxRpcMessageLanes *, const void *, size_t);
/* EN/RU: Reorder an already classified complete frame. / Восстановить порядок проверенной записи. */
int styxrpc_lanes_order(StyxRpcMessageLanes *, uint32_t, const void *, size_t);
/* EN/RU: Find a configured tag or return NULL. / Найти разрешённый тег либо вернуть NULL. */
LaneTag *styxrpc_lanes_tag(const StyxRpcMessageLanes *, uint32_t);
/* EN/RU: Close the batch transport and free its byte buffer. Leaves the retry list owned by caller. / Закрыть TCP и освободить буфер. */
void styxrpc_lanes_release(LaneEpoch *);
/* EN/RU: Prepare the TCP endpoint for the exact authorized epoch. / Создать конец TCP для данной эпохи. */
int styxrpc_lanes_tcp(StyxRpcMessageLanes *, LaneEpoch *, int sender);
/* EN/RU: Validate/route one profile message on its owner. / Принять запись профиля в потоке владельца. */
int styxrpc_lanes_recv(StyxRpcMessagePort *, void *, const void *, size_t);
/* EN/RU: Route an existing TCP control record by epoch. / Направить запись TCP по эпохе. */
int styxrpc_lanes_tcp_recv(StyxRpcMessagePort *, void *, const void *, size_t);
/* EN/RU: Advance control and batch delivery without a network wait. / Обслужить управление без ожидания сети. */
StyxRpcStatus styxrpc_lanes_control(StyxRpcMessageLanes *, uint64_t);
/* EN/RU: Free exact packets, adjusting the owner byte count. / Освободить записи и скорректировать счётчик. */
void styxrpc_lanes_discard(StyxRpcMessageLanes *, LanePacket *);
/* EN/RU: Queue an exact batch invitation on the bound port. / Поставить точное предложение в порт. */
StyxRpcStatus styxrpc_lanes_offer(StyxRpcMessageLanes *, const LaneEpoch *);
/* EN/RU: Negotiate pool size only with a peer declaring the optional type. / Согласовать число каналов. */
StyxRpcStatus styxrpc_lanes_parallel_step(StyxRpcMessageLanes *);
/* EN/RU: Find a free slot or one exact live epoch by ID (zero selects a free slot). / Найти слот по ID. */
LaneEpoch *styxrpc_lanes_epoch(LaneEpoch *, size_t, uint64_t);
/* EN/RU: Schedule bursts and one base record across configured tags. / Обслужить пакеты и одну базовую запись. */
StyxRpcStatus styxrpc_lanes_schedule(StyxRpcMessageLanes *, uint64_t);

#endif
