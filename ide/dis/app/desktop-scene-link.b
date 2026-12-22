# Copyright (c) 2026 bhgv
# EN: Receive frozen scene plans and serve their linked bytes in the paired namespace.
# RU: Принимать снимки планов и выдавать собранные байты в парном пространстве имён.

SceneLinkPath: con "/ide-link-scene"; # Execute-only node owned by the IDE.
SceneLinkSlots: con 4;                # Simultaneous test or export workers per session.
SceneLinkExpiry: con 120000;          # Milliseconds of idle time before a cancelled worker's slot is reclaimed.
SceneLinkWait: con 3000;               # Finish before the native execute deadline.
SceneLinkHeader: con 96;              # Maximum ASCII command prefix, including newline.


# EN: Track one staged plan or its completed result. The resident owns all arrays.
# RU: Хранить один план или его готовый результат. Все массивы принадлежат сервису.
SceneLink: adt
{
    id: int;                # Monotonic correlation identifier, never the slot index.
    touched: int;           # Time of the last accepted command from this worker.
    mode: int;              # FWS, CWS, control-point bounds or debug bundle.
    received: int;          # Exact prefix of plan already written.
    plan: array of byte;    # Input bytes allocated on begin, freed after linking.
    movie: array of byte;   # Complete owned result, immutable until release.
    done: chan of (array of byte, string); # Single completion from the link worker.
};


# EN: Encode one status byte followed by ASCII count or a UTF-8 diagnostic.
# RU: Записать байт статуса и число ASCII или диагностику UTF-8.
scenelinkreply(status: int, message: string): array of byte
{
    text := array of byte message;
    result := array[len text+1] of byte;
    result[0] = byte status;
    result[1:] = text;
    return result;
}


# EN: Accept only canonical nonnegative integer arguments in headers.
# RU: Принимать только канонические неотрицательные целые в заголовках.
scenelinknumber(text: string): int
{
    value := int text;
    if (value < 0 || text != string value) {
        return -1;
    }
    return value;
}


# EN: Normalize and link the borrowed snapshot off the executable node's request loop.
# RU: Подготовить заливки и собрать снимок вне цикла запросов исполняемого узла.
buildscenelink(native: Fircompiler, vector: Idevector, input: array of byte, mode: int,
    done: chan of (array of byte, string))
{
    movie: array of byte;
    message := "";
    {
        if (mode != Fircompiler->SceneBounds) {
            (checked, problem) := vector->swllegacyfills(string input, mode == Fircompiler->SceneDebug);
            message = problem;
            input = array of byte checked;
        }
        if (message == "") {
            (movie, message) = native->scene(input, mode);
        }
    } exception {
        * => message = "The scene linker worker stopped during the build.";
    }
    done <-= (movie, message);
}


# EN: Wake a waiting execute call before the broker's deadline.
# RU: Разбудить ожидание до истечения срока запроса у брокера.
scenelinktimer(sys: Sys, alarm: chan of int)
{
    sys->sleep(SceneLinkWait);
    alarm <-= 1;
}


# EN: Wait for either one worker event or a bounded renewal of this exact request.
# RU: Ждать одного события сборщика либо продления запроса по тому же идентификатору.
scenelinkwait(sys: Sys, link: ref SceneLink): array of byte
{
    alarm := chan[1] of int;
    spawn scenelinktimer(sys, alarm);
    alt {
    (movie, message) := <-link.done =>
        link.done = nil;
        link.movie = movie;
        if (movie == nil) {
            link.id = 0;
            return scenelinkreply(1, message);
        }
        return scenelinkreply(0, string len movie);
    <-alarm =>
        return scenelinkreply(2, "");
    }
}


# EN: Handle one non-begin command against its exact transaction. Reads are
# offset based, and writes accept only the remaining sequential prefix.
# RU: Выполнить команду над точной транзакцией. Чтение использует смещение,
# запись принимает очередной неполученный префикс.
scenelinktransfer(sys: Sys, native: Fircompiler, vector: Idevector, link: ref SceneLink, fields: list of string,
    data: array of byte, start: int): array of byte
{
    command := hd fields;
    arguments := tl tl fields;
    if (command == "F" && arguments == nil && link.plan != nil && link.received == len link.plan) {
        input := link.plan;
        link.plan = nil;
        link.done = chan[1] of (array of byte, string);
        spawn buildscenelink(native, vector, input, link.mode, link.done);
        return scenelinkwait(sys, link);
    }
    if (command == "W" && arguments == nil && link.done != nil) {
        return scenelinkwait(sys, link);
    }
    if (command == "D" && arguments == nil) {
        link.id = 0;
        link.plan = nil;
        link.movie = nil;
        return scenelinkreply(0, "");
    }
    if (len arguments != 1) {
        return scenelinkreply(1, "Invalid scene transfer command");
    }
    offset := scenelinknumber(hd arguments);
    if (command == "A" && link.plan != nil && offset == link.received) {
        length := len data - start;
        if (length > 0 && length <= len link.plan - offset) {
            link.plan[offset:] = data[start:];
            link.received += length;
            return scenelinkreply(0, "");
        }
    }
    if (command == "R" && link.movie != nil && offset >= 0 && offset < len link.movie) {
        wanted := len data - 1;
        if (wanted > len link.movie - offset) {
            wanted = len link.movie - offset;
        }
        result := array[wanted+1] of byte;
        result[0] = byte 0;
        result[1:] = link.movie[offset:offset+wanted];
        return result;
    }
    return scenelinkreply(1, "Invalid scene transfer offset or stage");
}


