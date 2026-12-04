/* Copyright (c) 2026 bhgv
 * EN: Shared contracts for the Linux RTMP socket worker and its AMF commands.
 * RU: Общие контракты сетевого потока RTMP в Linux и команд AMF.
 */
#ifndef FVM_LINUX_RTMP_SESSION_INTERNAL_H
#define FVM_LINUX_RTMP_SESSION_INTERNAL_H /* Guard the Linux worker's private state. */

#include "rtmp_sessions.h"
#include "../../src/standard/connection/rtmp_uri.h"
#include <SDL.h>
#include <librtmp/rtmp.h>

#define FVM_RTMP_SESSION_LIMIT 4U         /* Independent application sockets per local movie. */
#define FVM_RTMP_SESSION_WAIT_MS 25        /* Worker poll interval for a new owner request. */
#define FVM_RTMP_SESSION_START_MS 10000U   /* Deadline for TCP and each startup command. */
#define FVM_RTMP_SESSION_IO_SECONDS 2      /* Limit one blocking transport operation after poll. */
#define FVM_RTMP_SESSION_NO_SOCKET (-1)    /* No cancellation descriptor has been installed. */
#define FVM_RTMP_SESSION_FLV_MAX (16UL * 1024UL * 1024UL) /* Prefix budget shared with the VM parser. */
#define FVM_RTMP_SESSION_PACKET_MAX (4UL * 1024UL * 1024UL) /* Maximum one media message. */
#define FVM_RTMP_SESSION_CHUNK_MAX 65536U  /* Limit one synchronous RTMP read. */
#define FVM_RTMP_SESSION_PARTIAL_MAX 16U  /* Number of incomplete interleaved messages. */
#define FVM_RTMP_SESSION_COMMAND_MAX 32768U /* Bound AMF command bodies before decoding. */
#define FVM_RTMP_SESSION_COMMAND_OUT 512U  /* Scratch capacity for a generated command. */
#define FVM_RTMP_SESSION_AMF_DEPTH 8U     /* Bound nested remote command values. */
#define FVM_RTMP_SESSION_CONN_CHANNEL 3   /* Chunk stream carrying connection-level commands. */
#define FVM_RTMP_SESSION_PLAY_CHANNEL 8   /* Chunk stream carrying named play requests. */
#define FVM_RTMP_SESSION_CONN_TRANSACTION 1U /* Transaction assigned to the SDK's connect command. */
#define FVM_RTMP_SESSION_CONN_MESSAGE_ID 0 /* Connection-level message stream ID. */
#define FVM_RTMP_SESSION_UNNUMBERED 0.0    /* Transaction number for messages with no response. */
#define FVM_RTMP_SESSION_ANY_START (-2.0) /* Receive a live stream or a recorded file from its beginning. */
#define FVM_RTMP_SESSION_CONTROL_EOF 1U   /* User Control event identifying exhausted stream data. */
#define FVM_RTMP_SESSION_CONTROL_PING 6U  /* Server ping request. */
#define FVM_RTMP_SESSION_CONTROL_PONG 7U  /* Client ping response. */
#define FVM_RTMP_SESSION_CONTROL_BYTES 6U /* User Control event type and one 32-bit value. */
#define FVM_RTMP_SESSION_FLV_TAG_HEADER 11U /* Type, size, timestamp and reserved stream ID. */
#define FVM_RTMP_SESSION_FLV_PREVIOUS 4U  /* FLV previous-tag-size field. */
#define FVM_RTMP_SESSION_FLV_TIME_HIGH 7U /* High timestamp byte after 24-bit low field. */


/* EN: Mailbox shared by the VM owner and one native worker under sessions.lock.
 * RU: Очередь владельца VM и одного потока под замком sessions.lock. */
typedef struct FVM_RTMPSlot
{
    FVM_DesktopRTMPSessions *owner; /* Enclosing live queue. */
    SDL_Thread *thread;             /* Owned worker handle, joined on the owner thread. */
    unsigned long session;          /* Stable host ticket through worker shutdown. */
    unsigned long play;             /* Latest requested play or zero after cancellation. */
    int interrupt;                  /* Duplicated descriptor for interrupting blocking reads. */
    char endpoint[FVM_RTMP_URI_MAX + 1U]; /* Validated application, owned while the worker is live. */
    char name[FVM_RTMP_SEGMENT_MAX + 1U]; /* Copied request name protected by the queue lock. */
    unsigned char *data;            /* Pending consecutive FLV bytes, owned until a poll takes them. */
    size_t size;                    /* Pending byte count. */
    size_t capacity;                /* Allocated byte capacity. */
    unsigned int play_event;        /* Pending EOF or failure for the current play. */
    unsigned int session_event;     /* Pending terminal connection event. */
    int opened;                     /* A successful connect awaits owner delivery. */
    int cancel;                     /* Owner has invalidated this session. */
    int finished;                   /* Worker has released its socket and left the loop. */
} FVM_RTMPSlot;

