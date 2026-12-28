/* Copyright (c) 2026 bhgv
 * EN: Check sizes, correlation and the lifecycle of UniBus bulk control.
 * RU: Проверить размеры, корреляцию и жизненный цикл управления передачей UniBus.
 */
#include "styxrpc/bulk_control.h"
#include "flashvm/srecord.h"
#include <stdio.h>

#define LARGE_SIZE UINT64_C(200000000000)


/* EN: Carry the payload in a real UniBus record and decode the peer's copy.
 * RU: Передать payload в настоящей записи UniBus и разобрать копию другой стороны. */
static int exchange(StyxRpcBulkState *sender, StyxRpcBulkState *receiver,
    const StyxRpcBulkRecord *record, int from_sender, uint64_t confirmed)
{
    unsigned char body[STYXRPC_BULK_CONTROL_BYTES], wire[64];
    size_t size, used;
    FVM_SRecord framing;
    StyxRpcBulkRecord received;
    return styxrpc_bulk_control_write(record, body, sizeof(body)) &&
        fvm_srecord_write(7, body, sizeof(body), wire, sizeof(wire), &size) == FVM_S_OK &&
        fvm_srecord_read(wire, size, sizeof(wire), &framing, &used) == FVM_S_OK &&
        used == size && framing.tag == 7 &&
        styxrpc_bulk_control_read(framing.payload, framing.size, &received) &&
        styxrpc_bulk_control_step(sender, record, from_sender, 1, confirmed) &&
        styxrpc_bulk_control_step(receiver, &received, from_sender, 0, 0);
}


/* EN: Check both carrier choices and the full-width transfer count.
 * RU: Проверить выбор обоих транспортов и полный счётчик передачи. */
static int complete(uint32_t transport, uint64_t endpoint, uint64_t length)
{
    StyxRpcBulkState sender = {0}, receiver = {0};
    StyxRpcBulkRecord offer = {.id = UINT64_MAX, .length = length,
        .transports = STYXRPC_BULK_TCP | STYXRPC_BULK_LOCAL_FIFO, .action = STYXRPC_BULK_OFFER};
    StyxRpcBulkRecord accept = {.id = offer.id, .length = length,
        .endpoint = endpoint, .transports = transport, .action = STYXRPC_BULK_ACCEPT};
    StyxRpcBulkRecord finish = {.id = offer.id, .length = length, .action = STYXRPC_BULK_FINISH};
    StyxRpcBulkRecord done = {.id = offer.id, .length = length, .action = STYXRPC_BULK_DONE};
    StyxRpcBulkRecord stale = accept;
    --stale.id;
    return !styxrpc_bulk_control_step(&sender, &offer, 0, 1, 0) &&
        styxrpc_bulk_message_send(NULL, &sender, &offer, 1, 0) == STYXRPC_INVALID &&
        sender.phase == STYXRPC_BULK_IDLE && exchange(&sender, &receiver, &offer, 1, 0) &&
        receiver.length == length && !styxrpc_bulk_control_step(&sender, &stale, 0, 0, 0) &&
        !styxrpc_bulk_control_step(&sender, &accept, 1, 0, 0) &&
        exchange(&receiver, &sender, &accept, 0, 0) &&
        sender.endpoint == endpoint && sender.transports == transport &&
        !styxrpc_bulk_control_step(&receiver, &done, 0, 1, length) &&
        !styxrpc_bulk_control_step(&sender, &finish, 1, 1, length ^ 1U) &&
        exchange(&sender, &receiver, &finish, 1, length) &&
        !styxrpc_bulk_control_step(&receiver, &done, 0, 1, length ^ 1U) &&
        exchange(&receiver, &sender, &done, 0, length) &&
        sender.phase == STYXRPC_BULK_COMPLETED && receiver.phase == STYXRPC_BULK_COMPLETED &&
        !styxrpc_bulk_control_step(&sender, &done, 0, 0, 0);
}


/* EN: Reject a different carrier, invalid port and late completion after abort.
 * RU: Отклонить другой носитель, неверный порт и подтверждение после отмены. */
static int abort_exchange(void)
{
    StyxRpcBulkState sender = {0}, receiver = {0};
    StyxRpcBulkRecord offer = {.id = 74, .length = LARGE_SIZE, .transports = STYXRPC_BULK_TCP,
        .action = STYXRPC_BULK_OFFER};
    StyxRpcBulkRecord wrong = {.id = 74, .length = LARGE_SIZE,
        .endpoint = 97, .transports = STYXRPC_BULK_LOCAL_FIFO, .action = STYXRPC_BULK_ACCEPT};
    StyxRpcBulkRecord bad_port = wrong;
    bad_port.transports = STYXRPC_BULK_TCP;
    bad_port.endpoint = UINT64_C(65536);
    StyxRpcBulkRecord abort = {.id = 74, .action = STYXRPC_BULK_ABORT};
    unsigned char bytes[STYXRPC_BULK_CONTROL_BYTES];
    return !styxrpc_bulk_control_write(&bad_port, bytes, sizeof(bytes)) &&
        exchange(&sender, &receiver, &offer, 1, 0) &&
        !styxrpc_bulk_control_step(&receiver, &wrong, 0, 1, 0) &&
        exchange(&receiver, &sender, &abort, 0, 0) &&
        sender.phase == STYXRPC_BULK_ABORTED && receiver.phase == STYXRPC_BULK_ABORTED &&
        !styxrpc_bulk_control_step(&receiver, &offer, 1, 0, 0) &&
        !styxrpc_bulk_control_step(&sender, &abort, 0, 0, 0);
}


/* EN: Run the complete and cancelled exchanges. Return 1 on any test failure.
 * RU: Выполнить успешные и прерванные обмены. Вернуть 1 при ошибке проверки. */
int main(void)
{
    if (!complete(STYXRPC_BULK_TCP, 31337, LARGE_SIZE) ||
        !complete(STYXRPC_BULK_LOCAL_FIFO, UINT64_MAX, 0) || !abort_exchange())
    {
        fputs("bulk control lifecycle failed\n", stderr);
        return 1;
    }
    return 0;
}
