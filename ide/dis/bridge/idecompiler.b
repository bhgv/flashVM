# Copyright (c) 2026 bhgv
# EN: Compile a workspace snapshot and admit its exact revision.
# RU: Компиляция снимка документа и публикация по его точной ревизии.
implement Idecompiler;
include "sys.m";
include "idecore.m";
include "ideworkspace.m";
include "fircompiler.m";
include "idecompiler.m";
include "idefileops.m";


# EN: Send a copied request to the borrowed workspace endpoint and consume its reply.
# Returns the workspace result; no response channel or document authority escapes.
# RU: Отправить копию запроса в owner и получить ответ workspace; канал ответа
# и право владения документом не передаются.
call(owner: chan of Ideworkspace->Request, request: Ideworkspace->Request): Ideworkspace->Reply
{
    request.reply = chan of Ideworkspace->Reply;
    owner <-= request;
    return <-request.reply;
}


# EN: Capture an optional sibling SWC through the worker's namespace.
# A caller-supplied snapshot for the same path takes priority.
# RU: Прочитать соседний SWC в пространстве имён рабочего потока.
# Переданный вызывающим снимок того же пути имеет приоритет.
library(path: string, inputs: array of (string, array of byte)): (array of (string, array of byte), string)
{
    if (len path <= 4 || path[len path - 4:] != ".as3") {
        return (inputs, "");
    }
    sibling := path[:len path - 4] + ".swc";
    logical := sibling;
    if (logical[0] != '/') {
        logical = "/" + logical;
    }
    for (i := 0; i < len inputs; ++i) {
        (name, nil) := inputs[i];
        if (name == logical) {
            return (inputs, "");
        }
    }
    sys := load Sys Sys->PATH;
    if (sys == nil) {
        return (inputs, "");
    }
    (status, entry) := sys->stat(sibling);
    if (status != 0) {
        return (inputs, "");
    }
    if (entry.length > big Idefileops->MaxBytes) {
        return (nil, "SWC exceeds 4 MiB: " + sibling);
    }
    files := load Idefileops Idefileops->PATH;
    if (files == nil) {
        return (nil, "SWC reader unavailable: " + sibling);
    }
    (readstatus, data) := files->readbytes(sys, sibling, Idefileops->MaxBytes);
    if (readstatus != Idefileops->Ok) {
        return (nil, "Cannot read SWC: " + sibling);
    }
    combined := array[len inputs + 1] of (string, array of byte);
    if (len inputs) {
        combined[:] = inputs;
    }
    combined[len inputs] = (logical, data);
    return (combined, "");
}


# EN/RU: See idecompiler.m. / См. idecompiler.m.
project(native: Fircompiler, optimize, debug: int, source: array of byte, path: string,
    includes: array of (string, array of byte)):
    (int, array of byte, array of byte, string, int, int, int, int, string, string)
{
    (inputs, problem) := library(path, includes);
    if (problem != "") {
        return (Fircompiler->Source, nil, nil, problem, 0, 0, -1, 0, "", "");
    }
    return native->compileproject(optimize, debug, source, path, inputs);
}


# EN: Reserve a disjoint range, preserving the original Request layout.
# RU: Использовать отдельный диапазон без изменения структуры Request.
ExactBase: con 100; # EN: First exact request / RU: Первый точный запрос.
ExactStride: con 12; # EN: Three encodings times four debug modes / RU: Три формата по четыре режима.
ExactMinVersion: con 9; # EN: First ABC container / RU: Первый ABC-контейнер.
ExactMaxVersion: con 27; # EN: Last admitted ABC container / RU: Последний допущенный.
ExactEnd: con ExactBase + (ExactMaxVersion-ExactMinVersion+1)*ExactStride; # EN: Exclusive end / RU: Исключающая граница.

# EN: Encode a validated version/encoding/debug tuple in an existing Request cell.
# RU: Упаковать проверенную версию, формат и отладку в существующую ячейку Request.
as3target(swfversion, encoding, debug: int): int
{
    if (swfversion < ExactMinVersion || swfversion > ExactMaxVersion || encoding < Fircompiler->Fws ||
        encoding > Fircompiler->Zws || (encoding == Fircompiler->Zws && swfversion < 13) ||
        debug < 0 || debug > Fircompiler->ListSources) {
        return -1;
    }
    return ExactBase + (swfversion-ExactMinVersion)*ExactStride + encoding*4 + debug;
}


# EN: Decode the cell only after its bounded range has been checked.
# RU: Разобрать ячейку только после проверки её диапазона.
decodeexact(target: int): (int, int, int)
{
    if (target < ExactBase || target >= ExactEnd) {
        return (0, 0, 0);
    }
    value := target - ExactBase;
    version := ExactMinVersion + value/ExactStride;
    encoding := (value%ExactStride)/4;
    debug := value%4;
    if (as3target(version, encoding, debug) != target) {
        return (0, 0, 0);
    }
    return (version, encoding, debug);
}


# EN/RU: See idecompiler.m. / См. idecompiler.m.
projecttarget(native: Fircompiler, optimize, debug, swfversion, encoding: int,
    source: array of byte, path: string, includes: array of (string, array of byte)):
    (int, array of byte, array of byte, string, int, int, int, int, string, string)
{
    # EN/RU: Reject the target before reading a sibling SWC. / Отказ до чтения SWC.
    if (!native->targetavailable(swfversion, encoding) || as3target(swfversion, encoding, debug) < 0 ||
        (optimize != 0 && optimize != 1) || (optimize && (debug == 1 || debug == Fircompiler->DebugScene))) {
        return native->compileprojecttarget(optimize, debug, swfversion, encoding, source, path, includes);
    }
    (inputs, problem) := library(path, includes);
    if (problem != "") {
        return (Fircompiler->Source, nil, nil, problem, 0, 0, -1, 0, "", "");
    }
    return native->compileprojecttarget(optimize, debug, swfversion, encoding, source, path, inputs);
}


