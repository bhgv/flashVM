# Copyright (c) 2026 bhgv
# EN: Compile a workspace snapshot and admit its exact revision.
# RU: Компиляция снимка документа и публикация по его точной ревизии.
implement Idecompiler;
include "idecore.m";
include "ideworkspace.m";
include "fircompiler.m";
include "idecompiler.m";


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
        if (request.operation != Build || request.language < Fircompiler->AS1 ||
            request.language > Fircompiler->Limbo || request.target < Fircompiler->Dis ||
            (request.target > Fircompiler->Swf && request.target != Fircompiler->DebugSwf &&
             request.target != Fircompiler->Swf9) ||
            (request.optimize != 0 && request.optimize != 1)) {
            request.reply <-= response;
            continue;
        }
        target := "dis";
        if (request.target == Fircompiler->Fir) {
            target = "fir";
        } else if (request.target == Fircompiler->Swf || request.target == Fircompiler->DebugSwf ||
                   request.target == Fircompiler->Swf9) {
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
        if (request.language == Fircompiler->AS3 &&
            (request.target == Fircompiler->Swf9 || request.target == Fircompiler->DebugSwf)) {
            (response.compiler, artifact, debug, response.diagnostic, response.kind,
             response.line, response.offset, response.length, file, note) =
                native->compileproject(request.optimize, request.target == Fircompiler->DebugSwf,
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
