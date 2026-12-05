/* Copyright (c) 2026 bhgv
 * EN: Move counted terminal frames between native storage and rooted local Dis channels.
 * RU: Перенос кадров между нативной памятью и удержанными локальными каналами Dis.
 */

typedef struct Transfer
{
    Channel *channel;        /* [GC:] Borrowed pinned channel on the controller. */
    Array *array;            /* [GC:] Temporary typed send source or receive destination. */
    int recv;             /* Ordinary ALT receive when set, send otherwise. */
    int matched;             /* Whether the native scheduler committed a transfer. */
    const void *bytes;       /* Borrowed incoming bytes when sending. */
    size_t size;             /* Incoming bytes; at most the terminal bound. */
} Transfer;

extern int dvm_runtime_alt_try_transfer(Channel *channel, void *payload, int recv);


/* [GC:] EN: Pin a live pointer-mover channel with independent counted and GC ownership.
 * RU: Удержать живой канал с pointer mover отдельной ссылкой и корнем GC. */
static int retain_channel(Channel *channel)
{
    Heap *heap;
    if (!channel || channel == H || channel->mover != movp)
    {
        return 0;
    }
    heap = D2H(channel);
    if (!dvm_runtime_root_add(heap))
    {
        return 0;
    }
    if (dvm_refcount_retain_u(&heap->ref) != DVM_REFCOUNT_LIVE)
    {
        dvm_runtime_root_remove(heap);
        return 0;
    }
    Setmark(heap);
    return 1;
}


/* [GC:] EN: Retire one counted root on an admitted native heap owner.
 * RU: Снять один корень и ссылку в допущенном потоке владельца кучи. */
static void release_channel(Channel *channel)
{
    if (channel)
    {
        dvm_runtime_root_remove(D2H(channel));
        destroy(channel);
    }
}


/* [GC:] EN: Prepare or receive a native byte-array channel transfer inside kprotect.
 * RU: Подготовить либо принять массив байтов канала внутри kprotect. */
static int transfer(void *context)
{
    Transfer *attempt = context;
    if (!attempt->recv)
    {
        attempt->array = H2D(Array *, heaparray(&Tbyte, (int)attempt->size));
        memmove(attempt->array->data, attempt->bytes, attempt->size);
    }
    attempt->matched = dvm_runtime_alt_try_transfer(attempt->channel, &attempt->array, attempt->recv);
    return 1;
}


/* [GC:] EN: Copy a checked envelope between the native mailbox and its original managed ports.
 * RU: Скопировать проверенный кадр между нативной очередью и исходными managed-каналами. */
static int move_local(PairedUi *ui, int *progress)
{
    DVM_UIMessage validated;
    if (ui->terminal.size)
    {
        if (dvm_ui_frame_decode(ui->terminal.bytes, ui->terminal.size, &validated) != FVM_OK)
        {
            return 0;
        }
        Transfer attempt = {.channel = ui->input, .array = H,
            .bytes = ui->terminal.bytes, .size = ui->terminal.size};
        REG saved = DVM_R;
        int ok = kprotect(transfer, &attempt);
        DVM_R = saved;
        if (attempt.array != H && attempt.array)
        {
            destroy(attempt.array);
        }
        if (!ok)
        {
            return 0;
        }
        if (attempt.matched)
        {
            ui->terminal.size = 0;
            *progress = 1;
        }
    }
    if (!ui->queued_size && ui->terminal.writable)
    {
        Transfer attempt = {.channel = ui->output, .array = H, .recv = 1};
        REG saved = DVM_R;
        int ok = kprotect(transfer, &attempt);
        DVM_R = saved;
        Array *array = attempt.array;
        if (ok && attempt.matched)
        {
            ok = array && array != H && array->t && array->t != H &&
                array->t->size == 1 && !array->t->np && array->len >= 0 &&
                (size_t)array->len <= sizeof(ui->queued) &&
                dvm_ui_frame_decode(array->data, (size_t)array->len, &validated) == FVM_OK;
            if (ok)
            {
                ui->queued_size = (size_t)array->len;
                memcpy(ui->queued, array->data, ui->queued_size);
                *progress = 1;
            }
        }
        if (array && array != H)
        {
            destroy(array);
        }
        if (!ok)
        {
            return 0;
        }
    }
    return 1;
}
