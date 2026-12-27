/* Copyright (c) 2026 bhgv
 * EN: Native XMLSocket transport with byte-only queues between owner and TCP worker.
 * RU: Нативный транспорт XMLSocket с очередями байтов между владельцем и потоком TCP.
 */
#ifndef FVM_XML_SOCKET_JOB_HPP
#define FVM_XML_SOCKET_JOB_HPP /* Private worker contract. */
#include <cstddef>
#include "xml_socket_policy.hpp"


struct FVM_XmlSocketJob; /* Owns one worker, a mutex and bounded native queues. */


/* EN: One copied message, followed by its counted bytes and an extra NUL.
 * RU: Одно скопированное сообщение, затем его байты и дополнительный NUL. */
struct FVM_XmlSocketPacket
{
    FVM_XmlSocketPacket *next; /* Queue link, accessed under the native mutex. */
    size_t size;              /* Payload length excluding its framing NUL. */
};


/* EN: Result codes returned by a nonblocking owner dequeue.
 * RU: Результаты извлечения события владельцем без ожидания. */
enum FVM_XmlSocketEvent
{
    FVM_XML_SOCKET_IDLE,      /* No event or mutex busy. */
    FVM_XML_SOCKET_CONNECTED, /* TCP connected. */
    FVM_XML_SOCKET_FAILED,    /* Failed before TCP connection. */
    FVM_XML_SOCKET_DATA,      /* One complete NUL-delimited packet. */
    FVM_XML_SOCKET_CLOSED     /* TCP terminated after connecting. */
};


/* EN: Copy host and policy; start DNS, any policy probes and TCP on a worker.
 * Return an owned job or null on start failure.
 * RU: Скопировать host и политику, запустить DNS, проверку политики и TCP в рабочем потоке.
 * Вернуть задачу во владение либо null при ошибке запуска. */
FVM_XmlSocketJob *fvm_xml_socket_job_start(const char *host, unsigned int port, const FVM_XmlSocketPolicyProbe &,
                                          bool raw = false);


/* EN: Append a bounded copy to the outgoing queue, with no socket I/O.
 * RU: Добавить ограниченную копию в исходящую очередь без сетевого ввода-вывода. */
bool fvm_xml_socket_job_send(FVM_XmlSocketJob *, const char *, size_t);


/* EN: Snapshot raw job's unsent pending bytes and cumulative accepted total.
 * With consume=true, try-lock and clear a dirty notification only on success.
 * No I/O, no guest objects; false leaves both outputs unchanged. The owner
 * must keep job alive. The non-consuming read takes only the queue mutex.
 * RU: Снять снимок pending (неотправленные байты) и total (всего принято).
 * При consume=true не ждать мьютекс и сбрасывать уведомление при успехе.
 * Нет ввода-вывода и объектов VM; при false выходы не меняются. Владелец
 * удерживает job. Чтение без consume берёт только мьютекс очереди. */
bool fvm_xml_socket_job_progress(FVM_XmlSocketJob *job, bool consume, size_t &pending, double &total);


/* EN: Dequeue one available event. A data packet transfers malloc ownership to the caller.
 * RU: Извлечь одно готовое событие. Владение пакетом malloc передаётся вызывающему. */
FVM_XmlSocketEvent fvm_xml_socket_job_next(FVM_XmlSocketJob *, FVM_XmlSocketPacket **);


/* EN: Mark cancelled without waiting for network I/O; check quiescence without blocking.
 * RU: Отметить отмену без ожидания сети; проверить завершение без блокировки. */
void fvm_xml_socket_job_cancel(FVM_XmlSocketJob *);
bool fvm_xml_socket_job_finished(FVM_XmlSocketJob *);


/* EN: Join and release the owned job. Only quiesced jobs are joined during playback.
 * RU: Дождаться и освободить задачу. При воспроизведении ждут только завершённые задачи. */
void fvm_xml_socket_job_destroy(FVM_XmlSocketJob *);
#endif
