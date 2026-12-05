/* Copyright (c) 2026 bhgv
 * EN: Lease the current presentation stream and prepare a fresh managed adapter on the recipient.
 * RU: Удержать текущий поток предъявления и подготовить новый адаптер кучи на получателе.
 */


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
int dvm_paired_ui_migration_allowed(void)
{
    PairedUi *ui = pin_binding(NULL);
    int allowed = !ui || !__atomic_load_n(&ui->attached, __ATOMIC_ACQUIRE) ||
        dvm_migration_mount_distinct(ui->client);
    if (ui)
    {
        unibusrelease(ui->binding);
    }
    return allowed;
}


/* EN: Inspect the stopped root's exchange table; its sole invoking owner is parked.
 * RU: Проверить таблицу обмена остановленного корня. Единственный вызывающий владелец остановлен. */
static int has_exchange(PairedUi *ui)
{
    for (size_t i = 0; i < DVM_EXCHANGE_SLOTS; i++)
    {
        if (ui->exchange.ports[i].lease)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Hold the source's native transport, rather than a copied port or managed pointer on the wire.
 * RU: Удержать исходный нативный транспорт. Порт и указатели кучи по сети не передаются. */
static const char *capture_locked(PairedUi *ui, const Prog *owner, DvmPairedCut *cut, DVM_Provider **provider)
{
    const DVM_RuntimeProcess *resident = (const DVM_RuntimeProcess *)owner;
    if (resident->unibus != ui->binding)
    {
        return __atomic_load_n(&ui->attached, __ATOMIC_ACQUIRE) ? "wrong native presentation owner" : NULL;
    }
    if (has_exchange(ui))
    {
        return "source has an open mixed UniBus exchange";
    }
    if (!__atomic_load_n(&ui->attached, __ATOMIC_ACQUIRE))
    {
        return NULL;
    }
    size_t length = ui->document ? strlen(ui->document) : 0;
    if (!dvm_migration_mount_distinct(ui->client) || length >= sizeof(cut->document) ||
        __atomic_load_n(&ui->stopping, __ATOMIC_ACQUIRE))
    {
        return "native presentation requires an independent mounted migration peer";
    }
    if (ui->relay && dvm_paired_relay_closed(ui->relay))
    {
        dvm_paired_relay_release(ui->relay);
        ui->relay = NULL;
    }
    if (ui->relay || !(*provider = dvm_paired_relay_create(&ui->relay)))
    {
        return "cannot stage the native presentation port";
    }
    cut->input = ui->input;
    cut->output = ui->output;
    cut->relay = ui->relay;
    cut->fresh = ui->fresh;
    if (length)
    {
        memcpy(cut->document, ui->document, length + 1);
    }
    return NULL;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
const char *dvm_paired_ui_capture(const Prog *owner, DvmPairedCut *cut, DVM_Provider **provider)
{
    const DVM_RuntimeProcess *resident = (const DVM_RuntimeProcess *)owner;
    PairedUi *ui = resident->unibus ? pin_binding(resident->unibus) : NULL;
    if (!ui)
    {
        return NULL;
    }
    const char *failure = "native presentation controller is busy";
    if (!pthread_mutex_trylock(&ui->lock))
    {
        failure = capture_locked(ui, owner, cut, provider);
        pthread_mutex_unlock(&ui->lock);
    }
    unibusrelease(ui->binding);
    return failure;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
PairedUi *dvm_paired_ui_prepare(DVM_Provider *program, const char *document, int fresh)
{
    PairedUi *ui = make_ui(NULL, document, fresh);
    if (!ui)
    {
        return NULL;
    }
    if (!register_ui(ui))
    {
        unibusrelease(ui->binding);
        return NULL;
    }
    DVM_Provider *root = dvm_provider_capture(program, ".cap/" DVM_PAIRED_RELAY_NODE);
    StyxClient *client = styxmountgrantclient(root);
    DVM_TerminalChannels channels = {.provider = root, .recv = "recv", .send = "send"};
    ui->forward = client ? styxbidircontrol(client, &channels, STYXRPC_TERMINAL_MAX + 16, 1) : NULL;
    styxclientfree(client);
    dvm_provider_release(root);
    if (!ui->forward)
    {
        dvm_paired_ui_discard(ui);
        return NULL;
    }
    styxbidircontrolnotify(ui->forward, dvm_paired_ui_wake);
    return ui;
}


/* [GC:] EN/RU: See paired_ui.h. / См. paired_ui.h. */
int dvm_paired_ui_stage(PairedUi *ui, Channel *input, Channel *output, DVM_LaunchHandoff *handoff)
{
    pthread_mutex_lock(&ui->lock);
    int ok = !ui->input && input != output && !styxbidircontrolstate(ui->forward) && retain_channel(input);
    if (ok)
    {
        ui->input = input;
        if (retain_channel(output))
        {
            ui->output = output;
        }
        ok = ui->output && dvm_launch_handoff_unibus(handoff, ui->binding);
        if (!ok)
        {
            detach_locked(ui);
        }
    }
    pthread_mutex_unlock(&ui->lock);
    return ok;
}


/* [GC:] EN/RU: See paired_ui.h. / См. paired_ui.h. */
void dvm_paired_ui_commit(PairedUi *ui, int pid)
{
    pthread_mutex_lock(&ui->lock);
    if (pid > 0)
    {
        ui->destination_pid = pid;
        __atomic_store_n(&ui->attached, 1, __ATOMIC_RELEASE);
    }
    else
    {
        detach_locked(ui);
    }
    pthread_mutex_unlock(&ui->lock);
    if (pid > 0)
    {
        unibusrelease(ui->binding);
        dvm_paired_ui_wake();
    }
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
void dvm_paired_ui_discard(PairedUi *ui)
{
    if (ui)
    {
        unregister_ui(ui);
        unibusrelease(ui->binding);
    }
}


/* EN: Exchange copied frames with the old controller. Admit at most one frame per direction.
 * RU: Обменяться кадрами со старым контроллером. Допускать по кадру в каждом направлении. */
static int move_relay(PairedUi *ui, int *progress);


/* EN: Drive the previous controller's stream into local channels or a subsequent native relay.
 * RU: Направлять поток предыдущего контроллера в местные каналы либо следующему посреднику. */
static int move_forward(PairedUi *ui, int *progress)
{
    if (!ui->terminal.size)
    {
        unsigned long tag;
        int ready = styxbidircontrolnext(ui->forward, &tag, ui->terminal.bytes,
            sizeof(ui->terminal.bytes), &ui->terminal.size);
        if (ready < 0 || (ready == STYX_CONTROL_RECORD && tag != DVM_PAIRED_RELAY_TAG))
        {
            return 0;
        }
    }
    ui->terminal.writable = 1;
    if (!(ui->relay ? move_relay(ui, progress) : move_local(ui, progress)))
    {
        return 0;
    }
    if (ui->queued_size && styxbidircontrolsend(ui->forward, DVM_PAIRED_RELAY_TAG, ui->queued, ui->queued_size))
    {
        ui->queued_size = 0;
        *progress = 1;
    }
    return !styxbidircontrolstate(ui->forward);
}


/* EN: Keep the original client's credit state. While prepared, the relay accepts no new frames.
 * RU: Сохранить кредиты исходного клиента. До возобновления канал не принимает новые кадры. */
static int move_relay(PairedUi *ui, int *progress)
{
    if (ui->terminal.size)
    {
        int sent = dvm_paired_relay_send(ui->relay, ui->terminal.bytes, ui->terminal.size);
        if (sent < 0)
        {
            return 0;
        }
        if (sent)
        {
            ui->terminal.size = 0;
            *progress = 1;
        }
    }
    if (!ui->queued_size && ui->terminal.writable)
    {
        int got = dvm_paired_relay_recv(ui->relay, ui->queued, sizeof(ui->queued), &ui->queued_size);
        if (got < 0)
        {
            return 0;
        }
        *progress |= got;
    }
    return 1;
}
