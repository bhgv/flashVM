# Copyright (c) 2026 bhgv
# EN: Own the desktop pane factories and shared protocol.
# RU: Владеть фабриками окон рабочего стола и общим протоколом.


implement Idedeskpane;
include "idesyntax.m";
include "sys.m";
include "uibridge.m";
include "idecore.m";
include "ideinput.m";
include "ideviewport.m";
include "idefileops.m";
include "ideworkspace.m";
include "fircompiler.m";
include "idecompiler.m";
include "idebuildpanel.m";
include "idedeskpane.m";
include "idedeskclip.m";
include "idevector.m";
include "idevectorlabels.m";
include "ideinkworker.m";
include "unibus.m";


# Complete one private document exchange; borrowed endpoint stays live and no
# reply channel escapes. Returns the actual copied document snapshot/status.
call(document: chan of Idecore->Request, operation, revision: int, text: string): Idecore->Reply
{
    replies := chan of Idecore->Reply;
    document <-= Idecore->Request(1, operation, revision, 0, 0, text, "", replies);
    return <-replies;
}


# Select only explicit lower-case bounded frontend suffixes; zero rejects unknown
# source languages before a native library call. path is borrowed immutable text.
language(path: string): int
{
    endings := array[] of {".b", ".bs", ".as1", ".as2", ".as3", ".as"};
    values := array[] of {Fircompiler->Limbo, Fircompiler->Limbo, Fircompiler->AS1, Fircompiler->AS2,
                         Fircompiler->AS3, Fircompiler->AS2};
    for (index := 0; index < len endings; index++) {
        ending := endings[index];
        if (len path >= len ending && path[len path - len ending:] == ending) {
            return values[index];
        }
    }
    return 0;
}


# Select the editor lexical profile independently of compiler availability.
# Untitled source defaults to Limbo; unknown suffixes keep ordinary text presentation.
syntaxlanguage(path: string): int
{
    if (path == "" || language(path) == Fircompiler->Limbo) {
        return Idesyntax->Limbo;
    }
    if (language(path) != 0) {
        return Idesyntax->ActionScript;
    }
    return 0;
}


# Rendezvous with the lazy owner, whose Update/Snapshot never waits for scanning.
# Arguments are copied values; the reply channel is retained until acknowledgement.
syntaxcall(owner: chan of Idesyntax->Command, operation: int,
           job: Idesyntax->Request): Idesyntax->Result
{
    reply := chan of Idesyntax->Result;
    owner <-= Idesyntax->Command(operation, job, reply);
    return <-reply;
}


# Admit complete session clipboard text independently of the broker caller.
# text is borrowed Unicode; return an Idecore status without changing source.
# Keep the shared byte bound and reject values native C-string clipboards cannot
# represent, so a direct library client cannot bypass ordinary UI admission.
clipstatus(text: string): int
{
    if (len text > Idedeskclip->MaxBytes) {
        return Idecore->TooLarge;
    }
    for (index := 0; index < len text; index++) {
        value := text[index];
        if (value <= 0 || value > 16r10ffff || (value >= 16rd800 && value <= 16rdfff)) {
            return Idecore->Invalid;
        }
    }
    if (len array of byte text > Idedeskclip->MaxBytes) {
        return Idecore->TooLarge;
    }
    return Idecore->Ok;
}


# Resolve implementations before exposing a new process. Missing optional native
# compilation leaves an editable window with explicit unavailable Build status.
# The returned channel owns its document until acknowledged Shutdown.
start(kind: int, path, text: string): chan of Request
{
    return startnotified(kind, path, text, nil, 0);
}


