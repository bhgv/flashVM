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
#define FVM_NET_FILE_STATUS_VERSION 8U       /* SWF profile with Seek.Notify and EOF buffer status. */
#define FVM_NET_INITIAL_BUFFER_MS 100.0   /* Default minimum buffered time for the playhead. */
#define FVM_NET_BUFFER_REPORT_MS 1000.0      /* Interval between playback buffer reports. */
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


/* EN: Coalesce buffer transitions between status reports.
 * RU: Собирать переходы буфера между отчётами о его состоянии. */
enum FVM_NetStreamBufferNotice
{
    FVM_NET_NOTIFY_BUFFER_FULL = 1U, /* The queue reached the playback lead. */
    FVM_NET_NOTIFY_BUFFER_EMPTY = 2U /* The playhead used all available packets. */
};


/* EN: Track the two buffer reports following a seek while paused.
 * RU: Учитывать два отчёта о буфере после перемотки на паузе. */
enum FVM_NetStreamSeekBuffer
{
    FVM_NET_SEEK_BUFFER_NONE,      /* No paused seek discarded a ready queue. */
    FVM_NET_SEEK_BUFFER_RESUMING,  /* Report the rebuilt queue at resume. */
    FVM_NET_SEEK_BUFFER_REBUILT    /* Report the empty-to-full transition at the next live sample. */
};


/* [GC:] EN: Own native file playback. The list is weak and only accessed on the VM owner.
 * RU: Владеть воспроизведением файла. Список слабый и доступен только владельцу VM. */
