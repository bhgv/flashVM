# Copyright (c) 2026 bhgv
# EN: Own one text editor, build log or Help window.
# RU: Владеть одним окном редактора, журнала сборки или справки.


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
    annotationserial := 0; # This pane's latest diagnostic navigation.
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
        artifact, symbols: array of byte;
        launchsource := "";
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
                    builds <-= Idebuildpanel->Request(1, panel->Shutdown, 0, 0, 0, 0, "", nil, answers);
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
                if (kind == Editor && (request.text == "paired" || request.text == "paired-as3")) {
                    localeditor = 1;
                }
                status = core->Ok;
            } else if (kind == Editor && request.operation == FetchSource) {
                transfer = current.text;
                status = core->Ok;
            } else if (kind == Editor && request.operation == AcceptBoundSource) {
                status = core->Conflict;
                if (request.event != nil && request.event.flags == current.revision && path == "") {
                    current = call(document, core->MarkSaved, current.revision, "");
                    status = current.status;
                }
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
                        policy->observe(state, current);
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
                } else if (request.operation == CheckRevision) {
                    status = core->Conflict;
                    saveerror = "Editor revision changed. Edits kept.";
                    if (request.event != nil && request.event.flags == current.revision && path != "") {
                        (readstatus, disk) := files->read(sys, path, files->MaxBytes);
                        saveerror = "Cannot verify the workspace file. Edits kept.";
                        if (readstatus == files->Ok) {
                            saveerror = "File changed on disk. Edits kept.";
                            if (disk == savedsource) {
                                status = core->Ok;
                                transfer = current.text;
                                launchsource = disk;
                            }
                        }
                    }
                } else if (request.operation == Save) {
                    destination := request.text;
                    if (destination == "") {
                        destination = path;
                    }
                    if (files->write(sys, destination, current.text) == files->Ok) {
                        path = destination;
                        current = call(document, core->MarkSaved, current.revision, "");
                        status = current.status;
                        if (status == core->Ok) {
                            savedsource = current.text;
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
                        if (annotation != nil) {
                            annotationserial++;
                            annotation.serial = annotationserial;
                            if (annotation.line > 0) {
                                firstline := annotation.line - 2;
                                if (firstline < 1) {
                                    firstline = 1;
                                }
                                visible.first = policy->locate(current.text, firstline, 1);
                            }
                        }
                    }
                } else if (request.operation == Build || request.operation == Diagnostic) {
                    label := path;
                    if (label == "" && request.event != nil && request.event.text != "") {
                        label = "/" + request.event.text;
                    }
                    selected: Idecore->Reply;
                    (status, diagnostic, failure, artifact, symbols, selected) =
                        compilepane(panel, builds, current.revision, label, request.operation, request.text, request.includes);
                    if (status != core->Ok && failure != nil) {
                        hint := limboincludehint(label, current.text);
                        if (hint != "") {
                            diagnostic = hint + "\n" + diagnostic;
                            failure.note = hint;
                        }
                    }
                    if (artifact != nil) {
                        launchsource = selected.text;
                    }
                    if (status == core->Ok && request.operation == Diagnostic) {
                        current = selected;
                        policy->select(state, current, current.offset, current.selection_end);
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
        mark := annotation;
        if (!localeditor) {
            mark = projectdiagnostic(mark, first, len body);
        }
        response := Reply(request.id, status, kind, path, body, current.revision,
                          current.saved, first, caret, anchor, rangefirst, rangelast, transfer, line, diagnostic,
                          "", nil, 0, colors, failure, mark, artifact, symbols, launchsource);
        if (request.operation == CheckRevision && status != core->Ok) {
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
