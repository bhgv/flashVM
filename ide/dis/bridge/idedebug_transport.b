# Copyright (c) 2026 bhgv
# EN: Present existing C SDK and peer registry counters without changing the session.
# RU: Показывать счётчики C SDK и встречного реестра без изменения сессии.


# EN: Select decimal counters from the native registry's whitespace-separated row.
# RU: Выбрать десятичные счётчики из строки нативного реестра с разделителями-пробелами.
transportregistry(line: string): string
{
    output := "";
    keys := array[] of {"names", "participants", "queued_frames", "waiting_senders",
        "waiting_receivers", "sent_bytes", "received_bytes"};
    labels := array[] of {"Names", "Participants", "Queued frames", "Waiting sends",
        "Waiting reads", "Bytes sent", "Bytes received"};
    (nil, fields) := sys->tokenize(line, " \n");
    for (index := 0; index < len keys; ++index) {
        number := flashfield(fields, keys[index] + "=");
        if (decimal(number)) {
            output += labels[index] + " " + number + "\n";
        }
    }
    return output;
}


# EN: Read both sides from the authorized playback endpoint. Its .state contains
# a C SDK transport sample and, when available, the native peer registry row.
# RU: Прочитать обе стороны через разрешённый endpoint плеера. В .state есть
# снимок транспорта C SDK и, когда доступна, строка нативного реестра.
transport(endpoint: ref Endpoint, fallback: ref Target, result: ref Reply)
{
    path := "";
    title := "IDE link";
    if (fallback != nil) {
        pick route := fallback {
        Flash =>
            path = route.state;
        }
    }
    if (endpoint != nil) {
        pick route := endpoint.target {
        Flash =>
            title = "Attached player";
            path = route.state;
        }
    }
    result.profile = "No StyxRPC diagnostics endpoint is mounted.";
    result.status = Unsupported;
    if (path == "") {
        return;
    }
    rows := flashrows(path);
    result.profile = title + "\n";
    if (flashfield(rows, "rpc.turns=") != "") {
        dispatch := flashfield(rows, "rpc.dispatch_max_ns=");
        if (decimal(dispatch)) {
            dispatch = profms(dispatch);
        }
        result.profile += "\nC SDK transport\nTurns " + metric(flashfield(rows, "rpc.turns="), "") +
            "  Clients " + metric(flashfield(rows, "rpc.clients="), "") +
            "\nQueued reply bytes " + metric(flashfield(rows, "rpc.reply_bytes="), "") +
            "\nPending I/O " + metric(flashfield(rows, "rpc.pending_io="), "") +
            "\nMax dispatch " + metric(dispatch, " ms") + "\n";
    } else {
        result.profile += "\nC SDK transport counters unavailable.\n";
    }
    registry := transportregistry(flashfield(rows, "NATIVESTYXRPC_NAMED "));
    if (registry != "") {
        result.profile += "\nPeer named registry\n" + registry;
    } else {
        result.profile += "\nPeer named registry counters unavailable.\n";
    }
    result.status = Ok;
}
