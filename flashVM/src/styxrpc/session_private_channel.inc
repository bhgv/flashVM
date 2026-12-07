/* Copyright (c) 2026 bhgv
 * EN: Open a private UniBus queue through the attached Styx channel service.
 * RU: Открыть частную очередь UniBus через подключённую службу каналов Styx.
 */

/* EN: Read a digit of a channel token. Return -1 for any other character.
 * RU: Прочитать цифру жетона канала. Вернуть -1 для любого другого символа. */
int token_digit(unsigned char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}


/* EN: Decode the exact counted hex capability into caller-owned storage.
 * RU: Разобрать непрозрачный hex-жетон точной длины в буфер вызывающего. */
bool decode_token(const FVM_Value &value, unsigned char *token)
{
    if (value.type != FVM_VALUE_STRING || fvm_value_string_size(&value) != CHANNEL_TOKEN_TEXT)
    {
        return false;
    }
    for (size_t i = 0; i < STYXRPC_CHANNEL_TOKEN; ++i)
    {
        const int hi = token_digit(value.string[i * CHANNEL_TOKEN_DIGITS]);
        const int lo = token_digit(value.string[i * CHANNEL_TOKEN_DIGITS + 1]);
        if (hi < 0 || lo < 0)
        {
            return false;
        }
        token[i] = static_cast<unsigned char>((hi << 4) + lo);
    }
    return true;
}


/* [ASINC] [GC:] EN: Create or join one unlabeled queue on the shared session.
 * Return the wrapper with an owned fid. The worker's stop hook can cancel admission.
 * RU: Создать очередь без имени в общей сессии либо присоединиться к ней.
 * Вернуть обёртку с собственным fid. Остановка потока может отменить подключение. */
FVM_Result open_private(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    const FVM_StyxRpcMovies *movies = context->styxrpc_movies;
    if (!movies || !movies->named || argc > 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char token[STYXRPC_CHANNEL_TOKEN];
    const bool joining = argc && args->type == FVM_VALUE_STRING;
    uint32_t capacity = 0;
    if (argc && !(joining ? decode_token(args[0], token) : queue_capacity(args[0], &capacity)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    NamedHandle *handle = static_cast<NamedHandle *>(calloc(1, sizeof(*handle)));
    if (!handle)
    {
        return FVM_OUT_OF_MEMORY;
    }
    handle->route.vfs = movies->binding;
    handle->route.client = movies->named;
    handle->route.refs = movies->refs;
    handle->mode = FVM_RECORD_MIXED;
    handle->private_port = true;
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    const StyxRpcIoOutcome status = styxrpc_channel_private_until(handle->route.client, capacity,
        joining ? token : NULL, handle->token, &handle->file, worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    if (status != STYXRPC_IO_OK)
    {
        free(handle);
        return fvm_styxrpc_managed_fail(context, status == STYXRPC_IO_CANCELLED ?
            "private channel open cancelled" : "private channel could not be opened");
    }
    return wrap(context, handle, out);
}