# Start one document/presentation owner and an optional private lazy analysis owner.
# Scanner/GC heaps never escape; external readiness carries only the stable identity.
startnotified(kind: int, path, text: string, notices: chan of int, identity: int): chan of Request
{
    limit := Idecore->MaxCharacters;
    if (kind == Vector) {
        limit = Idevector->MaxSVG;
    }
    if (kind < Editor || kind > Debugger || len text > limit) {
        return nil;
    }
    if (kind == Vector) {
        return startvector(path, text, 0, notices, identity, 0, 1, 0);
    }
    sys := load Sys Sys->PATH;
    core := load Idecore Idecore->PATH;
    policy := load Ideinput Ideinput->PATH;
    viewport := load Ideviewport Ideviewport->PATH;
    files := load Idefileops Idefileops->PATH;
    panel := load Idebuildpanel Idebuildpanel->PATH;
    workspace := load Ideworkspace Ideworkspace->PATH;
    compiler := load Idecompiler Idecompiler->PATH;
    if (sys == nil || core == nil || policy == nil || viewport == nil || files == nil || panel == nil || workspace == nil || compiler == nil) {
        return nil;
    }
    syntax: Idesyntax;
    analysis: chan of Idesyntax->Command;
    ready: chan of int;
    if (kind == Editor && notices != nil && identity > 0) {
        syntax = load Idesyntax Idesyntax->PATH;
        if (syntax != nil) {
            ready = chan[1] of int;
            analysis = syntax->startlazy(ready);
        }
    }
    requests := chan of Request;
    spawn serve(kind, path, text, requests, sys, core, policy, viewport, files, panel, workspace, compiler, syntax, analysis, ready, notices, identity);
    return requests;
}


# EN: Give each bound draft its own vector owner and restrict rebinding.
# RU: Выделить каждому черновику отдельного владельца и ограничить перепривязку.
startlibrary(text: string, mode: int, notices: chan of int, identity: int): chan of Request
{
    return startlibraryat(text, mode, 1, 0, notices, identity);
}

startlibraryat(text: string, mode, frame, age: int, notices: chan of int, identity: int): chan of Request
{
    selecting := (mode & LibrarySelect) != 0;
    mode &= ~LibrarySelect;
    if (mode < 1 || mode > 4 || frame < 1 || frame > Idevector->MaxSceneFrames || age < frame-1 ||
        age > Idevector->MaxSceneFrames * Idevector->SceneSlots ||
        text == "" || len text > Idevector->MaxSVG) {
        return nil;
    }
    return startvector("", text, mode, notices, identity, selecting, frame, age);
}

# EN: Parse the initial SVG before admitting a vector owner.
# RU: Проверить начальный SVG перед запуском владельца векторного окна.
startvector(path, text: string, mode: int, notices: chan of int, identity, selecting, frame, age: int): chan of Request
{
    vector := load Idevector Idevector->PATH;
    sys := load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    if (vector == nil || sys == nil || files == nil) {
        return nil;
    }
    doc := vector->create();
    if (text != "") {
        (status, imported) := vector->parse(text);
        if (status != vector->Ok) {
            return nil;
        }
        doc = imported;
    }
    if ((mode == 1 || mode == 3) && doc.scene == "" || (mode == 2 || mode == 4) && doc.scene != "") {
        return nil;
    }
    if (selecting) {
        doc.tool = Idevector->Select;
    }
    endpoint := chan of Request;
    spawn servevector(endpoint, vector, doc, sys, files, path, mode, notices, identity, frame, age);
    return endpoint;
}

include "idedeskpane-text.b";
include "idedeskpane-build.b";
include "idedeskpane-vector.b";
include "idedeskpane-paint.b";
include "idedeskpane-scene.b";
include "idedeskpane-framesource.b";
include "idedeskpane-onion.b";
include "idedeskpane-object.b";
include "idedeskpane-library.b";
include "idedeskpane-library-removal.b";
include "idedeskpane-library-update.b";
include "idedeskpane-layers.b";
include "idedeskpane-keys.b";
include "idedeskpane-sourcekeys.b";
include "idedeskpane-sceneart.b";
include "idedeskpane-layerstructure.b";
include "idedeskpane-ink.b";
include "idedeskpane-diagnostic.b";
