/* Copyright (c) 2026 bhgv
 * EN: Stage AVM1 NetConnection and NetStream and feed attached Video surfaces.
 * RU: Установить NetConnection и NetStream AVM1 и обновлять связанные поверхности Video.
 */
#ifndef FVM_NET_STREAM_HPP
#define FVM_NET_STREAM_HPP /* Private FLV playback and owner polling boundary. */
#include "connections.hpp"
#include "flv_playback.hpp"

#define FVM_NET_CLASS_VERSION 0x0080U        /* NetConnection and NetStream become visible in SWF 6. */
#define FVM_NET_FILE_PLAY_VERSION 7U         /* Local or HTTP FLV playback first available in SWF 7. */
#define FVM_NET_INITIAL_BUFFER_MS 100.0   /* Default minimum buffered time for the playhead. */
#define FVM_NET_MAX_VIDEO_TARGETS 16U       /* Bound raster copies retained by one stream. */
#define FVM_NET_CONNECTION_CALLBACK_ID 5100UL /* Stable beginning of local connection IDs. */
#define FVM_NET_STREAM_CALLBACK_ID 5110UL   /* Stable beginning of FLV stream IDs. */


/* EN: Distinguish the initial buffer from a refill after playback has stalled.
 * RU: Отличать начальное заполнение буфера от пополнения после остановки. */
enum FVM_NetStreamBuffer
{
    FVM_NET_BUFFER_INITIAL, /* No buffer has permitted playback for the current source. */
    FVM_NET_BUFFER_READY,   /* The playhead can consume the buffered media. */
    FVM_NET_BUFFER_STARVED  /* Playback consumed the available media before transfer completion. */
};


/* [GC:] EN: Own native file playback. The list is weak and only accessed on the VM owner.
 * RU: Владеть воспроизведением файла. Список слабый и доступен только владельцу VM. */
struct FVM_NetStreamState
{
    FVM_NetStreamState *next;      /* Next surviving native stream on this context. */
    FVM_Object *object;            /* [GC:] Borrowed owning script object; list does not retain it. */
    FVM_Object *connection;        /* [GC:] Also retained by the object's private connection property. */
    FVM_Object *targets;           /* [GC:] Also retained by the object's private video list. */
    FVM_FLVPlayback media;         /* Owned playback file, index and decoder. */
    double time;                   /* Last committed media time in milliseconds. */
    unsigned long generation;      /* Invalidates in-flight callback continuations on close or play. */
    double buffer_ms;              /* Desired delay before beginning or resuming the playhead. */
    double sampled;                /* Last monotonic system-clock sample in milliseconds. */
    bool ticking;                  /* Clock can advance until paused or the last packet is shown. */
    bool paused;                   /* User pause overrides clock advancement. */
    bool source_complete;          /* The successful transport completion has been processed. */
    FVM_NetStreamBuffer buffering; /* The playhead waits in the initial and starved states. */
    bool metadata_sent;            /* The indexed metadata was dispatched or discarded. */
    bool seeking;                  /* Decode towards time even while paused. */
    bool seek_notify;              /* An explicit seek still needs a completion event. */

    FVM_NetStreamState(FVM_Object *owner, FVM_Object *connection, FVM_Object *targets);
};

namespace fvm_net
{
/* [GC:] EN: Publish both standard classes into the staged globals.
 * RU: Подготовить оба стандартных класса для регистрации. */
FVM_Result stage(FVM_Context *context, fvm_connections::Properties &globals);

/* [GC:] EN: Validate a native stream receiver on this context, borrowing its live state.
 * RU: Проверить получателя NetStream и заимствовать его состояние. */
FVM_NetStreamState *state(FVM_Context *context, FVM_Object *object);

/* [GC:] EN: Publish one optional onStatus callback using an owned event object.
 * RU: Вызвать необязательный onStatus с управляемым объектом события. */
FVM_Result status(FVM_Context *context, FVM_Object *target, const char *code, bool error,
    const FVM_Value *details = 0);

/* [GC:] EN: Drop playback, invalidate queued data serials and keep attachment edges.
 * RU: Сбросить воспроизведение и ожидающие данные, сохранив связи с Video. */
void close(FVM_NetStreamState &stream);

/* EN: Sample the player's monotonic clock without callback invocation.
 * RU: Считать монотонное время плеера без вызовов скрипта. */
double clock();

/* [GC:] EN: Read a FLV chunk or terminal GET update for a validated pending serial.
 * RU: Принять очередную часть FLV или завершение GET после проверки serial. */
FVM_Result received(FVM_Context *context, FVM_Object *target, const void *bytes, size_t count, unsigned int phase);

/* [GC:] EN: Present due frames and send pending stop events before returning to the owner loop.
 * RU: Вывести готовые кадры и передать события остановки в цикле владельца. */
FVM_Result poll(FVM_Context *context, int &pending);

/* [GC:] EN: Bind or detach a stream through the AVM1 Video prototype method.
 * RU: Связать или отвязать поток методом прототипа Video. */
FVM_Result attach(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);

/* [GC:] EN: Deliver the cached picture to the stream's currently attached Video clips.
 * RU: Вывести сохранённый кадр в связанные экземпляры Video. */
FVM_Result present(FVM_Context *context, FVM_NetStreamState &stream);

/* EN: Report whether the clip uses external playback instead of authored ratios.
 * RU: Проверить, использует ли экземпляр внешний поток вместо кадров SWF. */
bool attached(FVM_Object *video_state);

/* EN: Resolve portable class callback IDs. / RU: Получить переносимое имя обработчика класса. */
unsigned long callback_id(FVM_NativeFunction callback);
FVM_NativeFunction callback_from_id(unsigned long id);

/* [GC:] EN: Test whether a native connection is local and connected.
 * RU: Проверить, что нативное соединение локально и активно. */
bool connected(FVM_Context *context, FVM_Object *object);

/* EN: Terminated class bindings. / RU: Завершённые таблицы методов классов. */
extern const fvm_connections::Binding connection_bindings[];
extern const fvm_connections::Binding stream_bindings[];
}
#endif
