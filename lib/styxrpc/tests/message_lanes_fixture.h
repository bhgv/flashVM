/* Copyright (c) 2026 bhgv
 * EN: Shared fixtures for the independent UniBus message lane owners.
 * RU: Общие данные теста независимых владельцев каналов UniBus.
 */
#ifndef STYXRPC_TEST_MESSAGE_LANES_H
#define STYXRPC_TEST_MESSAGE_LANES_H
#include "styxrpc/message_lanes.h"

#define BURST 8U                /* Records in each lane batch. / Записей в пакете. */
#define TOTAL (BURST + 2U)      /* Batch, one overtaker and one that waits for credit. / Пакет и две следующие записи. */
#define BODY 503U               /* Application bytes per record. / Байты записи. */
#define HEAVY 7U                /* Selected application tag. / Тег пакета. */
#define LIGHT 9U                /* Unrelated application tag. / Независимый тег. */
#define CAPS (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Control TCP capabilities. / Возможности TCP. */
#define COUNT_PRESSURE 0        /* Trigger by queued count. / Порог записей. */
#define AGE_PRESSURE 1          /* Trigger by oldest age. / Порог возраста. */
#define BYTE_PRESSURE 2         /* Trigger single large packet by bytes. / Порог по байтам. */
#define HEAVY_BODY 4096U        /* Large first packet. / Первая крупная запись. */
#define REFUSAL 3               /* Receiver refuses the size budget. / Отказ по размеру. */
#define WRONG_KEY 4             /* TLS failure after accepting the batch. / Сбой TLS. */
#define NO_PRESSURE 5           /* All triggers disabled. / Все пороги выключены. */
#define MISSING_REPLY 6         /* READY delayed past the deadline. / READY опоздал. */
#define RTT_PRESSURE 7          /* Trigger by a delayed base-port round trip. / Порог RTT. */
#define PARALLEL_RUN 8          /* One of two simultaneous lanes times out. / Тайм-аут одного из двух. */
#define STAGING_PRESSURE 9      /* The second epoch exceeds aggregate RX budget. / Второй пакет выходит за бюджет. */
#define SINGLE_PEER 10           /* Only one endpoint advertises parallel support. / Возможность объявляет один узел. */
#define ASYMMETRIC 11           /* Both advertise, with capacities two and one. / Вместимости два и один. */
#define PARALLEL_TYPES (STYXRPC_MESSAGE_LANES_TYPES + 1U) /* Includes optional registration. / С новой схемой. */
#define IDLE_MS 3000U           /* Application and test transport deadline. / Тайм-аут. */
#define AGE_BOUND 10000U        /* Age threshold for a virtual timestamp. / Возраст с тестовыми часами. */

typedef struct Fixture
{
    StyxRpcMessageLanes *lanes;  /* Owned exchange controller. / Контроллер обмена. */
    StyxRpcMessagePort *port;    /* Port of this owner. / Порт владельца. */
    StyxRpcMessageType original[PARALLEL_TYPES]; /* Receivers wrapped by the observer. / Колбэки. */
    uint64_t heavy;             /* Next expected heavy record. / Следующий номер пакета. */
    uint64_t light;             /* Next expected independent record. / Следующий независимый номер. */
    uint64_t epoch;             /* Latest received invitation ID. / Последняя входящая эпоха. */
    int provider;               /* 1 in provider process. / 1 на сервере. */
    int mode;                   /* Scenario selector. / Сценарий. */
    unsigned invites;           /* Received epoch invitations. / Предложения эпох. */
    unsigned finishes;          /* Received exact TLS acknowledgements. / Подтверждения TLS. */
    unsigned aborts;            /* Received TCP ABORTs. / Отмены TCP. */
    unsigned refusals;          /* Received lane REFUSE. / Отказы канала. */
    unsigned drops;             /* Received lane DROP. / Снятые предложения. */
    unsigned echoes;            /* Received probe replies. / Ответы на замеры. */
    unsigned overtakes;         /* Base record reached the port before its predecessor. / Обгоны. */
    unsigned unrelated;         /* Independent tag delivered while the batch was pending. / Прогресс другого тега. */
    unsigned peak_lanes;        /* Most simultaneous TCP accepts awaiting retirement. / Максимум открытых каналов. */
    unsigned live_lanes;        /* Accepted outgoing epochs awaiting DONE/ABORT. / Активные исходящие эпохи. */
    uint32_t peer_limit;        /* Limit received on the optional registration. / Лимит пары. */
    size_t types_count;         /* Number of declared message registrations. / Число схем порта. */
    uint64_t stalled;           /* First ACCEPT deliberately withheld. / Задержанный первый ACCEPT. */
    unsigned char accept[STYXRPC_BULK_CONTROL_BYTES]; /* Delayed ACCEPT for deterministic overtaking. / Отложенный ACCEPT. */
    unsigned char ready[13];    /* Delayed lane READY. / Отложенный READY. */
    int delayed;                /* Observer owns one pending ACCEPT. / Один ожидающий ACCEPT. */
    int late;                   /* Observer owns one held READY. / Один отложенный READY. */
    uint64_t clock_advance;     /* Advance the test clock after holding READY. / Сдвиг тестовых часов. */
    int failed;                 /* Data or controller failure. / Ошибка данных либо контроллера. */
} Fixture;



/* EN: Own the provider port until its peer disconnects. Return 1 on setup success.
 * RU: Владеть портом сервера до отключения пары. Вернуть 1 при успешной настройке. */
int lanes_test_serve(Fixture *, int fd, const unsigned char *key);

/* EN: Run the client endpoint on fd. Return 1 after the expected exchanges complete.
 * RU: Выполнить клиентский сценарий на fd. Вернуть 1 после ожидаемых обменов. */
int lanes_test_call(Fixture *, int fd, const unsigned char *key);

#endif