struct FVM_DesktopRTMPSessions
{
    const char *grant;                    /* Exact endpoint, null for numeric loopback. */
    SDL_mutex *lock;                       /* Serializes only native mailbox and interrupt descriptor. */
    FVM_RTMPSlot slots[FVM_RTMP_SESSION_LIMIT]; /* Fixed storage borrowed by independent workers. */
};


/* EN: Read a counted AMF command header and its response values.
 * RU: Прочитать заголовок AMF и поля ответа без копирования. */
typedef struct FVM_RTMPReply
{
    AVal method;        /* Borrowed AMF command name. */
    AVal code;          /* Borrowed status string from the command object. */
    double transaction; /* Identifier or zero for unsolicited statuses. */
    double stream;      /* Numeric stream ID returned by createStream. */
} FVM_RTMPReply;


/* EN: One worker's unshared protocol state.
 * RU: Состояние протокола, принадлежащее одному потоку. */
typedef struct FVM_RTMPReceiver
{
    FVM_RTMPSlot *slot;       /* Borrowed mailbox; mutable mailbox fields require its lock. */
    RTMP *link;              /* Worker-owned librtmp socket and decoder. */
    char url[FVM_RTMP_URI_MAX + 1U]; /* SDK borrows and may modify its counted URL. */
    unsigned long play;      /* Most recently started logical play. */
    unsigned long txn;       /* Last command transaction issued by this worker. */
    unsigned long creating;  /* Outstanding createStream request, or zero. */
    int stream;              /* Server message stream identifier or zero between plays. */
    int opened;              /* Application connection accepted. */
    size_t transferred;      /* All bytes published for active play, including FLV framing. */
    Uint32 pending_at;       /* SDL clock when connect/createStream was queued. */
} FVM_RTMPReceiver;


/* EN: Initialize a connected plain RTMP socket with bounded startup I/O.
 * RU: Установить обычное соединение RTMP с ограниченным временем запуска. */
int fvm_rtmp_socket_open(FVM_RTMPReceiver *receiver);


/* EN: Clear the duplicate descriptor before releasing the SDK socket.
 * RU: Освободить дублированный дескриптор до сокета SDK. */
void fvm_rtmp_socket_close(FVM_RTMPReceiver *receiver);


/* EN: Wait for an RTMP packet or a bounded request poll timeout.
 * RU: Дождаться пакета RTMP или очередного опроса запросов. */
int fvm_rtmp_socket_ready(FVM_RTMPReceiver *receiver);


/* EN: Decode the first command and its status in one borrowed AMF0 message.
 * RU: Разобрать первую команду и статус из заимствованного сообщения AMF0. */
int fvm_rtmp_decode_reply(const char *body, size_t size, FVM_RTMPReply *out);


/* EN: Send one packet-bounded AMF0 command. The worker borrows name for play.
 * RU: Передать ограниченную команду AMF0. Имя name заимствуется для play. */
int fvm_rtmp_send_command(RTMP *link, const char *command, unsigned long transaction, int stream,
    const char *name, double argument);


/* EN: Compare a counted SDK string with a terminated literal.
 * RU: Сравнить строку SDK заданной длины с литералом. */
int fvm_rtmp_value_is(const AVal *value, const char *literal);


/* EN: Convert one native RTMP media or aggregate packet to consecutive FLV bytes.
 * RU: Преобразовать пакет медиа или агрегат RTMP в последовательные байты FLV. */
int fvm_rtmp_append_media(FVM_RTMPReceiver *receiver, const RTMPPacket *packet);


/* EN: Worker entry point. Own the application socket until remote or local close.
 * RU: Точка входа рабочего потока, владеющего сокетом приложения. */
int fvm_rtmp_receive_thread(void *userdata);
#endif
