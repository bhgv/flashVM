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
include "limboscript.m";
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


# Own one editor/log/help process. All dependencies and mutable document/input
# state remain on this stack. Native compilation/file I/O block the VM owner;
# separate Limbo processes do not imply parallel native parser or UI execution.
serve(kind: int, path, text: string, requests: chan of Request, sys: Sys,
      core: Idecore, policy: Ideinput, viewport: Ideviewport, files: Idefileops, panel: Idebuildpanel,
      workspace: Ideworkspace, compiler: Idecompiler, syntax: Idesyntax,
      analysis: chan of Idesyntax->Command, ready, notices: chan of int, identity: int)
{
    document: chan of Idecore->Request;
    builds: chan of Idebuildpanel->Request;
    state := policy->create();
    visible := viewport->create();
    visible.rows = 10;
    current := Idecore->Reply(0, core->Ok, 0, 0, 0, "", -1, -1, -1, -1, -1);
    if (kind == Editor) {
        document = core->start();
        current = call(document, core->Open, 0, text);
        policy->observe(state, current);
        builds = panel->start(core, document, workspace, compiler);
    }
    savedsource := text; # Last acknowledged disk image for a guarded source save.
    diagnostic := "";
    annotation: ref Annotation; # Owned absolute selection and compiler message.
    annotationrevision := 0; # Exact annotated document revision.
    annotationpath := ""; # Exact path when the annotation was admitted.
    helpfirst := 0;
    pointing := 0; # Active admitted pointer sequence for this document only.
    pointanchor := 0; # Full scalar endpoint captured at pointer begin.
    submittedrevision := -1;
    submittedlanguage := 0;
    syntaxticket := 0;
    localeditor := 0; # Paired source panes use the ActionScript lexical worker.
    colored := Idesyntax->Result(0, 0, 0, Idesyntax->Pending, nil, 0, 0, 0);
    for (;;) {
        request: Request;
        if (analysis == nil) {
            request = <-requests;
        } else {
            alt {
            request = <-requests => ;
            <-ready =>
                colored = syntaxcall(analysis, syntax->Snapshot,
                    Idesyntax->Request(0, 0, 0, "", 0));
                if (notices != nil) {
                    alt {
                    notices <-= identity => ;
                    * => ;
                    }
                }
                continue;
            }
        }
        if (request.reply == nil) {
            continue;
        }
        if ((request.operation != Place && request.operation != Snapshot) ||
            (request.operation == Place && request.event == nil)) {
            pointing = 0;
        }
        transfer := "";
        failure: ref Failure;
        saveerror := "";
        status := core->Invalid;
        stop := 0;
        if (request.id >= 0) {
            if (request.operation == Shutdown) {
                if (analysis != nil) {
                    syntaxcall(analysis, syntax->Shutdown, Idesyntax->Request(0, 0, 0, "", 0));
                    analysis = nil;
                }
                if (builds != nil) {
                    answers := chan of Idebuildpanel->Reply;
                    builds <-= Idebuildpanel->Request(1, panel->Shutdown, 0, 0, 0, 0, "", answers);
                    stopped := <-answers;
                    if (stopped.status != panel->Ok) {
                        raise "fail: desktop pane compiler shutdown";
                    }
                }
                if (document != nil) {
                    current = call(document, core->Shutdown, current.revision, "");
                    if (current.status != core->Ok) {
                        raise "fail: desktop pane document shutdown";
                    }
                }
                status = core->Ok;
                stop = 1;
            } else if (request.operation == CancelPointer) {
                pointing = 0;
                status = core->Ok;
            } else if (request.operation == Snapshot) {
                if (kind == Editor && request.text == "paired") {
                    localeditor = 1;
                }
                status = core->Ok;
            } else if (kind == Editor && request.operation == FetchSource) {
                transfer = current.text;
                status = core->Ok;
            } else if (kind == Editor && request.operation == SyncSource && request.event != nil) {
                event := request.event;
                status = core->Conflict;
                limit := len current.text;
                if (event.code == 1) {
                    limit = len request.text;
                }
                if (event.flags == current.revision && event.first >= 0 && event.first <= limit &&
                    event.second >= 0 && event.second <= limit && (event.code == 1 || event.code == 2)) {
                    status = core->Ok;
                    if (event.code == 1) {
                        replies := chan of Idecore->Reply;
                        document <-= Idecore->Request(1, core->Replace, current.revision,
                            0, len current.text, request.text, "", replies);
                        current = <-replies;
                        status = current.status;
                    }
                    if (status == core->Ok) {
                        policy->select(state, current, event.first, event.second);
                    }
                }
            } else if (request.operation == SetText && (kind == Console || kind == Debugger) && len request.text <= 4096) {
                text = request.text;
                if (kind == Debugger && helpfirst > len text - 200) {
                    helpfirst = len text - 200;
                    if (helpfirst < 0) {
                        helpfirst = 0;
                    }
                }
                status = core->Ok;
            } else if ((kind == Help || kind == Debugger) && request.operation == Input && request.event != nil) {
                if (request.event.kind == Uibridge->Key && request.event.flags == 1) {
                    if (request.event.code == 34) {
                        helpfirst += 150;
                    }
                    if (request.event.code == 33) {
                        helpfirst -= 150;
                    }
                    if (helpfirst > len text - 200) {
                        helpfirst = len text - 200;
                    }
                    if (helpfirst < 0) {
                        helpfirst = 0;
                    }
                }
                status = core->Ok;
            } else if (kind == Editor) {
                if ((request.operation == FindText || request.operation == ReplaceText) && request.event != nil) {
                    current = call(document, core->Snapshot, 0, "");
                    status = core->Conflict;
                    if (request.event.flags == current.revision && request.text != "") {
                        replies := chan of Idecore->Reply;
                        operation := core->Find;
                        first := state.caret;
                        if (request.operation == ReplaceText) {
                            operation = core->ReplaceAll;
                            first = 0;
                        }
                        document <-= Idecore->Request(1, operation, current.revision, first,
                            len current.text, request.text, request.event.text, replies);
                        current = <-replies;
                        if (request.operation == FindText && current.status == core->NotFound && first != 0) {
                            document <-= Idecore->Request(1, core->Find, current.revision, 0,
                                len current.text, request.text, "", replies);
                            current = <-replies;
                        }
                        status = current.status;
                        policy->observe(state, current);
                        if (status == core->Ok && request.operation == FindText) {
                            policy->select(state, current, current.offset, current.offset + len request.text);
                        }
                    }
                } else if (request.operation == ExportSelection || request.operation == CutSelection ||
                    request.operation == PasteSelection) {
                    current = call(document, core->Snapshot, 0, "");
                    policy->observe(state, current);
                    first := state.anchor;
                    last := state.caret;
                    if (first > last) {
                        first = state.caret;
                        last = state.anchor;
                    }
                    status = core->Ok;
                    if ((request.operation == FindText || request.operation == ReplaceText) && request.event != nil) {
                    current = call(document, core->Snapshot, 0, "");
                    status = core->Conflict;
                    if (request.event.flags == current.revision && request.text != "") {
                        replies := chan of Idecore->Reply;
                        operation := core->Find;
                        first := state.caret;
                        if (request.operation == ReplaceText) {
                            operation = core->ReplaceAll;
                            first = 0;
                        }
                        document <-= Idecore->Request(1, operation, current.revision, first,
                            len current.text, request.text, request.event.text, replies);
                        current = <-replies;
                        if (request.operation == FindText && current.status == core->NotFound && first != 0) {
                            document <-= Idecore->Request(1, core->Find, current.revision, 0,
                                len current.text, request.text, "", replies);
                            current = <-replies;
                        }
                        status = current.status;
                        policy->observe(state, current);
                        if (status == core->Ok && request.operation == FindText) {
                            policy->select(state, current, current.offset, current.offset + len request.text);
                        }
                    }
                } else if (request.operation == ExportSelection) {
                        selected := current.text[first:last];
                        status = clipstatus(selected);
                        if (status == core->Ok) {
                            transfer = selected;
                        }
                    } else {
                        proposal := request.event;
                        status = core->Conflict;
                        if (proposal != nil && proposal.kind == Uibridge->Request &&
                            proposal.flags == current.revision && proposal.first == first && proposal.second == last) {
                            replacement := request.text;
                            if (request.operation == CutSelection) {
                                replacement = "";
                            }
                            status = core->Ok;
                            if ((request.operation == CutSelection && first != last) ||
                                (request.operation == PasteSelection && replacement != "")) {
                                status = clipstatus(replacement);
                                if (status == core->Ok) {
                                    replies := chan of Idecore->Reply;
                                    document <-= Idecore->Request(1, core->Replace, current.revision,
                                        first, last, replacement, "", replies);
                                    current = <-replies;
                                    status = current.status;
                                    policy->observe(state, current);
                                    if (status == core->Ok) {
                                        policy->select(state, current, first + len replacement, first + len replacement);
                                    }
                                }
                            }
                        }
                    }
                } else if (request.operation == Place && request.event != nil) {
                    # Refresh after an earlier rejected edit/build; its status
                    # must not make a valid unchanged-revision selection fail.
                    current = call(document, core->Snapshot, 0, "");
                    policy->observe(state, current);
                    proposal := request.event;
                    status = core->Conflict;
                    if (proposal.kind == Uibridge->Request && proposal.flags == current.revision &&
                        proposal.code >= 1 && proposal.code <= 3 && proposal.first >= 0 &&
                        proposal.first <= len current.text && proposal.second >= 0 && proposal.second <= 1) {
                        if (proposal.code == 1) {
                            pointanchor = proposal.first;
                            if (proposal.second) {
                                pointanchor = state.anchor;
                            }
                            pointing = 1;
                        }
                        if (pointing && policy->select(state, current, pointanchor, proposal.first)) {
                            status = core->Ok;
                        }
                        if (proposal.code == 3) {
                            pointing = 0;
                        }
                    } else {
                        pointing = 0;
                    }
                } else if (request.operation == Input) {
                    pointing = 0;
                    (valid, view) := policy->apply(core, document, state, request.event);
                    if (valid) {
                        current = view.document;
                        status = current.status;
                    }
                } else if (request.operation == Relocate) {
                    path = request.text;
                    annotation = nil;
                } else if (request.operation == Open) {
                    pointing = 0;
                    status = core->Conflict;
                    if (current.revision == current.saved) {
                        (readstatus, source) := files->read(sys, request.text, Idevector->MaxSVG);
                        status = core->Invalid;
                        if (readstatus == files->Ok) {
                            current = call(document, core->Close, current.revision, "");
                            if (current.status == core->Ok) {
                                current = call(document, core->Open, current.revision, source);
                                if (current.status == core->Ok) {
                                    path = request.text;
                                    savedsource = current.text;
                                    policy->observe(state, current);
                                }
                            }
                            status = current.status;
                        }
                    }
                } else if (request.operation == Save || request.operation == SaveRevision) {
                    destination := request.text;
                    if (destination == "") {
                        destination = path;
                    }
                    permitted := request.operation == Save;
                    if (request.operation == SaveRevision) {
                        status = core->Conflict;
                        saveerror = "Editor revision changed. Edits kept.";
                        if (request.event != nil && request.event.flags == current.revision &&
                            destination == path && path != "") {
                            (readstatus, disk) := files->read(sys, path, files->MaxBytes);
                            saveerror = "Cannot verify the workspace file. Edits kept.";
                            if (readstatus == files->Ok) {
                                saveerror = "File changed on disk. Edits kept.";
                                permitted = disk == savedsource;
                            }
                        }
                    }
                    if (permitted) {
                        if (files->write(sys, destination, current.text) == files->Ok) {
                            path = destination;
                            current = call(document, core->MarkSaved, current.revision, "");
                            status = current.status;
                            if (status == core->Ok) {
                                savedsource = current.text;
                            }
                        } else if (request.operation == SaveRevision) {
                            status = core->Invalid;
                            saveerror = "Could not write the workspace file. Edits kept.";
                        }
                    }
                } else if (request.operation == MarkDiagnostic) {
                    if (request.event == nil) {
                        annotation = nil;
                        status = core->Ok;
                    } else {
                        (status, annotation) = markdiagnostic(core, policy, document, current, state, request);
                        annotationrevision = current.revision;
                        annotationpath = path;
                        if (annotation != nil && annotation.line > 0) {
                            firstline := annotation.line - 2;
                            if (firstline < 1) {
                                firstline = 1;
                            }
                            visible.first = policy->locate(current.text, firstline, 1);
                        }
                    }
                } else if (request.operation == Build || request.operation == Diagnostic) {
                    diagnostic = "Compiler unavailable";
                    label := path;
                    if (label == "" && request.event != nil && request.event.text != "") {
                        label = "/" + request.event.text;
                    }
                    sourcekind := language(label);
                    running := request.operation == Build && request.text == "run";
                    if (running && (sourcekind != Fircompiler->Limbo ||
                        (len label >= 3 && label[len label-3:] == ".bs"))) {
                        diagnostic = "Run buffer requires a Limbo .b program with an entry point.";
                    } else if (builds != nil && (sourcekind != 0 || request.operation == Diagnostic)) {
                        operation := panel->Build;
                        target := Fircompiler->Swf;
                        if (sourcekind == Fircompiler->Limbo) {
                            target = Fircompiler->Dis;
                        }
                        if (request.operation == Diagnostic) {
                            operation = panel->Diagnostic;
                        }
                        answers := chan of Idebuildpanel->Reply;
                        builds <-= Idebuildpanel->Request(1, operation, current.revision, sourcekind, target, 1, label, answers);
                        built := <-answers;
                        if (built.location != nil) {
                            location := built.location;
                            failure = ref Failure(location.file, location.note, location.line,
                                location.offset, location.length);
                        }
                        diagnostic = "Build status=" + string built.status + " stage=" + string built.compiler + " " + built.diagnostic;
                        if (built.status == panel->NoDiagnostic && failure == nil) {
                            diagnostic = "No selectable source error for this revision. " + built.diagnostic;
                        }
                        if (built.status == panel->Ok) {
                            status = core->Ok;
                            if (request.operation == Diagnostic) {
                                current = built.document;
                                policy->select(state, current, current.offset, current.selection_end);
                            } else if (running) {
                                scripts := load Limboscript Limboscript->PATH;
                                builds <-= Idebuildpanel->Request(1, panel->Artifact, current.revision, 0, 0, 0, "", answers);
                                image := <-answers;
                                diagnostic = "Could not start the compiled buffer.";
                                if (scripts != nil && image.status == panel->Ok && scripts->run(image.artifact)) {
                                    diagnostic = "Started " + label + " from the editor buffer.";
                                } else {
                                    status = core->Invalid;
                                }
                            }
                        } else if (built.status == panel->Conflict) {
                            status = core->Conflict;
                        }
                    } else if (builds != nil) {
                        diagnostic = "Choose .b, .bs, .as, .as1, .as2 or .as3 before Build";
                    }
                }
            }
        }
        body := text;
        first := 0;
        caret := 0;
        anchor := 0;
        if (kind == Editor) {
            (start, finish, unusedtop) := viewport->window(visible, current.text, state.caret, 1);
            first = start;
            if (state.caret > first + 200) {
                first = state.caret - 120;
            }
            last := first + 200;
            if (last > finish) {
                last = finish;
            }
            if (last < state.caret) {
                last = state.caret;
            }
            if (last > len current.text) {
                last = len current.text;
            }
            body = current.text[first:last];
            caret = state.caret - first;
            anchor = state.anchor - first;
            if (anchor < 0) {
                anchor = 0;
            }
            if (anchor > len body) {
                anchor = len body;
            }
        } else if (len body > 200) {
            if (kind == Help || kind == Debugger) {
                first = helpfirst;
            }
            if (kind == Console) {
                first = len body - 200;
            }
            last := first + 200;
            if (last > len body) {
                last = len body;
            }
            body = body[first:last];
        }
        rangefirst := state.anchor;
        rangelast := state.caret;
        if (rangefirst > rangelast) {
            rangefirst = state.caret;
            rangelast = state.anchor;
        }
        line := 1;
        if (kind == Editor) {
            for (scalar := 0; scalar < first; scalar++) {
                if (current.text[scalar] == '\n') {
                    line++;
                }
            }
        }
        colors := "";
        if (analysis != nil && kind == Editor && !localeditor) {
            profile := syntaxlanguage(path);
            if (profile != 0 &&
                (submittedrevision != current.revision || submittedlanguage != profile)) {
                if (syntaxticket == Sys->Maxint) {
                    raise "fail: syntax correlation exhausted";
                }
                syntaxticket++;
                colored = syntaxcall(analysis, syntax->Update,
                    Idesyntax->Request(syntaxticket, current.revision, profile, current.text, 0));
                submittedrevision = current.revision;
                submittedlanguage = profile;
            }
            colors = syntax->project(colored, current.revision, profile, first, len body);
        }
        if (annotation != nil && (annotationrevision != current.revision || annotationpath != path)) {
            annotation = nil;
        }
        response := Reply(request.id, status, kind, path, body, current.revision,
                          current.saved, first, caret, anchor, rangefirst, rangelast, transfer, line, diagnostic,
                          "", nil, 0, colors, failure, projectdiagnostic(annotation, first, len body));
        if (request.operation == SaveRevision && status != core->Ok) {
            response.diagnostic = saveerror;
        }
        if (request.operation == FetchSource || request.operation == SyncSource) {
            response.anchor = state.anchor;
            response.caret = state.caret;
        }
        request.reply <-= response;
        if (stop) {
            return;
        }
    }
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
    limit := 65536;
    if (kind == Vector) {
        limit = Idevector->MaxSVG;
    }
    if (kind < Editor || kind > Debugger || len text > limit) {
        return nil;
    }
    if (kind == Vector) {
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
        endpoint := chan of Request;
        spawn servevector(endpoint, vector, doc, sys, files, path, notices, identity);
        return endpoint;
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


# Own one vector document and its history independently of every text editor.
# All UI/document commands arrive through the ordinary pane channel. File calls
# may block this owner. No native graphics/VM pointer or mutable path is shared.
servevector(requests: chan of Request, vector: Idevector, doc: ref Idevector->Document,
            sys: Sys, files: Idefileops, path: string, notices: chan of int, identity: int)
{
    labels := load Idevectorlabels Idevectorlabels->PATH;
    if (labels == nil) {
        raise "fail: vector tool labels";
    }
    control := 0;
    diagnostic := "";
    inkack := 0; # Highest adopted native token; fence follows the actual outgoing wire.
    native: Unibus;
    nativepending := 0; # Mixed portable input must first adopt all frozen native trajectories.
    inkfailure := 0; # A failed native handoff must never publish an incomplete Save.
    jobs: chan of ref Ideinkworker->Job;
    completed := chan of ref Ideinkworker->Done;
    busy := 0;
    inkworker := load Ideinkworker Ideinkworker->PATH;
    if (inkworker == nil) {
        raise "fail: vector ink worker";
    }
    notifications: chan of int;
    codec := load Uibridge Uibridge->PATH;
    scheduled := doc.revision;
    if (notices != nil && identity > 0) {
        (jobs, completed) = inkworker->start(vector);
        notifications = inkworker->notifier(notices, identity);
    }
    for (;;) {
        request: Request;
        alt {
        done := <-completed =>
            busy = 0;
            if (done.revision == doc.revision) {
                if (done.retained) {
                    inkworker->apply(vector, doc, done);
                    if (done.token != 0) {
                        inkack = done.token;
                        nativepending = 0;
                    }
                } else {
                    inkfailure = 1;
                }
                diagnostic = "Vector approximation complete";
                if (done.status != Idevector->Ok) {
                    diagnostic = "Refinement refused; raw ink retained";
                }
                notifications <-= 1;
            }
            continue;
        request = <-requests => ;
        }
        if (request.reply == nil) {
            continue;
        }
        if (request.operation == Save || request.operation == FetchSource || request.operation == SyncSource ||
            request.operation == Shutdown || request.operation == Open ||
            request.operation == ExportSelection || request.operation == CutSelection || request.operation == PasteSelection ||
            (request.operation == VectorControl && request.event != nil &&
             (request.event.code == 5 || request.event.code == 6)) ||
            (request.operation == DrawStroke && nativepending) ||
            (request.operation == Draw && request.event != nil && request.event.code == 1 && request.event.text == "" &&
             (nativepending || (doc.tool != vector->Brush && doc.tool != vector->Pen))) ||
            (request.operation == Input && request.event != nil &&
             request.event.kind == Uibridge->Key && (request.event.code == 90 || request.event.code == 89 || request.event.code == 8 || request.event.code == 46))) {
            while (busy) {
                done := <-completed;
                busy = 0;
                if (done.revision == doc.revision) {
                    if (done.retained) {
                        inkworker->apply(vector, doc, done);
                        if (done.token != 0) {
                            inkack = done.token;
                            nativepending = 0;
                        }
                    } else {
                        inkfailure = 1;
                    }
                }
            }
        }
        status := Idecore->Ok;
        transfer := "";
        rangefirst := 0;
        rangelast := 0;
        stop := 0;
        if (request.operation == Shutdown) {
            vector->cancel(doc);
            stop = 1;
        } else if (request.operation == FetchSource) {
            # EN/RU: Canonical file snapshot / Канонический снимок файла.
            transfer = vector->svg(doc);
        } else if (request.operation == SyncSource) {
            # EN/RU: Validate a frozen AS drawing before saving / Проверить снимок AS перед записью.
            e := request.event;
            status = Idecore->Conflict;
            if (e != nil && e.code == 1 && e.flags == doc.revision && doc.revision < Sys->Maxint) {
                (parsed, incoming) := vector->parse(request.text);
                status = vectorstatus(parsed);
                if (parsed == vector->Ok) {
                    incoming.revision = doc.revision + 1;
                    incoming.saved = doc.saved;
                    doc = incoming;
                }
            }
        } else if (doc.project != "" && (request.operation == DrawStroke || request.operation == Draw ||
            request.operation == VectorControl || request.operation == PasteSelection || request.operation == CutSelection)) {
            status = Idecore->Conflict;
        } else if (request.operation == DrawStroke) {
            status = Idecore->Conflict;
            if (!inkfailure) {
                status = portablestroke(vector, doc, request, jobs != nil);
            }
        } else if (request.operation == Draw) {
            e := request.event;
            expected := doc.revision + (len doc.points != 0);
            # Native pointer id carries the copied screen/page pick conversion.
            # Portable clients keep the explicit20 logical-unit default.
            if (e != nil && e.id > 65536 && e.id <= 2065536) {
                doc.pickradius = real (e.id-65536)/1000.0;
            }
            if (e == nil || e.kind != Uibridge->Request ||
                (e.text != "" && ((e.code != 1 && e.code != 3) || len array of byte e.text != 8))) {
                status = Idecore->Invalid;
            } else if (e.flags != expected) {
                status = Idecore->Conflict;
            } else if (inkfailure) {
                status = Idecore->Conflict;
            } else if (e.text != "" && e.code == 3 && doc.tool != vector->Brush && doc.tool != vector->Pen) {
                (valid, token) := codec->parseword(array of byte e.text, 0);
                if (!valid || token <= 0) {
                    status = Idecore->Invalid;
                } else {
                    status = vectorstatus(vector->defer(doc, e.code, e.first, e.second));
                    if (status == Idecore->Ok) {
                        inkack = token;
                    }
                }
            } else if (e.text != "" && e.code == 3) {
                (valid, token) := codec->parseword(array of byte e.text, 0);
                if (!valid || token <= 0 || jobs == nil || len doc.points == 0) {
                    status = Idecore->Invalid;
                } else {
                    snapshot := inkworker->copy(vector, doc);
                    previous := doc.revision;
                    vector->cancel(doc);
                    doc.revision++;
                    scheduled = doc.revision;
                    job := ref Ideinkworker->Job(doc.revision, snapshot, token, previous);
                    nativepending = 1;
                    jobs <-= job;
                    busy = 1;
                    diagnostic = "Latest ink submitted for vectorization";
                }
            } else {
                if (jobs != nil) {
                    status = vectorstatus(vector->defer(doc, e.code, e.first, e.second));
                } else {
                    status = vectorstatus(vector->pointer(doc, e.code, e.first, e.second));
                }
                if (status == Idecore->Ok && e.code == 1 && e.text != "") {
                    doc.nativecapture = 1;
                }
                diagnostic = "Draw status=" + string status;
            }
        } else if (request.operation == VectorControl) {
            e := request.event;
            if (e == nil || e.kind != Uibridge->Request || e.code < 1 || e.code > 32 ||
                ((e.code < 21 || e.code > 22) && (e.first != 0 || e.second != 0)) || e.text != "") {
                status = Idecore->Invalid;
            } else if (e.flags != doc.revision || len doc.points != 0) {
                status = Idecore->Conflict;
            } else if (e.code >= 24) {
                status = vectorstatus(vector->nodeoperation(doc,e.code-23));
            } else if (e.code >= 20) {
                if (e.code == 23) {
                    vector->viewport(doc,0,500,300);
                } else if (e.code == 21 || e.code == 22) {
                    if (doc.tool == vector->Zoom) {
                        vector->viewport(doc,43-2*e.code,e.first,e.second);
                    }
                } else {
                    vector->finish(doc);
                    if (doc.tool == vector->Zoom) {
                        doc.tool = doc.previous;
                    } else {
                        doc.previous = doc.tool;
                        doc.tool = vector->Zoom;
                    }
                }
            } else if (e.code == 18 || e.code == 19) {
                vector->finish(doc);
                doc.tool = vector->Select + e.code - 18;
            } else if (e.code == 17) {
                vector->finish(doc);
            } else if (e.code == 5 || e.code == 6) {
                vector->finish(doc);
                if (!vector->history(doc, e.code == 6)) {
                    status = Idecore->NotFound;
                }
            } else {
                keys := array[] of {0, 66, 82, 69, 76, 0, 0, 189, 187, 49, 50, 51, 52, 53, 54, 70, 80};
                vectorstyle(vector, doc, keys[e.code]);
            }
        } else if (request.operation == ExportSelection) {
            transfer = vector->copy(doc);
            status = clipstatus(transfer);
            if (status != Idecore->Ok) {
                transfer = "";
            }
        } else if (request.operation == CutSelection || request.operation == PasteSelection) {
            e := request.event;
            selected := -1;
            if (doc.edit != nil && doc.edit.selected >= 0 && doc.edit.selected < len doc.shapes) {
                selected = doc.edit.selected;
            }
            expectedfirst := 0;
            expectedlast := 0;
            if (selected >= 0) {
                expectedfirst = selected;
                expectedlast = selected+1;
            }
            if (e == nil || e.kind != Uibridge->Request || e.code != 0 || e.text != "" ||
                (request.operation == CutSelection && request.text != "")) {
                status = Idecore->Invalid;
            } else if (e.flags != doc.revision || e.first != expectedfirst || e.second != expectedlast ||
                       len doc.points || (doc.edit != nil && doc.edit.mode)) {
                status = Idecore->Conflict;
            } else if (request.operation == PasteSelection) {
                status = clipstatus(request.text);
                if (status == Idecore->Ok) {
                    status = vectorstatus(vector->paste(doc,request.text));
                }
            } else {
                tool := doc.tool;
                doc.tool = vector->Select;
                status = vectorstatus(vector->remove(doc));
                doc.tool = tool;
            }
        } else if (request.operation == CancelPointer) {
            vector->cancel(doc);
        } else if (request.operation == Relocate) {
            path = request.text;
        } else if (request.operation == Open) {
            if (doc.revision != doc.saved || len doc.points != 0 || doc.revision == 2147483647) {
                status = Idecore->Conflict;
            } else {
                (readstatus, text) := files->read(sys, request.text, Idevector->MaxSVG);
                status = vectorfilestatus(readstatus);
                if (readstatus == files->Ok) {
                    (parsed, loaded) := vector->parse(text);
                    status = vectorstatus(parsed);
                    if (parsed == vector->Ok) {
                        loaded.revision = doc.revision + 1;
                        loaded.saved = loaded.revision;
                        doc = loaded;
                        path = request.text;
                    }
                }
            }
            diagnostic = "SVG Open status=" + string status;
        } else if (request.operation == Save && inkfailure) {
            status = Idecore->Conflict;
            diagnostic = "Native ink handoff failed; retained preview is not a saved document";
        } else if (request.operation == Save) {
            destination := request.text;
            if (destination == "") {
                destination = path;
            }
            if (len doc.points != 0 || destination == "") {
                status = Idecore->Conflict;
            } else {
                status = vectorfilestatus(files->write(sys, destination, vector->svg(doc)));
                if (status == Idecore->Ok) {
                    path = destination;
                    doc.saved = doc.revision;
                }
            }
            diagnostic = "SVG Save status=" + string status;
        } else if (request.operation == Input && request.event != nil) {
            e := request.event;
            if (e.kind == Uibridge->Focus && !e.flags) {
                control = 0;
                vector->cancel(doc);
            }
            if (e.kind == Uibridge->Key) {
                if (e.code == 17) {
                    control = e.flags;
                    doc.control = control;
                }
                if (e.flags == 1) {
                    if (e.code == 27) {
                        vector->cancel(doc);
                    } else if (e.code == 8 || e.code == 46) {
                        status = vectorstatus(vector->remove(doc));
                    } else if (control && (e.code == 90 || e.code == 89)) {
                        vector->history(doc, e.code == 89);
                    } else if (!control) {
                        vectorstyle(vector, doc, e.code);
                    }
                }
            }
            if (e.kind == Uibridge->Text && !control) {
                # SDL ordinary letters/digits arrive as asynchronous committed
                # text, possibly batched. They select tools here, never insert text.
                for (i := 0; i < len e.text; i++) {
                    key := e.text[i];
                    if (key >= 'a' && key <= 'z') {
                        key -= 'a' - 'A';
                    }
                    if (key == '+' || key == '=') {
                        key = 187;
                    } else if (key == '-') {
                        key = 189;
                    }
                    vectorstyle(vector, doc, key);
                }
            }
        } else if (request.operation == Build) {
            status = Idecore->Invalid;
            diagnostic = "Save this drawing as SVG with Ctrl+S.";
        } else if (request.operation != Snapshot && request.operation != Diagnostic) {
            status = Idecore->Invalid;
        }
        if (jobs != nil && scheduled != doc.revision && !stop) {
            scheduled = doc.revision;
            pending := 0;
            for (index := 0; index < len doc.shapes; index++) {
                pending |= doc.shapes[index].author != 0;
            }
            if (pending) {
                snapshot := inkworker->copy(vector, doc);
                job := ref Ideinkworker->Job(doc.revision, snapshot, 0, doc.revision);
                jobs <-= job;
                busy = 1;
            }
        }
        body := labels->state(doc.tool, doc.width, doc.fill);
        if (doc.tool == vector->Zoom || doc.zoom != 100) {
            body += " | View:" + string doc.zoom + "%";
        }
        if (len doc.chain != 0) {
            body += " | Finish figure: checkmark";
        }
        revision := doc.revision;
        if (len doc.points != 0) {
            revision++;
        }
        parts: array of string;
        if (request.operation == Snapshot && request.text == "paired") {
            parts = vector->pairedparts(doc);
        } else {
            parts = vector->wireparts(doc);
        }
        drawing := "";
        if (notices == nil || identity <= 0) {
            drawing = vector->wire(doc);
        }
        if (inkack != 0 && (notices == nil || identity <= 0)) {
            if (native == nil) {
                native = load Unibus Unibus->PATH;
            }
            if (native != nil) {
                # Bind retirement to this actual response, after Undo/style/new
                # gesture changes. A worker's earlier intermediate wire may never
                # be shown, so it must not be used as the publication fence.
                native->inkdone(inkack, drawing);
            }
        }
        if (doc.edit != nil && doc.edit.selected >= 0 && doc.edit.selected < len doc.shapes) {
            rangefirst = doc.edit.selected;
            rangelast = rangefirst+1;
        }
        request.reply <-= Reply(request.id, status, Vector, path, body, revision,
            doc.saved, 0, -1, -1, rangefirst, rangelast, transfer, 0, diagnostic, drawing, parts, inkack, "", nil, nil);
        if (stop) {
            if (jobs != nil) {
                jobs <-= nil;
                notifications <-= 0;
            }
            return;
        }
    }
}


# Apply one copied authoring key to a borrowed pane-owned document. Tool/style
# changes require an idle gesture and do not alter source, history or saved state.
# Used by explicit Key and asynchronous/batched SDL Text input; no UI/I/O occurs.
vectorstyle(vector: Idevector, doc: ref Idevector->Document, key: int)
{
    if (len doc.points != 0) {
        return;
    }
    if (key == 66 || key == 80 || key == 82 || key == 69 || key == 76 || (key >= 49 && key <= 54)) {
        vector->finish(doc);
    }
    if (key == 86 || key == 78) {
        vector->finish(doc);
        doc.tool = vector->Select;
        if (key == 78) {
            doc.tool = vector->Nodes;
        }
    } else if (key == 66) {
        doc.tool = vector->Brush;
    } else if (key == 80) {
        doc.tool = vector->Pen;
    } else if (key == 82) {
        doc.tool = vector->Rectangle;
    } else if (key == 69) {
        doc.tool = vector->Ellipse;
    } else if (key == 76) {
        doc.tool = vector->Line;
    } else if (key == 70) {
        doc.fill = !doc.fill;
    } else if (key >= 49 && key <= 54) {
        palette := array[] of {16r245ac4, 16re04444, 16r229955, 16rf0b323, 16r222222, 16r9933bb};
        doc.color = palette[key - 49];
    } else if ((key == 187 || key == 107) && doc.width < 32) {
        doc.width++;
    } else if ((key == 189 || key == 109) && doc.width > 1) {
        doc.width--;
    }
}


# Translate the pure model's local status namespace into the shared pane contract.
# No model constants are leaked as unrelated Idecore status values.
vectorstatus(status: int): int
{
    if (status == Idevector->Ok) {
        return Idecore->Ok;
    }
    if (status == Idevector->Limit) {
        return Idecore->TooLarge;
    }
    if (status == Idevector->Conflict) {
        return Idecore->Conflict;
    }
    return Idecore->Invalid;
}


# Map checked file outcomes to the pane's existing public status namespace.
# Native I/O has no separate Idecore code: its failure maps to Invalid.
vectorfilestatus(status: int): int
{
    if (status == Idefileops->Ok) {
        return Idecore->Ok;
    }
    if (status == Idefileops->TooLarge) {
        return Idecore->TooLarge;
    }
    return Idecore->Invalid;
}

include "idedeskpane-ink.b";
include "idedeskpane-diagnostic.b";
