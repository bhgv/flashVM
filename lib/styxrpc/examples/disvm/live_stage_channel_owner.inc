/* Copyright (c) 2026 bhgv
 * EN: Serve a typed C object to a native Limbo channel, then verify the exact echo.
 * RU: Передать типизированный C-объект каналу Limbo и проверить точный возврат.
 */

typedef struct CFieldbox
{
    pthread_mutex_t lock; /* Protect the original fields across client and server threads. */
    int64_t number; /* Limbo int carried in the SDK's wide integer container. */
    int64_t values[2]; /* Fixed original array owned by the C application. */
    char text[16]; /* Original string with an explicit size. */
    size_t text_size; /* Bytes in text. */
    unsigned char root[STYXRPC_FIELD_KEY_SIZE]; /* Test-issued key for the ADT. */
    unsigned char array[STYXRPC_FIELD_KEY_SIZE]; /* Test-issued key for values. */
} CFieldbox;


/* EN: Check the exact scalar encoding before touching the original field.
 * RU: Проверить скалярное кодирование до изменения исходного поля. */
static StyxRpcStatus c_integer(int64_t *number, const StyxRpcFieldRequest *request,
    void *reply, size_t capacity, size_t *used)
{
    if (request->view)
    {
        return STYXRPC_REMOTE_ERROR;
    }
    if (!request->value)
    {
        return styxrpc_value_integer(STYXRPC_VALUE_INT, *number, reply, capacity, used);
    }
    int64_t replacement, previous;
    if (styxrpc_value_get_integer(STYXRPC_VALUE_INT, request->value, request->size, &replacement) != STYXRPC_OK ||
        (request->expected && styxrpc_value_get_integer(STYXRPC_VALUE_INT, request->expected,
            request->expected_size, &previous) != STYXRPC_OK))
    {
        return STYXRPC_REMOTE_ERROR;
    }
    if (request->expected && *number != previous)
    {
        return STYXRPC_MORE;
    }
    *number = replacement;
    return STYXRPC_OK;
}


/* EN: Borrow the exact object fields under their original mutex.
 * RU: Обратиться к точным полям объекта под его исходным мьютексом. */
static StyxRpcStatus c_box_field(void *state, const StyxRpcFieldRequest *request,
    void *reply, size_t capacity, size_t *used)
{
    CFieldbox *box = state;
    StyxRpcStatus result = STYXRPC_REMOTE_ERROR;
    pthread_mutex_lock(&box->lock);
    if (request->indexed && !request->ordinal && request->index < 2 &&
        !memcmp(request->key, box->array, sizeof(box->array)))
    {
        result = c_integer(box->values + request->index, request, reply, capacity, used);
    }
    else if (!request->indexed && !memcmp(request->key, box->root, sizeof(box->root)))
    {
        if (!request->ordinal)
        {
            result = c_integer(&box->number, request, reply, capacity, used);
        }
        else if (request->ordinal == 1 && !request->view && !request->expected)
        {
            if (request->value)
            {
                FVM_SRecord text;
                size_t count;
                if (fvm_srecord_read(request->value, request->size, request->size, &text, &count) == FVM_S_OK &&
                    count == request->size && text.tag == STYXRPC_VALUE_STRING && text.size <= sizeof(box->text))
                {
                    memcpy(box->text, text.payload, text.size);
                    box->text_size = text.size;
                    result = STYXRPC_OK;
                }
            }
            else if (fvm_srecord_write(STYXRPC_VALUE_STRING, box->text, box->text_size, reply, capacity, used) == FVM_S_OK)
            {
                result = STYXRPC_OK;
            }
        }
        else if (request->ordinal == 2 && !request->view && !request->value)
        {
            unsigned char nil[16];
            size_t size;
            if (fvm_srecord_write(STYXRPC_VALUE_NIL, NULL, 0, nil, sizeof(nil), &size) == FVM_S_OK &&
                fvm_srecord_write(STYXRPC_CHANNEL_ELEMENT_TAG, nil, size, reply, capacity, used) == FVM_S_OK)
            {
                result = STYXRPC_OK;
            }
        }
        else if (request->ordinal == 3 && request->view)
        {
            unsigned char view[STYXRPC_FIELD_KEY_SIZE + 4] = {0};
            memcpy(view, box->array, sizeof(box->array));
            view[sizeof(view) - 1] = 2;
            if (fvm_srecord_write(STYXRPC_VALUE_ARRAY_VIEW, view, sizeof(view), reply, capacity, used) == FVM_S_OK)
            {
                result = STYXRPC_OK;
            }
        }
    }
    pthread_mutex_unlock(&box->lock);
    return result;
}


/* EN: Use the same typed channel exchange for a C-owned reference and its echo.
 * RU: Использовать тот же обмен каналом для ссылки владельца C и её возврата. */
static int own_channel_fields(const StyxRpcManagedTarget *call, StyxRpcServer *server)
{
    CFieldbox box = {.lock = PTHREAD_MUTEX_INITIALIZER, .number = 15, .values = {1, 2},
        .text = "native", .text_size = 6, .root = {1, 5, 9}, .array = {2, 6, 10}};
    StyxRpcChannelRef owner = {.context = &box, .access = c_box_field};
    uint32_t pid = 0;
    unsigned char returned[FRAME], request[FRAME], reply[FRAME], node[96], element[128];
    size_t used, size;
    StyxRpcLeasedReply accepted = {0};
    memcpy(owner.key, box.root, sizeof(owner.key));
    int valid = styxrpc_channel_invoke(call, NULL, 0, returned, sizeof(returned), &accepted) == STYXRPC_CALL_OK &&
        accepted.retained_refs && accepted.routes.count == 2 &&
        styxrpc_channel_ref(server, &owner, 0, node, sizeof(node), &used, &pid) == STYXRPC_OK &&
        fvm_srecord_write(STYXRPC_CHANNEL_ELEMENT_TAG, node, used, element, sizeof(element), &size) == FVM_S_OK;
    if (valid)
    {
        StyxRpcChannelResult result;
        StyxRpcSelection op = {.count = 1, .guards = {{accepted.routes.entries[0].channel.key, 0, element, size}}};
        valid = styxrpc_channel_lease_exchange(accepted.lease, 0, &op, CALL_WAIT, NULL, 0,
            request, sizeof(request), reply, sizeof(reply), &result) == STYXRPC_OK;
        op.guards[0] = (StyxRpcGuard){accepted.routes.entries[0].channel.key, 1, NULL, 0};
        valid = valid && styxrpc_channel_lease_exchange(accepted.lease, 0, &op, CALL_WAIT, NULL, 0,
            request, sizeof(request), reply, sizeof(reply), &result) == STYXRPC_OK &&
            result.size == size && !memcmp(result.value, element, size);
        op.guards[0].key = accepted.routes.entries[1].channel.key;
        valid = valid && styxrpc_channel_lease_exchange(accepted.lease, 1, &op, CALL_WAIT, NULL, 0,
            request, sizeof(request), reply, sizeof(reply), &result) == STYXRPC_OK && result.integer == 1;
    }
    styxrpc_channel_lease_release(accepted.lease, 0);
    if (pid)
    {
        valid = styxrpc_program_server_revoke(server, pid) && valid;
    }
    valid = valid && box.number == 23 && box.values[0] == 11 && box.values[1] == 2 &&
        box.text_size == 7 && !memcmp(box.text, "changed", 7);
    pthread_mutex_destroy(&box.lock);
    return valid;
}
