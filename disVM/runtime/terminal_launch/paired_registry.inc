/* Copyright (c) 2026 bhgv
 * EN: Keep the primary player and independent hosted presentation bindings live.
 * RU: Удерживать основной плеер и независимые привязки предъявления принятых задач.
 */
static pthread_mutex_t registry = PTHREAD_MUTEX_INITIALIZER; /* Protects the list and serial allocation. */
static PairedUi *registered_ui; /* Each entry owns a binding reference. */
static uint64_t latest_ui; /* A removed entry's serial is never reused. */


/* EN: Register ui with an independent reference. The primary slot stays exclusive.
 * RU: Зарегистрировать ui с отдельной ссылкой. Основной слот остаётся единственным. */
static int register_ui(PairedUi *ui)
{
    pthread_mutex_lock(&registry);
    PairedUi *primary = registered_ui;
    while (primary && primary->device)
    {
        primary = primary->next;
    }
    int installed = (ui->device || !primary) && latest_ui < UINT64_MAX && unibusretain(ui->binding);
    if (installed)
    {
        ui->serial = ++latest_ui;
        ui->next = registered_ui;
        registered_ui = ui;
    }
    pthread_mutex_unlock(&registry);
    return installed;
}


/* EN: Return an owned pin for binding or, for NULL, the primary slot.
 * RU: Вернуть свою ссылку для binding, либо основного слота при NULL. */
static PairedUi *pin_binding(UnibusBinding *binding)
{
    pthread_mutex_lock(&registry);
    PairedUi *ui = registered_ui;
    while (ui && (binding ? ui->binding != binding : ui->device != NULL))
    {
        ui = ui->next;
    }
    if (ui && !unibusretain(ui->binding))
    {
        ui = NULL;
    }
    pthread_mutex_unlock(&registry);
    return ui;
}


/* EN: Pin the next older registered entry below before, or the newest when before is zero.
 * RU: Удержать следующую по старшинству запись до before, либо новейшую при нуле. */
static PairedUi *pin_next(uint64_t before)
{
    pthread_mutex_lock(&registry);
    PairedUi *ui = registered_ui;
    while (ui && before && ui->serial >= before)
    {
        ui = ui->next;
    }
    if (ui && !unibusretain(ui->binding))
    {
        ui = NULL;
    }
    pthread_mutex_unlock(&registry);
    return ui;
}


/* EN: Drop the registry's reference only if the caller's pinned ui is still registered.
 * RU: Снять ссылку реестра, если удержанный вызывающим ui ещё зарегистрирован. */
static void unregister_ui(PairedUi *ui)
{
    pthread_mutex_lock(&registry);
    PairedUi **entry = &registered_ui;
    while (*entry && *entry != ui)
    {
        entry = &(*entry)->next;
    }
    int registered = *entry != NULL;
    if (registered)
    {
        *entry = ui->next;
    }
    pthread_mutex_unlock(&registry);
    if (registered)
    {
        unibusrelease(ui->binding);
    }
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
UnibusBinding *dvm_paired_ui_begin(struct StyxClient *client, const char *document, int fresh)
{
    PairedUi *ui = client ? make_ui(client, document, fresh) : NULL;
    if (!ui)
    {
        return NULL;
    }
    if (!register_ui(ui))
    {
        unibusrelease(ui->binding);
        return NULL;
    }
    return ui->binding;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
UnibusBinding *dvm_paired_ui_device(DVM_Provider *device, DVM_VfsHandle *claim)
{
    StyxClient *client = styxmountgrantclient(device);
    PairedUi *ui = client ? make_ui(client, NULL, 0) : NULL;
    if (!ui || !dvm_provider_retain(device))
    {
        if (ui)
        {
            unibusrelease(ui->binding);
        }
        styxclientfree(client);
        return NULL;
    }
    ui->device = device;
    if (!dvm_vfs_move(&ui->claim, claim) || !register_ui(ui))
    {
        unibusrelease(ui->binding);
        return NULL;
    }
    return ui->binding;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
void dvm_paired_ui_end(UnibusBinding *binding)
{
    if (binding)
    {
        PairedUi *ui = pin_binding(binding);
        if (ui)
        {
            unregister_ui(ui);
            unibusrelease(ui->binding);
        }
        unibusrelease(binding);
    }
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
int dvm_paired_ui_active(void)
{
    pthread_mutex_lock(&registry);
    PairedUi *ui = registered_ui;
    while (ui && !__atomic_load_n(&ui->attached, __ATOMIC_ACQUIRE) &&
        !__atomic_load_n(&ui->retired, __ATOMIC_ACQUIRE))
    {
        ui = ui->next;
    }
    int active = ui != NULL;
    pthread_mutex_unlock(&registry);
    return active;
}


/* EN/RU: See paired_ui.h. / См. paired_ui.h. */
void dvm_paired_ui_wake(void)
{
    if (dvm_paired_ui_active())
    {
        dvm_managed_workers_wake();
        dvm_terminal_wake_shared_launch();
    }
}