# EN: Dispatch a bounded request, expiring idle slots while serving active ones.
# Return the newest issued ID with the result for this execute fid.
# RU: Обработать ограниченный запрос, освобождая просроченные слоты.
# Вернуть последний выданный ID и ответ данного fid.
scenelinkrequest(sys: Sys, native: Fircompiler, vector: Idevector, slots: array of ref SceneLink, serial: int,
    data: array of byte): (array of byte, int)
{
    now := sys->millisec();
    available := -1;
    for (index := 0; index < len slots; ++index) {
        link := slots[index];
        if (link != nil && (link.id == 0 || now - link.touched > SceneLinkExpiry)) {
            slots[index] = nil;
        }
        if (slots[index] == nil) {
            available = index;
        }
    }
    for (end := 0; end < len data && end < SceneLinkHeader && data[end] != byte '\n'; ++end) {
    }
    if (end == len data || end == SceneLinkHeader) {
        return (scenelinkreply(1, "Missing scene transfer header"), serial);
    }
    (count, fields) := sys->tokenize(string data[0:end], " ");
    if (count == 1 && hd fields == "G") {
        (bounds, message) := native->scene(data[end+1:], Fircompiler->SceneBounds);
        if (bounds == nil) {
            return (scenelinkreply(1, message), serial);
        }
        reply := array[len bounds+1] of byte;
        reply[0] = byte 0;
        reply[1:] = bounds;
        return (reply, serial);
    }
    if (count < 2 || count > 3) {
        return (scenelinkreply(1, "Invalid scene transfer header"), serial);
    }
    argument := scenelinknumber(hd tl fields);
    if (hd fields == "B" && count == 3 && (argument >= Fircompiler->SceneFws && argument <= Fircompiler->SceneDebug)) {
        length := scenelinknumber(hd tl tl fields);
        if (length < 1 || length > Fircompiler->MaxScenePlan || available < 0) {
            return (scenelinkreply(1, "Scene linker is busy or the plan exceeds its limit"), serial);
        }
        serial += 1;
        if (serial <= 0) {
            serial = 1;
        }
        slots[available] = ref SceneLink(serial, now, argument, 0, array[length] of byte, nil, nil);
        return (scenelinkreply(0, string serial), serial);
    }
    for (index = 0; index < len slots; ++index) {
        link := slots[index];
        if (link != nil && link.id == argument) {
            result := scenelinktransfer(sys, native, vector, link, fields, data, end+1);
            if (link.id == 0) {
                slots[index] = nil;
            } else {
                link.touched = sys->millisec();
            }
            return (result, serial);
        }
    }
    return (scenelinkreply(1, "Scene transaction has expired"), serial);
}


# EN: Publish a node on a dedicated Limbo resident and return its PID to desktop.
# Stop on namespace shutdown. The node and staged movies are scoped to this session.
# RU: Опубликовать узел в отдельном процессе Limbo и вернуть PID приложению.
# При закрытии пространства имён убрать узел и временные ролики.
servescenelinker(control: Processctl, ready: chan of int)
{
    sys := load Sys Sys->PATH;
    exec := load Styxexec Styxexec->PATH;
    native := load Fircompiler Fircompiler->PATH;
    vector := load Idevector Idevector->PATH;
    if (exec == nil || native == nil || vector == nil) {
        ready <-= 0;
        return;
    }
    Node: import exec;
    exec->init();
    node: ref Node;
    {
        node = exec->publish(SceneLinkPath);
    } exception {
        * => ready <-= 0; return;
    }
    ready <-= control->pid();
    slots := array[SceneLinkSlots] of ref SceneLink;
    serial := 0;
    for (;;) {
        request := node.recv();
        if (request == nil) {
            return;
        }
        (reply, issued) := scenelinkrequest(sys, native, vector, slots, serial, request.bytes);
        serial = issued;
        if (len reply > len request.bytes) {
            node.refuse(request);
        } else {
            node.reply(request, reply);
        }
    }
}


# EN: Wait for the worker to publish the link node, then return its PID or zero.
# RU: Дождаться публикации узла линковки и вернуть PID либо ноль.
startscenelinker(control: Processctl): int
{
    ready := chan of int;
    spawn servescenelinker(control, ready);
    return <-ready;
}
