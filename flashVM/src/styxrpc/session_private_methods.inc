/* Copyright (c) 2026 bhgv
 * EN: Expose the native state and delegated token of a private channel wrapper.
 * RU: Дать обёртке частного канала доступ к состоянию и выдаваемому жетону.
 */

#define CHANNEL_TOKEN_DIGITS 2U /* Hex characters per capability byte. */
#define CHANNEL_TOKEN_TEXT (STYXRPC_CHANNEL_TOKEN * CHANNEL_TOKEN_DIGITS) /* Exact encoded length. */

/* EN: Check a Number for the UInt32 queue capacity contract.
 * RU: Проверить число по договору ёмкости очереди UInt32. */
bool queue_capacity(const FVM_Value &value, uint32_t *out)
{
    if (value.type != FVM_VALUE_NUMBER || !(value.number >= 0 && value.number <= FVM_UINT32_MAX_NUMBER))
    {
        return false;
    }
    const uint32_t count = static_cast<uint32_t>(value.number);
    if (count != value.number)
    {
        return false;
    }
    *out = count;
    return true;
}


/* EN: Return a VM-owned copy of this handle's opaque token in hex.
 * RU: Вернуть принадлежащую VM шестнадцатеричную копию непрозрачного жетона. */
FVM_Result token_get(FVM_Context *context, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *out,
    void *state)
{
    static const char digits[] = "0123456789abcdef";
    const NamedHandle *handle = static_cast<const NamedHandle *>(state);
    unsigned short text[CHANNEL_TOKEN_TEXT];
    for (size_t i = 0; i < STYXRPC_CHANNEL_TOKEN; ++i)
    {
        text[i * CHANNEL_TOKEN_DIGITS] = digits[handle->token[i] >> 4];
        text[i * CHANNEL_TOKEN_DIGITS + 1] = digits[handle->token[i] & 15];
    }
    return fvm_value_string_utf16(context, text, CHANNEL_TOKEN_TEXT, out);
}


/* EN: Set the buffer limit; acknowledged messages stay in order after shrinking.
 * RU: Задать предел буфера. При уменьшении сохранить порядок принятых сообщений. */
FVM_Result set_capacity(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    NamedHandle *handle = static_cast<NamedHandle *>(state);
    uint32_t capacity;
    if (!handle->file || argc != 1 || !queue_capacity(args[0], &capacity))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    return styxrpc_channel_private_capacity(handle->file, capacity) == STYXRPC_IO_OK ? FVM_OK : FVM_ERROR;
}


enum ChannelView
{
    CHANNEL_PENDING,    /* Buffered messages. */
    CHANNEL_READY,      /* Buffered messages or an available waiting writer. */
    CHANNEL_SEND_WAIT,  /* Pending sends. */
    CHANNEL_RECV_WAIT,  /* Pending receives. */
    CHANNEL_DIRECTIONS  /* Combined wait bits. */
};

/* EN: Read one idle fid's state and select the requested public observation.
 * RU: Прочитать состояние свободного fid и выдать запрошенный показатель. */
template <ChannelView view>
FVM_Result inspect(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *, FVM_Value *out, void *state)
{
    const NamedHandle *handle = static_cast<const NamedHandle *>(state);
    if (argc || !handle->file)
    {
        return FVM_INVALID_ARGUMENT;
    }
    uint32_t counts[3];
    if (styxrpc_channel_private_state(handle->file, counts) != STYXRPC_IO_OK)
    {
        return FVM_ERROR;
    }
    switch (view)
    {
    case CHANNEL_READY:
        fvm_value_boolean(out, counts[0] || counts[1]);
        break;
    case CHANNEL_DIRECTIONS:
        fvm_value_number(out, (counts[1] ? FVM_CHANNEL_WAIT_SEND : 0) | (counts[2] ? FVM_CHANNEL_WAIT_RECV : 0));
        break;
    default:
        fvm_value_number(out, counts[view == CHANNEL_PENDING ? 0 : view == CHANNEL_SEND_WAIT ? 1 : 2]);
        break;
    }
    return FVM_OK;
}


/* [GC:] EN: Install private methods with self as the root of their native state.
 * RU: Установить методы частного канала с self как корнем нативного состояния. */
FVM_Result private_methods(FVM_Context *context, FVM_Object *self, NamedHandle *handle)
{
    static const char *const names[] = {"close", "capacity", "ready", "pending", "waitingSenders",
        "waitingRecvs", "waitDirections"};
    static const FVM_NativeFunction calls[] = {delete_channel, set_capacity, inspect<CHANNEL_READY>,
        inspect<CHANNEL_PENDING>, inspect<CHANNEL_SEND_WAIT>, inspect<CHANNEL_RECV_WAIT>, inspect<CHANNEL_DIRECTIONS>};
    FVM_Result result = fvm_object_define_accessor_rooted(context, self, "token", token_get, NULL, handle, self);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names) && result == FVM_OK; ++i)
    {
        result = fvm_object_define_method_rooted(context, self, names[i], calls[i], handle, self);
    }
    return result;
}
