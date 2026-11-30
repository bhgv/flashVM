/* Copyright (c) 2026 bhgv
 * EN: Exercise retained typed channel field reads, writes and indexed rejection.
 * RU: Проверить чтение, запись и отказ индексации поля типизированного канала.
 */


/* EN: Ask the same SDK entry point for an array identity and replace element one.
 * RU: Получить ключ массива и заменить элемент один через ту же функцию SDK. */
static int change_channel_array(StyxRpcFieldTarget target)
{
    unsigned char before[FRAME], reply[FRAME], replacement[96];
    StyxRpcChannelResult result;
    FVM_SRecord array;
    size_t used;
    target.ordinal = 3;
    target.view = 1;
    if (styxrpc_channel_field_until(&target, NULL, 0, before, sizeof(before), &result,
            CALL_WAIT, NULL, NULL) != STYXRPC_OK ||
        fvm_srecord_read(result.value, result.size, FRAME, &array, &used) != FVM_S_OK ||
        array.tag != STYXRPC_VALUE_ARRAY_VIEW || used != result.size)
    {
        return 0;
    }
    target.view = 0;
    target.array = &array;
    target.index = 1;
    target.ordinal = 0;
    if (styxrpc_value_integer(STYXRPC_VALUE_INT, 59, replacement, sizeof(replacement), &used) != STYXRPC_OK ||
        styxrpc_channel_field_until(&target, replacement, used, reply, sizeof(reply), &result,
            CALL_WAIT, NULL, NULL) != STYXRPC_OK)
    {
        return 0;
    }
    target.index = 2;
    return styxrpc_channel_field_until(&target, NULL, 0, reply, sizeof(reply), &result,
        CALL_WAIT, NULL, NULL) == STYXRPC_REMOTE_ERROR;
}


/* EN: Receive an ADT, change its original fields, and return the exact wire identity.
 * RU: Принять ADT, изменить поля оригинала и вернуть точную идентичность. */
static int channel_fields(const StyxRpcManagedTarget *call)
{
    unsigned char request[FRAME], reply[FRAME], received[FRAME], replacement[96];
    StyxRpcLeasedReply accepted = {0};
    int valid = styxrpc_channel_invoke(call, NULL, 0, reply, sizeof(reply), &accepted) == STYXRPC_CALL_OK &&
        accepted.routes.count == 2;
    if (valid)
    {
        StyxRpcChannelResult result;
        StyxRpcSelection operation = {.count = 1, .guards = {{accepted.routes.entries[0].channel.key, 1, NULL, 0}}};
        FVM_SRecord element, reference;
        size_t used;
        valid = styxrpc_channel_lease_exchange(accepted.lease, 0, &operation, CALL_WAIT, NULL, 0, request,
                sizeof(request), received, sizeof(received), &result) == STYXRPC_OK &&
            fvm_srecord_read(result.value, result.size, FRAME, &element, &used) == FVM_S_OK &&
            element.tag == STYXRPC_CHANNEL_ELEMENT_TAG && used == result.size &&
            fvm_srecord_read(element.payload, element.size, FRAME, &reference, &used) == FVM_S_OK && used == element.size;
        if (valid)
        {
            operation.guards[0].recv = 0;
            operation.guards[0].value = result.value;
            operation.guards[0].size = result.size;
            StyxRpcFieldTarget field = {.lease = accepted.lease, .reference = reference};
            int64_t number;
            valid = styxrpc_channel_field_until(&field, NULL, 0, reply, sizeof(reply), &result,
                    CALL_WAIT, NULL, NULL) == STYXRPC_OK &&
                styxrpc_value_get_integer(STYXRPC_VALUE_INT, result.value, result.size, &number) == STYXRPC_OK &&
                number == 7 && styxrpc_value_integer(STYXRPC_VALUE_INT, 29, replacement,
                    sizeof(replacement), &used) == STYXRPC_OK &&
                styxrpc_channel_field_until(&field, replacement, used, reply, sizeof(reply), &result,
                    CALL_WAIT, NULL, NULL) == STYXRPC_OK;
            field.ordinal = 1;
            valid = valid && fvm_srecord_write(STYXRPC_VALUE_STRING, "confirmed", 9,
                    replacement, sizeof(replacement), &used) == FVM_S_OK &&
                styxrpc_channel_field_until(&field, replacement, used, reply, sizeof(reply), &result,
                    CALL_WAIT, NULL, NULL) == STYXRPC_OK && change_channel_array(field) &&
                styxrpc_channel_lease_exchange(accepted.lease, 0, &operation, CALL_WAIT, NULL, 0, request,
                    sizeof(request), reply, sizeof(reply), &result) == STYXRPC_OK;
            operation.guards[0] = (StyxRpcGuard){.key = accepted.routes.entries[1].channel.key,
                .value = replacement};
            valid = valid && styxrpc_value_integer(STYXRPC_VALUE_INT, 1, replacement, sizeof(replacement),
                    &operation.guards[0].size) == STYXRPC_OK &&
                styxrpc_channel_lease_exchange(accepted.lease, 1, &operation, CALL_WAIT, NULL, 0, request,
                    sizeof(request), reply, sizeof(reply), &result) == STYXRPC_OK;
            operation.guards[0] = (StyxRpcGuard){.key = accepted.routes.entries[1].channel.key, .recv = 1};
            valid = valid && styxrpc_channel_lease_exchange(accepted.lease, 1, &operation, CALL_WAIT, NULL, 0, request,
                    sizeof(request), reply, sizeof(reply), &result) == STYXRPC_OK && result.integer == 1;
        }
    }
    styxrpc_channel_lease_release(accepted.lease, 0);
    return valid;
}