struct FVM_NetStreamState
{
    fvm_connections::Origin request_origin; /* Script origin of the current progressive request. */
    fvm_detail::string response_location;  /* Trusted final location, empty until declared. */
    bool check_policy;              /* Configuration for the next progressive play. */
    bool requested_policy;          /* Snapshot for this request, preserved across setter calls. */
    bool granted_policy;            /* Final response carried a trusted cross-domain pixel grant. */
    fvm_detail::vector<unsigned char> sent_pixels; /* Last accepted ScreenVideo reference in RGBA order. */
    unsigned int sent_width;     /* Width of that reference, zero before the first keyframe. */
    unsigned int sent_frames;    /* Accepted frames since the last keyframe, inclusive. */
    int paced_bandwidth;         /* Byte rate used to set the current deadline. */
    double video_due;            /* Next transmission time in monotonic milliseconds. */
    bool live_only;              /* Explicit live RTMP subscription, excluding recorded fallback. */
    FVM_NetStreamState *next;      /* Next surviving native stream on this context. */
    FVM_Object *object;            /* [GC:] Borrowed owning script object; list does not retain it. */
    FVM_Object *connection;        /* [GC:] Also retained by the object's private connection property. */
    FVM_Object *targets;           /* [GC:] Also retained by the object's private video list. */
    FVM_FLVPlayback media;         /* Owned playback file, index and decoder. */
    double time;                   /* Last committed media time in milliseconds. */
    unsigned long generation;      /* Invalidates in-flight callback continuations on close or play. */
    unsigned long rtmp_play;       /* Ticket issued to a persistent RTMP receiver for this play. */
    double rtmp_published_at;       /* Monotonic origin of the current publication's timestamps. */
    double rtmp_audio_at;          /* First eligible audio time or end of the last queued PCM block, in milliseconds. */
    double buffer_ms;              /* Desired delay before beginning or resuming the playhead. */
    double sampled;                /* Last monotonic system-clock sample in milliseconds. */
    double report_at;              /* Next monotonic buffer notification sample in milliseconds. */
    double seek_time;              /* Requested position in milliseconds before keyframe alignment. */
    double receive_fps;            /* Maximum displayed rate, zero for the source cadence. */
    double last_picture;           /* Monotonic time of the last presented picture, or negative. */
    double picture_interval;       /* Last measured interval between actual presentations. */
    unsigned int version;          /* FlashVM playback profile selected by the calling SWF. */
    unsigned int buffer_notices;   /* Pending FVM_NetStreamBufferNotice bits. */
    bool ticking;                  /* Clock can advance until paused or the last packet is shown. */
    bool paused;                   /* User pause overrides clock advancement. */
    bool rtmp;                     /* This play request uses the admitted RTMP application. */
    bool rtmp_publishing;          /* The current ticket is a publication rather than a receive stream. */
    bool rtmp_published;           /* The server accepted publication and media can now be sent. */
    bool source_complete;          /* The successful transport completion has been processed. */
    FVM_NetStreamBuffer buffering; /* The playhead waits in the initial and starved states. */
    bool metadata_sent;            /* The indexed metadata was dispatched or discarded. */
    bool seeking;                  /* Decode towards time even while paused. */
    bool seek_pending;             /* An explicit seek still needs to reset the decoder. */
    FVM_NetStreamSeekBuffer seek_buffer; /* Buffer reports for playback restarted after a paused seek. */
    bool buffer_reported_full;     /* An initial Buffer.Full has already reached the script. */
    bool buffer_was_flushing;      /* A sampled EOF buffer still held the requested lead. */
    bool ending;                   /* Play.Stop was dispatched and a final buffer report is due. */
    bool receive_audio;            /* Submit decoded audio to the local mixer. */
    bool receive_video;            /* Present decoded pictures to attached Video objects. */
    bool pending_picture;          /* The newest decoded picture is waiting for its presentation slot. */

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
FVM_Result received(FVM_Context *context, FVM_Object *target, const void *bytes, size_t count, unsigned int phase,
    bool stream_eof = false);

/* [GC:] EN: Present due frames and send pending stop events before returning to the owner loop.
 * RU: Вывести готовые кадры и передать события остановки в цикле владельца. */
FVM_Result poll(FVM_Context *context, int &pending);


/* [GC:] EN: Release the owner's pending metadata and suppress delivery if skip.
 * RU: Снять удержание метаданных владельца, при skip пропустить доставку. */
void reset_metadata(FVM_NetStreamState &stream, bool skip);


/* [GC:] EN: Decode metadata on the owner. Preview retains it for later delivery
 * so early seek frames can use the angle without advancing the callback.
 * RU: Декодировать метаданные у владельца. Для preview сохранить их до обычной
 * доставки, чтобы показать ранний кадр с поворотом без преждевременного вызова. */
FVM_Result send_metadata(FVM_Context *context, FVM_NetStreamState &stream, bool preview = false);

/* [GC:] EN: Bind or detach a stream through the AVM1 Video prototype method.
 * RU: Связать или отвязать поток методом прототипа Video. */
FVM_Result attach(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);

/* [GC:] EN: Deliver the cached picture to the stream's currently attached Video clips.
 * RU: Вывести сохранённый кадр в связанные экземпляры Video. */
FVM_Result present(FVM_Context *context, FVM_NetStreamState &stream);


/* [GC:] EN: Toggle local track output. A nonnegative rate selects video cadence,
 * where zero disables video. A negative rate keeps the existing limit.
 * RU: Переключить локальный вывод дорожки. Неотрицательный rate выбирает частоту
 * видео, ноль отключает вывод. Отрицательный rate сохраняет прежний предел. */
FVM_Result receive_track(FVM_NetStreamState &stream, bool audio, bool enable, double rate);


/* EN: Report whether currently buffered media has a selected output track.
 * RU: Проверить, есть ли включённая дорожка в текущем буфере. */
bool can_present(const FVM_NetStreamState &stream);


/* [GC:] EN: Present a new decoded picture or coalesce it until the next allowed slot.
 * RU: Показать новый декодированный кадр либо отложить его до разрешённой позиции. */
FVM_Result present_received(FVM_NetStreamState &stream, double now, bool changed, bool seek);


/* EN: Return the measured presentation cadence, zero if paused or stale.
 * RU: Вернуть измеренную частоту вывода либо ноль на паузе или после простоя. */
double current_fps(const FVM_NetStreamState &stream);

/* [GC:] EN: Update a traced Video list from one native source and borrowed RGBA pixels.
 * RU: Обновить список Video от одного нативного источника и заимствованных пикселей RGBA. */
FVM_Result present_live(FVM_Context *, FVM_Object *source, FVM_Object *targets,
    unsigned int width, unsigned int height, const fvm_detail::vector<unsigned char> &pixels);

/* EN: Report whether the clip uses external playback instead of authored ratios.
 * RU: Проверить, использует ли экземпляр внешний поток вместо кадров SWF. */
bool attached(FVM_Object *video_state);

/* [GC:] EN: Borrow the latest accepted camera preview at matching dimensions, or the raw frame.
 * RU: Заимствовать последний отправленный кадр подходящего размера либо исходный кадр. */
const fvm_detail::vector<unsigned char> &camera_preview(FVM_Object *camera);

extern const char video_source_key[]; /* Historical private edge from Video to its live source. */

/* EN: Resolve portable class callback IDs. / RU: Получить переносимое имя обработчика класса. */
unsigned long callback_id(FVM_NativeFunction callback);
FVM_NativeFunction callback_from_id(unsigned long id);

/* [GC:] EN: Test whether a native connection is local and connected.
 * RU: Проверить, что нативное соединение локально и активно. */
bool connected(FVM_Context *context, FVM_Object *object);

/* [GC:] EN: Check whether this owner's executing local root may request RTMP.
 * RU: Проверить допуск RTMP для исполняемого локального корня у владельца. */
bool rtmp_allowed(FVM_Context *context, const FVM_Value &endpoint);


/* EN: Terminated class bindings. / RU: Завершённые таблицы методов классов. */
extern const fvm_connections::Binding connection_bindings[];
extern const fvm_connections::Binding stream_bindings[];
}
#endif
