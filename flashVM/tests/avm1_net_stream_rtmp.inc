/* Copyright (c) 2026 bhgv
 * EN: Drive replacement of a confirmed RTMP transfer using the public owner callbacks.
 * RU: Проверить замену подтверждённой передачи RTMP через публичные вызовы владельца.
 */

const char test_application[] = "rtmp://127.0.0.1:1935/live"; /* Granted local application for the stub sink. */

struct RTMPTrace
{
    unsigned long serial; /* Ticket issued to the current stubbed transport. */
    unsigned requests;    /* All admitted transport requests. */
    unsigned opened;      /* Confirmed transfers with playable data. */
    unsigned closed;      /* Reported ends of previously confirmed transfers. */
    FVM_Object *restart;  /* Optional alternative stream selected by the close callback. */
};


/* EN: Verify the exact app URL and flags on the queued transport request.
 * RU: Проверить адрес приложения и флаги запроса в транспорте. */
FVM_Result acquire_rtmp(FVM_Context *, FVM_Object *, const FVM_AVM1DataRequestInfo *info,
    unsigned long serial, void *userdata)
{
    RTMPTrace &trace = *static_cast<RTMPTrace *>(userdata);
    const fvm_detail::string url(info->url, info->url_size);
    const char expected[] = "rtmp://127.0.0.1:1935/live/demo";
    check(info->method == FVM_AVM1_DATA_GET && url == expected &&
        info->flags == (FVM_AVM1_DATA_RTMP_MEDIA | FVM_AVM1_DATA_STREAM_BODY), "queue the granted RTMP play");
    trace.serial = serial;
    ++trace.requests;
    return FVM_OK;
}


/* [GC:] EN: Observe the connection during status and optionally reenter play.
 * RU: Проверить состояние соединения в обработчике и при необходимости вызвать play. */
FVM_Result rtmp_status(FVM_Context *context, FVM_Object *connection, unsigned count, const FVM_Value *args,
    FVM_Value *, void *userdata)
{
    RTMPTrace &trace = *static_cast<RTMPTrace *>(userdata);
    check(count == 1 && args[0].type == FVM_VALUE_OBJECT, "deliver one RTMP status object");
    const FVM_Value code = property(context, args[0].object, "code");
    const bool connected = property(context, connection, "isConnected").boolean != 0;
    check(code.type == FVM_VALUE_STRING, "read RTMP status code");
    if (!std::strcmp(code.string, "NetConnection.Connect.Success"))
    {
        check(connected, "mark the RTMP transfer open before callback");
        ++trace.opened;
    }
    else if (!std::strcmp(code.string, "NetConnection.Connect.Closed"))
    {
        check(!connected && trace.requests == trace.opened, "publish closure before queueing a new transfer");
        ++trace.closed;
        if (trace.restart)
        {
            FVM_Object *restart = trace.restart;
            trace.restart = 0;
            FVM_Value stream;
            fvm_value_string(&stream, "demo");
            invoke(context, restart, "play", &stream);
        }
    }
    else
    {
        check(false, "unexpected RTMP status");
    }
    return FVM_OK;
}


/* [GC:] EN: Simulate the AVM1 root and streaming transport to check event order
 * with stale EOF and play from inside the application's close callback.
 * RU: Проверить порядок событий при просроченном EOF и вызове play из
 * обработчика закрытия с помощью корня AVM1 и тестового транспорта. */
void verify_rtmp_replacement(FVM_Context *context, const unsigned char *header, size_t header_size)
{
    FVM_Object *root = 0, *connection = 0, *stream = 0, *alternate = 0;
    movie_screen(context, &root, true);
    const char source[] = "rtmp-replacement.swf";
    check(fvm_movieclip_set_source(context, root, source, sizeof(source) - 1) == FVM_OK,
        "set a local source for exact RTMP admission");
    context->avm1_base_clip = root;
    RTMPTrace trace = {0, 0, 0, 0, 0};
    check(fvm_avm1_set_data_request_ex(context, acquire_rtmp, &trace) == FVM_OK &&
        fvm_avm1_enable_local_rtmp(context, root) == FVM_OK &&
        fvm_construct(context, "NetConnection", 0, 0, &connection) == FVM_OK &&
        fvm_gc_pin(context, connection) == FVM_OK &&
        fvm_object_define_method_rooted(context, connection, "onStatus", rtmp_status, &trace, 0) == FVM_OK,
        "install RTMP transport and connection callbacks");
    FVM_Value argument, app, name;
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_OBJECT;
    argument.object = connection;
    fvm_value_string(&app, test_application);
    fvm_value_string(&name, "demo");
    check(invoke(context, connection, "connect", &app).boolean &&
        fvm_construct(context, "NetStream", 1, &argument, &stream) == FVM_OK && fvm_gc_pin(context, stream) == FVM_OK &&
        fvm_construct(context, "NetStream", 1, &argument, &alternate) == FVM_OK && fvm_gc_pin(context, alternate) == FVM_OK,
        "admit the application and create two streams");
    Bytes flv;
    flv.assign(header, header + header_size);
    picture(flv, 0xff0000, 0);
    invoke(context, stream, "play", &name);
    const unsigned long first = trace.serial;
    check(fvm_avm1_data_update(context, stream, first, FVM_AVM1_DATA_CHUNK, flv.begin(), flv.size()) == FVM_OK &&
        trace.opened == 1, "confirm the first RTMP transfer");
    invoke(context, stream, "play", &name);
    const unsigned long second = trace.serial;
    check(trace.closed == 1 && trace.requests == 2 && second != first &&
        fvm_avm1_data_update(context, stream, first, FVM_AVM1_DATA_COMPLETE, flv.begin(), flv.size()) == FVM_NOT_FOUND,
        "retire the previous transfer exactly once and disregard its stale EOF");
    check(fvm_avm1_data_update(context, stream, second, FVM_AVM1_DATA_CHUNK, flv.begin(), flv.size()) == FVM_OK &&
        trace.opened == 2, "confirm the replacement");
    trace.restart = alternate;
    invoke(context, stream, "play", &name);
    check(trace.requests == 3 && trace.closed == 2 && trace.serial != second &&
        fvm_avm1_data_update(context, stream, second, FVM_AVM1_DATA_FAILED, 0, 0) == FVM_NOT_FOUND,
        "let the reentrant alternative play win");
    check(fvm_avm1_data_update(context, alternate, trace.serial, FVM_AVM1_DATA_COMPLETE, flv.begin(), flv.size()) == FVM_OK &&
        trace.opened == 3 && trace.closed == 3, "the current transfer alone receives success and EOF");
    invoke(context, connection, "close");
    check(trace.closed == 3, "closing the admitted app after EOF has no duplicate notice");
    fvm_gc_unpin(context, alternate);
    fvm_gc_unpin(context, stream);
    fvm_gc_unpin(context, connection);
    context->avm1_base_clip = 0;
    check(fvm_avm1_set_data_request_ex(context, 0, 0) == FVM_OK, "release the stubbed host transport");
}