# EN: Serve borrowed workspace/native/owner and requests to acknowledged shutdown.
# Only this resident awaits compilation. Workspace admits results by ticket.
# RU: Обслужить workspace/native/owner и requests до подтверждённого завершения.
# Компиляцию ждёт этот резидент. Workspace принимает результаты по билету.
serve(workspace: Ideworkspace, native: Fircompiler,
      owner: chan of Ideworkspace->Request, requests: chan of Request)
{
    command := Idecore->Request(0, Idecore->Snapshot, 0, 0, 0, "", "", nil);
    for (;;) {
        request := <-requests;
        if (request.reply == nil) {
            continue;
        }
        response := Reply(request.id, Ideworkspace->Invalid, -1, 0, "", nil, 0, 0, -1, 0, nil);
        if (request.id < 0) {
            request.reply <-= response;
            continue;
        }
        if (request.operation == Shutdown) {
            response.status = Ideworkspace->Ok;
            request.reply <-= response;
            return;
        }
        (version, encoding, exactdebug) := decodeexact(request.target);
        if (request.operation != Build || request.language < Fircompiler->AS1 ||
            request.language > Fircompiler->Limbo || request.target < Fircompiler->Dis ||
            (version == 0 && request.target > Fircompiler->Swf && request.target != Fircompiler->DebugSwf &&
             request.target != Fircompiler->Swf9) ||
            (version != 0 && request.language != Fircompiler->AS3) ||
            (request.optimize != 0 && request.optimize != 1)) {
            request.reply <-= response;
            continue;
        }
        target := "dis";
        if (request.target == Fircompiler->Fir) {
            target = "fir";
        } else if (request.target == Fircompiler->Swf || request.target == Fircompiler->DebugSwf ||
                   request.target == Fircompiler->Swf9 || version != 0) {
            target = "swf";
        }
        job := Ideworkspace->Request(request.id, Ideworkspace->BeginBuild, request.document,
                                     "", "", command, request.revision, 0, target, 0, nil, 0, nil);
        snapshot := call(owner, job);
        response.status = snapshot.status;
        if (snapshot.status != Ideworkspace->Ok) {
            request.reply <-= response;
            continue;
        }
        response.ticket = snapshot.ticket;
        artifact: array of byte;
        debug: array of byte;
        file, note: string;
        if (version != 0) {
            (response.compiler, artifact, debug, response.diagnostic, response.kind,
             response.line, response.offset, response.length, file, note) =
                projecttarget(native, request.optimize, exactdebug, version, encoding,
                    array of byte snapshot.text, request.path, request.includes);
        } else if (request.language == Fircompiler->AS3 &&
            (request.target == Fircompiler->Swf9 || request.target == Fircompiler->DebugSwf)) {
            profile := Fircompiler->ListSources;
            if (request.target == Fircompiler->DebugSwf) {
                profile = 1;
            }
            (response.compiler, artifact, debug, response.diagnostic, response.kind,
             response.line, response.offset, response.length, file, note) =
                project(native, request.optimize, profile,
                    array of byte snapshot.text, request.path, request.includes);
        } else if (request.language <= Fircompiler->AS2 && request.path != "" && request.path[0] == '/') {
            (response.compiler, artifact, debug, response.diagnostic, response.kind,
             response.line, response.offset, response.length, file, note) =
                native->compilelegacy(request.language, request.target, request.optimize,
                    array of byte snapshot.text, request.path, request.includes);
        } else if (request.includes != nil && request.language == Fircompiler->Limbo && request.target == Fircompiler->Dis) {
            (response.compiler, artifact, debug, response.diagnostic, response.kind,
             response.line, response.offset, response.length, file, note) =
                native->compileworkspace(request.optimize, array of byte snapshot.text, request.path, request.includes);
        } else {
            (response.compiler, artifact, debug, response.diagnostic, response.kind,
             response.line, response.offset, response.length, file, note) =
                native->compile(request.language, request.target, request.optimize, array of byte snapshot.text, request.path);
        }
        if (response.compiler == Fircompiler->Source && response.kind != 0 &&
            (response.line > 0 || response.offset >= 0)) {
            if (note == "") {
                note = response.diagnostic;
            }
            response.location = ref Diagnostic(file, note, response.line, response.offset, response.length);
        }
        job.operation = Ideworkspace->FinishBuild;
        job.ticket = snapshot.ticket;
        job.success = response.compiler == Fircompiler->Ok;
        job.artifact = artifact;
        job.text = response.diagnostic;
        finished := call(owner, job);
        response.status = finished.status;
        if (finished.status == Ideworkspace->Ok && response.compiler == Fircompiler->Ok) {
            response.debug = debug;
        }
        request.reply <-= response;
    }
}


# EN: With borrowed workspace/owner, load the builtin and root it in a new
# resident. Return its endpoint or nil if dependencies are unavailable.
# RU: По workspace/owner загрузить builtin и удержать в новом резиденте.
# Вернуть endpoint либо nil при отсутствии зависимости.
start(workspace: Ideworkspace, owner: chan of Ideworkspace->Request): chan of Request
{
    if (workspace == nil || owner == nil) {
        return nil;
    }
    native := load Fircompiler Fircompiler->PATH;
    if (native == nil) {
        return nil;
    }
    requests := chan of Request;
    spawn serve(workspace, native, owner, requests);
    return requests;
}
