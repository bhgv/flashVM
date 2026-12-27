/* Copyright (c) 2026 bhgv
 * EN: Share the asynchronous TCP and policy path with AVM2 binary sockets.
 * RU: Переиспользовать асинхронный TCP и политику доступа для двоичных сокетов AVM2.
 */
#ifndef FVM_BINARY_SOCKET_HPP
#define FVM_BINARY_SOCKET_HPP
#include "flashvm/value.h"

enum FVM_BinarySocketEvent
{
    FVM_BINARY_SOCKET_CONNECTED, /* The worker established TCP. */
    FVM_BINARY_SOCKET_DATA,      /* Counted bytes are ready for owner delivery. */
    FVM_BINARY_SOCKET_CLOSED,    /* The peer closed an established TCP connection. */
    FVM_BINARY_SOCKET_IO_ERROR,  /* A permitted TCP connection failed. */
    FVM_BINARY_SOCKET_DENIED     /* The host or cross-domain policy denied the attempt. */
};

namespace fvm_connections
{
/* [GC:] EN: Start a policy-checked attempt for rooted socket and typed host and port.
 * RU: Запустить проверенную политикой попытку для удерживаемого socket и типизированных host и port. */
FVM_Result connect_binary_socket(FVM_Object &socket, const FVM_Value &host, int port);

/* EN: Inspect or flush the active attempt without network I/O on the owner thread.
 * RU: Проверить соединение или передать данные на отправку без сетевого ввода-вывода во владельце. */
bool binary_socket_connected(FVM_Object &socket);


/* EN: Read raw bytes not accepted by the transport; zero without a connection.
 * Borrow socket on its owner; no network I/O or guest calls.
 * RU: Прочитать не переданные транспорту байты; ноль без соединения.
 * Заимствовать socket во владельце; без сетевого ввода-вывода и вызовов AS. */
size_t binary_socket_pending(FVM_Object &socket);
FVM_Result send_binary_socket(FVM_Object &socket, const unsigned char *data, size_t count);

/* EN: Cancel the active attempt without waiting for the worker.
 * RU: Отменить попытку без ожидания рабочего потока. */
void close_binary_socket(FVM_Object &socket);
}

namespace fvm_avm2
{
/* [GC:] EN: Deliver a native attempt's event and copy its borrowed bytes before running a listener.
 * RU: Доставить событие соединения и скопировать заимствованные байты до вызова обработчика. */
FVM_Result binary_socket_event(FVM_Object &, FVM_BinarySocketEvent, const unsigned char *, size_t);

/* [GC:] EN: Deliver the coalesced queued/total raw write counts to the rooted
 * socket on its owner when its declaration profile supports OutputProgressEvent.
 * RU: Передать объединённые счётчики queued/total удерживаемому socket
 * во владельце, если профиль объявления поддерживает OutputProgressEvent. */
FVM_Result binary_socket_progress(FVM_Object &socket, size_t queued, double total);


/* [GC:] EN: Deliver a text-socket control event or counted XMLSocket message on its owner.
 * RU: Доставить событие соединения или строку XMLSocket известной длины в его потоке. */
FVM_Result xml_socket_event(FVM_Object &, FVM_BinarySocketEvent, const unsigned char *, size_t);
}
#endif
