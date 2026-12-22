// Copyright (c) 2026 bhgv
// EN: Exchange a scene plan and the complete SWF with its Limbo owner.
// RU: Обмениваться планом сцены и готовым SWF с владельцем на Limbo.


// EN: Decode the resident's small ASCII reply after its status byte.
// RU: Прочитать короткий ответ сервиса ASCII после байта статуса.
desktopSWFLinkText = function(reply, strings, start) {
    var parts = [];
    var at = start;
    while (Math.max(0, reply.length - at)) {
        var added = parts.push(strings.fromCharCode(reply[at]));
        at = at + 1;
    }
    return parts.join("");
};


// EN: Stage the ASCII plan in bounded chunks and collect the SWF only after
// successful link. Explicitly release the slot on success and handled refusal.
// RU: Передать план ASCII блоками и принять SWF после успешной сборки.
// Освободить слот при успехе и обработанном отказе.
desktopSWFLink = function(files, strings, text, transfer, plan, mode) {
    var service = "/ide-link-scene";
    var reply = files.exec(service, "B " + mode + " " + plan.length + "\n", 256);
    var result = [false, "Scene linker is unavailable"];
    if (reply.length * !reply[0]) {
        result = transfer(files, strings, text, text(reply, strings, 1), plan, mode);
    } else {
        var message = text(reply, strings, 1);
        if (message) {
            result[1] = message;
        }
    }
    return result;
};


// EN: Transfer one prepared transaction and release its ID when finished.
// RU: Передать подготовленную транзакцию и освободить её ID по завершении.
desktopSWFLinkTransfer = function(files, strings, text, id, plan, mode) {
    var service = "/ide-link-scene";
    var reply = false;
    var at = 0;
    var ready = true;
    while (ready * Math.max(0, plan.length - at)) {
        var part = plan.substr(at, 32768);
        reply = files.exec(service, "A " + id + " " + at + "\n" + part);
        ready = !(reply.length - 1) * !reply[0];
        at = at + part.length;
    }
    var total = 0;
    var failure = "Could not transfer the frozen scene to SWL";
    if (ready) {
        reply = files.exec(service, "F " + id + "\n", 512);
        // EN: The server waits on a completion event within each execute deadline.
        // RU: Сервис ждёт события завершения в пределах срока каждого запроса.
        while (reply[0] == 2) {
            reply = files.exec(service, "W " + id + "\n", 512);
        }
        ready = Math.max(0, reply.length - 1) * !reply[0];
        if (ready) {
            total = text(reply, strings, 1) * 1;
            var limit = 4194304 + 2048;
            if (!(mode - 3)) {
                limit = 4194304 + 16777216;
            }
            ready = Math.max(0, total) * !Math.max(0, total - limit);
            failure = "Scene linker returned an invalid SWF size";
        } else {
            failure = text(reply, strings, 1);
            if (!failure) {
                failure = "Could not link the frozen scene";
            }
        }
    }
    var chunks = [];
    at = 0;
    var block = 2048;
    if (!mode + !(mode - 3)) {
        block = 8192;
    }
    while (ready * Math.max(0, total - at)) {
        var count = Math.min(block, total - at);
        reply = files.exec(service, "R " + id + " " + at + "\n", block + 1);
        ready = !(reply.length - count - 1) * !reply[0];
        if (ready) {
            var added = chunks.push(reply.slice(1));
        } else {
            failure = "Could not read the completed SWF";
        }
        at = at + count;
    }
    var closed = files.exec(service, "D " + id + "\n", 128);
    var result = [false, failure];
    if (ready) {
        result = [chunks, ""];
    }
    return result;
};
