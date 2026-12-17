/* Copyright (c) 2026 bhgv
 * EN: Route persistent RTMP commands and owner-thread transport notifications.
 * RU: Доставлять команды сессии RTMP и уведомления в потоке владельца.
 */
#ifndef FVM_RTMP_SESSION_HPP
#define FVM_RTMP_SESSION_HPP /* Private NetConnection transport routing. */

#include "net_stream.hpp"
#include "net_remoting.hpp"

namespace fvm_net
{

/* EN: Queue a counted request to the transport. Bytes are borrowed for the call.
 * RU: Поставить запрос транспорта в очередь, заимствуя байты на время вызова. */
FVM_Result rtmp_request(FVM_Context *, unsigned int operation, unsigned long session, unsigned long ticket,
    const void *bytes, size_t size);

/* [GC:] EN: Snapshot and send NetConnection.call on an admitted session.
 * RU: Скопировать аргументы NetConnection.call и передать допущенной сессии. */
FVM_Result rtmp_call(FVM_Context *, Connection &, unsigned int count, const FVM_Value *args);

/* [GC:] EN: Deliver a correlated return value or an FCSubscribe notification.
 * RU: Передать ответ установленного вызова или уведомление FCSubscribe. */
FVM_Result rtmp_reply(FVM_Context *, Connection &, unsigned long ticket, unsigned int event,
    const void *bytes, size_t size);


/* [GC:] EN: Queue an admitted endpoint on the installed host transport.
 * RU: Поставить допущенный адрес в очередь установленного транспорта. */
FVM_Result open_rtmp_session(FVM_Context *context, Connection &connection, const FVM_Value &endpoint);


/* [GC:] EN: Invalidate and cancel the session without calling ActionScript.
 * RU: Отменить сессию и её номер без вызова ActionScript. */
void close_rtmp_session(FVM_Context *context, Connection &connection);


/* [GC:] EN: Retire persistent transport work when the host changes the grant.
 * RU: Отменить постоянные соединения при смене допуска хоста. */
void revoke_rtmp_sessions(FVM_Context *context);


/* [GC:] EN: Queue a validated short name on stream's existing session.
 * RU: Поставить проверенное имя потока в очередь действующей сессии. */
FVM_Result open_rtmp_play(FVM_Context *context, FVM_NetStreamState &stream, const Connection &connection,
    const FVM_Value &name, unsigned int operation = FVM_AVM1_RTMP_PLAY);


/* [GC:] EN: Retire a play ticket without closing the application.
 * RU: Завершить поток без отключения приложения. */
void close_rtmp_play(FVM_NetStreamState &stream);

/* [GC:] EN: Implement NetStream.publish, attachVideo(Camera), and send in the VM owner.
 * RU: Реализовать NetStream.publish, attachVideo(Camera) и send у владельца VM. */
FVM_Result publish(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result publish_camera(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result publish_data(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);

/* [GC:] EN: Attach a host Microphone or detach it from a publication stream.
 * RU: Присоединить микрофон хоста к публикации или отсоединить его. */
FVM_Result publish_audio(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);

/* [GC:] EN: Test whether a live publication needs samples from the specified microphone.
 * RU: Проверить, нужны ли действующей публикации отсчёты указанного микрофона. */
bool uses_microphone(FVM_Context *, FVM_Object *microphone);

/* [GC:] EN: Cancel queued audio and drop attachments to a revoked microphone.
 * RU: Отменить ожидающий звук и удалить ссылки на отозванный микрофон. */
void revoke_microphone(FVM_Context *, FVM_Object *microphone);

/* [GC:] EN: Publish borrowed mono samples at rate in Hz from the monotonic start in milliseconds.
 * RU: Опубликовать заимствованные отсчёты моно с частотой в Гц и монотонным началом в мс. */
FVM_Result publish_pcm(FVM_Context *, FVM_Object *microphone, const short *samples, size_t count,
    unsigned int rate, double start);

/* EN: Write four big-endian RTMP timestamp bytes if elapsed milliseconds are representable.
 * RU: Записать четыре байта метки RTMP старшим байтом вперёд при допустимом времени в мс. */
bool write_publish_timestamp(unsigned char *bytes, double elapsed);

/* EN: Drop the reference image and pacing deadline for this stream.
 * RU: Сбросить опорный кадр и срок отправки для потока. */
void reset_encoder(FVM_NetStreamState &stream);


/* [GC:] EN: Reset all attached encoders on mute or permanent revocation.
 * RU: Сбросить кодеры всех подключённых потоков при остановке или отзыве камеры. */
void reset_camera(FVM_Object *camera);


/* [GC:] EN: Encode one frame from the explicitly granted Camera for each publishing subscriber.
 * RU: Кодировать кадр явно разрешённой Camera для активных публикаций. */
FVM_Result publish_frame(FVM_Context *, FVM_Object *camera);
}
#endif
