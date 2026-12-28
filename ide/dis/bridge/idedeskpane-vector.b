# Copyright (c) 2026 bhgv
# EN: Own one vector editor and its published scene.
# RU: Владеть одним редактором графики и его опубликованной сценой.

# EN: Own one vector document and history. File requests can block this owner.
# RU: Владеть документом и историей в одном потоке. Файловые операции могут его блокировать.
servevector(requests: chan of Request, vector: Idevector, doc: ref Idevector->Document,
            sys: Sys, files: Idefileops, path: string, mode: int, notices: chan of int, identity, initialframe, initialage: int)
{
    labels := load Idevectorlabels Idevectorlabels->PATH;
    if (labels == nil) {
        raise "fail: vector tool labels";
    }
    control := 0;
    cursor := ref SceneCursor(nil, 1, 0, "", nil, nil, 0, 0, nil, nil, mode, nil, nil, Idevector->MaxSceneFrames, 0, 0);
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
    quiet := chan of int;
    for (;;) {
        ticks := cursor.tick;
        if (ticks == nil) {
            ticks = quiet;
        }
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
                    diagnostic = "Ink refinement reached its geometry limit";
                }
                notifications <-= 1;
            }
            continue;
        <-ticks =>
            advanceexposure(cursor, vector, doc);
            if (notifications != nil) {
                notifications <-= 1;
            }
            continue;
        request = <-requests => ;
        }
        if (request.reply == nil) {
            continue;
        }
        if (request.operation == VectorControl && request.event != nil && request.event.code == ReadPlacedClip) {
            request.reply <-= readplacedclip(request, cursor, vector, doc, mode, codec, sys);
            continue;
        }
        if (request.operation == Save || request.operation == FetchSource || request.operation == SyncSource ||
            request.operation == Shutdown || request.operation == Open ||
            request.operation == ExportSelection || request.operation == CutSelection || request.operation == PasteSelection ||
            (request.operation == VectorControl && request.event != nil &&
             (request.event.code == 5 || request.event.code == 6 || request.event.code >= FillOpacityDown)) ||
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
            if (pendingbrush(doc)) {
                status = Idecore->TooLarge;
            } else {
                transfer = vector->svg(doc);
            }
        } else if (request.operation == AcceptBoundSource && (mode == 1 || mode == 2 || mode == 4)) {
            status = Idecore->Conflict;
            if (request.event != nil && request.event.flags == doc.revision && !len doc.points) {
                doc.saved = doc.revision;
                status = Idecore->Ok;
            }
        } else if (mode && (request.operation == Open || request.operation == Save ||
            (request.operation == SyncSource && (mode != 3 || request.event == nil || request.event.code != 2)))) {
            status = Idecore->Conflict;
        } else if (request.operation == VectorControl && request.event != nil &&
            (request.event.code >= ReadLibraryClip && request.event.code <= ApplyStaticArtwork ||
                request.event.code >= PlaceLibraryAsset && request.event.code <= ApplyLibraryUpdate)) {
            (status, transfer) = librarycontrol(cursor, vector, doc, request, sys);
        } else if (request.operation == SyncSource) {
            # EN/RU: Validate a frozen drawing or refreshed preview / Проверить снимок рисунка или просмотра.
            e := request.event;
            status = Idecore->Conflict;
            if (e != nil && e.code == 1 + (mode == 3) && e.flags == doc.revision && doc.revision < Sys->Maxint) {
                (parsed, incoming) := vector->parse(request.text);
                status = vectorstatus(parsed);
                if (parsed == vector->Ok) {
                    incoming.revision = doc.revision + 1;
                    incoming.saved = doc.saved;
                    if (mode == 3) {
                        if (incoming.scene == "") {
                            status = Idecore->Invalid;
                        }
                        incoming.saved = incoming.revision;
                    }
                    if (status == Idecore->Ok) {
                        doc = incoming;
                    }
                }
            }
        } else if (request.operation == VectorControl && request.event != nil &&
            mode <= 1 && request.event.code >= ReadObjectScript && request.event.code <= MakeObjectClip) {
            (status, transfer) = objectscriptcontrol(cursor, vector, doc, request.event, sys);
        } else if (request.operation == VectorControl && request.event != nil && request.event.code == RevealBoundSource) {
            (status, rangefirst) = revealboundsource(cursor, vector, doc, request.event);
        } else if (request.operation == VectorControl && request.event != nil &&
            (request.event.code == CreateTimeline || request.event.code == SceneLayerMask ||
             (request.event.code >= SceneKeyMotion && request.event.code <= SceneKeyShape) ||
             (request.event.code >= ReadFrameLabel && request.event.code <= ApplyFrameSource) ||
             (request.event.code >= ScenePrevious && request.event.code <= ScenePlay) ||
             (request.event.code >= SceneOnion && request.event.code <= ReadScenePlan))) {
            (status, transfer, rangefirst) = scenerequest(cursor, vector, doc, request.event, sys);
        } else if (request.operation == VectorControl && request.event != nil &&
            (request.event.code == ReadAppearance || request.event.code == ApplyAppearance ||
             (request.event.code >= ReadBounds && request.event.code <= ApplyIntersection))) {
            (status, transfer) = vectorappearancecontrol(vector, doc, request.event);
        } else if (request.operation == VectorControl && request.event != nil &&
            request.event.code == DeleteVectorSelection && request.event.kind == Uibridge->Request &&
            request.event.flags == doc.revision) {
            status = vectorstatus(vector->remove(doc));
        } else if (request.operation == VectorControl && request.event != nil &&
            (request.event.code == 5 || request.event.code == 6) &&
            request.event.flags == doc.revision && request.event.kind == Uibridge->Request) {
            vector->finish(doc);
            vectorhistory(cursor, vector, doc, request.event.code == 6);
        } else if (doc.project != "" && sceneartrequest(cursor, request)) {
            if (request.operation == DrawStroke) {
                (status, transfer) = sceneartstroke(cursor, vector, doc, request, codec, sys);
            } else {
                status = sceneartstyle(vector, doc, request.event);
            }
        } else if (doc.project != "" && vectorselectionrequest(request)) {
            if (request.operation == DrawStroke) {
                status = portablestroke(vector, doc, request, 0);
            } else if (request.event.flags == doc.revision) {
                doc.tool = vector->Select;
            } else {
                status = Idecore->Conflict;
            }
        } else if (doc.project != "" && (request.operation == DrawStroke || request.operation == Draw ||
            request.operation == VectorControl || request.operation == PasteSelection || request.operation == CutSelection)) {
            status = Idecore->Conflict;
        } else if (request.operation == DrawStroke) {
            status = Idecore->Conflict;
            if (!inkfailure) {
                if (request.event != nil && request.event.first == StrokeSavedOutline && request.event.second > 0) {
                    (status, transfer) = flatbrushscript(cursor, vector, doc, sys, request);
                } else {
                    status = portablestroke(vector, doc, request, jobs != nil);
                }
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
            if (e != nil && e.code >= DrawFillColor && e.code <= TransformDuplicate) {
                status = vectorauthorpaint(vector, doc, e);
            } else if (e == nil || e.kind != Uibridge->Request || e.code < 1 || e.code > LastSwatch ||
                ((e.code < 21 || e.code > 22) && (e.first != 0 || e.second != 0)) || e.text != "") {
                status = Idecore->Invalid;
            } else if (e.flags != doc.revision || len doc.points != 0) {
                status = Idecore->Conflict;
            } else if (e.code >= FillSwatch) {
                swatch := e.code - FillSwatch;
                status = vectorstatus(vector->paintcolor(doc, swatch / 6, vectorcolor(swatch % 6)));
            } else if (e.code >= FillOpacityDown) {
                delta := -10;
                if (e.code == FillOpacityUp || e.code == StrokeOpacityUp) {
                    delta = 10;
                }
                status = vectorstatus(vector->opacity(doc, e.code >= StrokeOpacityDown, delta));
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
        } else if (request.operation == Save && pendingbrush(doc)) {
            status = Idecore->TooLarge;
            diagnostic = "Brush contour exceeds the geometry limit. Undo the preview before saving.";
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
                        vectorhistory(cursor, vector, doc, e.code == 89);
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
        if (request.operation == Snapshot && request.text == "paired-as3" && !cursor.mixed && cursor.document == doc) {
            initialframe = cursor.frame;
            initialage = cursor.frame-1 + cursor.clock;
        }
        paired := request.operation == Snapshot && sceneviewmode(cursor, request.text);
        updatescene(cursor, vector, doc, initialframe, initialage);
        initialframe = 1;
        initialage = 0;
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
        colors := "";
        if (paired) {
            parts = sceneviewparts(cursor, vector, doc, codec);
            colors = vectorpaint(codec, doc.shapes);
            colors = vectorpresentation(cursor, vector, doc, codec, colors);
        } else if (notices == nil || identity <= 0 || request.operation != VectorControl ||
            request.event == nil ||
            (request.event.code != ReadObjectScript && request.event.code != ApplyObjectScript &&
             request.event.code != ApplyFrameSource && request.event.code != ReadScenePlan)) {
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
        if (doc.scene == "" && doc.edit != nil && doc.edit.selected >= 0 && doc.edit.selected < len doc.shapes) {
            rangefirst = doc.edit.selected;
            rangelast = rangefirst+1;
        }
        request.reply <-= Reply(request.id, status, Vector, path, body, revision,
            doc.saved, 0, -1, -1, rangefirst, rangelast, transfer, 0, diagnostic, drawing, parts, inkack, colors, nil, nil, nil, nil, "");
        if (paired) {
            startscenetimer(cursor, sys);
        }
        if (stop) {
            stopscene(cursor);
            if (jobs != nil) {
                jobs <-= nil;
                notifications <-= 0;
            }
            return;
        }
    }
}
# EN: Translate a model status into the pane contract.
# RU: Перевести код модели в код ответа окна.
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


# EN: Map file status to a pane reply. Native I/O failures use Invalid.
# RU: Перевести код файла в ответ окна. Ошибки ввода-вывода дают Invalid.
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
