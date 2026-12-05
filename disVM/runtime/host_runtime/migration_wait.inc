/* Copyright (c) 2026 bhgv
 * EN: Bring an unsatisfied local channel wait to an ordinary Dis instruction boundary.
 * RU: Вернуть незавершённое ожидание локального канала к штатной границе Dis.
 */

static uint64_t registration_order; /* Serialized by the ordinary channel queue mutex. */


/* EN/RU: See migration_source.h. / См. migration_source.h. */
void dvm_runtime_migration_wait_registered(Prog *process)
{
    ((DVM_RuntimeProcess *)process)->channel_wait_order =
        dvm_migration_source_enabled && registration_order != UINT64_MAX ? ++registration_order : 0;
}


/* EN/RU: Borrow this resident and its last admitted instruction for one match claim.
 * Заимствовать резидента и его последнюю допущенную инструкцию на время захвата. */
typedef struct MigrationChannelWait
{
    Prog *resident; /* Permanently bound to the calling thread. */
    Inst *instruction; /* Exact original instruction in its live module. */
    int state; /* Expected parked scheduler state. */
} MigrationChannelWait;


/* EN: Report work that must follow the ordinary completion or cancellation path.
 * RU: Проверить работу, которая должна пройти штатное завершение либо отмену. */
static int wait_has_request(Prog *peer)
{
    DVM_RuntimeProcess *process = (DVM_RuntimeProcess *)peer;
    return peer->kill || (__atomic_load_n(&peer->flags, __ATOMIC_ACQUIRE) & Pkilled) ||
        (process->messages && dvm_messages_pending(process->messages, 0, 0));
}


/* EN: Under the matcher mutex, confirm that no delivery has claimed this wait.
 * A matching transfer or a native cancel message takes precedence.
 * RU: Под мьютексом сопоставления подтвердить, что передача ещё не захватила
 * ожидание. Передача или сообщение штатной отмены имеют приоритет. */
static int migration_channel_waiting(void *argument)
{
    MigrationChannelWait *wait = argument;
    Prog *peer = wait->resident;
    if (!cancellable_channel_wait(peer) || dvm_runqueue_observed_state(peer) != wait->state || wait_has_request(peer) ||
        !((DVM_RuntimeProcess *)peer)->channel_wait_order)
    {
        return 0;
    }
    if (wait->state == Palt)
    {
        return !dvm_runqueue_mixed_alt_deadline(peer);
    }
    Channel *channel = peer->chan;
    return channel && channel != H && !channel->aux && !dvm_runtime_channel_buffer_busy(channel);
}


/* EN: Withdraw registrations under the same exclusive claim used by delivery.
 * Retry only the undelivered instruction, modifying the owner's live PC in place.
 * RU: Снять регистрации под тем же эксклюзивным захватом, что и при передаче.
 * Повторить только незавершённую инструкцию через живой PC владельца. */
static int retry_migration_channel_wait(void *argument)
{
    MigrationChannelWait *wait = argument;
    Prog *peer = wait->resident;
    detach_parked_channel_wait(peer);
    if (wait_has_request(peer))
    {
        return finish_cancelled_channel_wait(peer);
    }
    DVM_R.PC = wait->instruction;
    dvm_debug_migration_wait_order(((DVM_RuntimeProcess *)peer)->channel_wait_order);
    dvm_runtime_channel_wake(peer, nil);
    return 1;
}


/* EN: Let the owning thread attempt a pending local wait, or leave a racing
 * delivery to advance through its normal completion. Return zero for other stops.
 * RU: Дать потоку владельца обработать локальное ожидание либо дождаться
 * штатного завершения уже начатой передачи. Вернуть ноль для иных остановок. */
static int runtime_migration_wait(Prog *peer)
{
    int state = dvm_runqueue_observed_state(peer);
    unsigned opcode;
    switch (state)
    {
    case Psend:
        opcode = ISEND;
        break;
    case Precv:
        opcode = IRECV;
        break;
    case Palt:
        if (dvm_runqueue_mixed_alt_deadline(peer))
        {
            return 0;
        }
        opcode = IALT;
        break;
    default:
        return 0;
    }
    Inst *instruction = dvm_debug_migration_wait_pc(&DVM_R, opcode);
    if (!instruction)
    {
        return 0;
    }
    MigrationChannelWait wait = {peer, instruction, state};
    dvm_runtime_channel_with_queue_claim(peer, migration_channel_waiting, retry_migration_channel_wait, &wait, NULL);
    return 1;
}
