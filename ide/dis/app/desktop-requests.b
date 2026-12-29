# Copyright (c) 2026 bhgv
# EN: Handle input captures, host requests and mirrored desktop controls.
# RU: Обрабатывать захват ввода, запросы хоста и зеркальное управление рабочим столом.


# EN: Validate event flags and finish any desktop capture displaced by the event. Apply a completed stroke when present.
# Return one if the event was consumed. Pane and layout exchanges may block. Invalid input flags raise.
# RU: Проверить флаги event и завершить прерванный захват desktop. Применить stroke при готовом штрихе.
# Вернуть единицу при обработке события. Обмен с окнами может ждать. Неверные флаги вызывают исключение.
handlecapture(desktop: ref DesktopState, event: ref Uibridge->Message, stroke: ref PairedInk): int
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    windows := desktop.windows;

    if (desktop.paired && event.kind == codec->Request && event.code == desk->InkStroke) {
        if (stroke != nil && documentink(stroke.mode)) {
            persistlocalink(desktop, stroke);
            return 1;
        }
        if (stroke != nil && desktop.drawing == 0 && windows[stroke.slot-1] != nil &&
            desktop.shown[stroke.slot-1].kind == panes->Vector &&
            desktop.shown[stroke.slot-1].revision == stroke.revision) {
            desktop.request.operation = desk->TextHit;
            if (stroke.mode == panes->StrokeSelect || stroke.mode == panes->StrokeWhole ||
                stroke.mode == panes->StrokePivot) {
                # EN/RU: AS has already raised the clicked canvas / AS уже поднял холст под указателем.
                desktop.request.operation = desk->RaisedBodyHit;
            }
            desktop.request.ticket = event.flags;
            desktop.request.window = stroke.slot;
            desktop.request.x = stroke.x;
            desktop.request.y = stroke.y;
            admitted := deskcall(desktop.layout, desktop.request);
            if (admitted.status == desk->Ok) {
                result := panecall(windows[stroke.slot-1], panes->DrawStroke, string stroke.points,
                    ref Uibridge->Message(codec->Request, 1, 0, stroke.revision,
                        stroke.mode, 0, ""));
                if (result.status == Idecore->Ok) {
                    if (desktop.pointing != 0) {
                        panecall(windows[desktop.pointing-1], panes->CancelPointer, "", nil);
                        desktop.pointing = 0;
                    }
                    if (desktop.active != stroke.slot) {
                        panefocuslost(windows[desktop.active-1], panes, codec);
                    }
                    desktop.active = stroke.slot;
                    desktop.request.operation = desk->Activate;
                    desktop.view = deskcall(desktop.layout, desktop.request);
                }
            }
        }
        return 1;
    }
    if ((event.kind == codec->Key && (event.flags < 0 || event.flags > 1 || event.code < 1 || event.code > 255)) ||
        (event.kind == codec->Focus && (event.flags < 0 || event.flags > 1))) {
        raise "fail: desktop input flags";
    }
    if (event.kind == codec->Request && event.code == desk->AnimationClock) {
        # Only presentation time advances; preserve document/gesture owners.
        return 1;
    }
    if (desktop.paired && event.kind == codec->Request && event.code == desk->PaletteView &&
        event.flags == 0 && event.first == 0 && event.second == 0 && event.text == "") {
        # EN/RU: Reissue the complete view after a rejected palette / повторить полный снимок.
        desktop.refresh = 0;
        return 1;
    }
    if (desktop.pointing != 0 && !(event.kind == codec->Request && event.code == desk->PointerEvent &&
                          len array of byte event.text == 32)) {
        panecall(windows[desktop.pointing - 1], panes->CancelPointer, "", nil);
        desktop.pointing = 0;
    }
    if (desktop.drawing != 0 && !(event.kind == codec->Request && event.code == desk->PointerEvent)) {
        if (event.kind == codec->Key && event.code == 27 && event.flags) {
            panecall(windows[desktop.drawing - 1], panes->CancelPointer, "", nil);
        } else {
            panecall(windows[desktop.drawing - 1], panes->Draw, "",
                ref Uibridge->Message(codec->Request, 0, 3, desktop.shown[desktop.drawing - 1].revision,
                    desktop.drawx, desktop.drawy, ""));
        }
        desktop.drawing = 0;
    }
    return 0;
}


# EN: Commit an explicit AS draft against its live pane generation and revision.
# It may be docked. An explicit refusal keeps the local stroke available.
# RU: Принять черновик AS по поколению панели и ревизии, в том числе в свёрнутом окне.
# Явный отказ сохраняет локальный мазок.
persistlocalink(desktop: ref DesktopState, stroke: ref PairedInk)
{
    panes := desktop.panes;
    codec := desktop.codec;
    slot := stroke.slot - 1;
    status := Idecore->Conflict;
    if (desktop.drawing == 0 && desktop.windows[slot] != nil &&
        desktop.textids[slot] == stroke.x && desktop.shown[slot].kind == panes->Vector &&
        desktop.shown[slot].revision == stroke.revision) {
        result := panecall(desktop.windows[slot], panes->DrawStroke, string stroke.points,
            ref Uibridge->Message(codec->Request, 1, 0, stroke.revision, stroke.mode, stroke.y, ""));
        status = result.status;
        if (status == Idecore->Ok && stroke.y > 0) {
            bindbrushscript(desktop, stroke.slot, stroke.y, result.transfer);
        }
    }
    if (status != Idecore->Ok) {
        send(codec, desktop.output, desktop.desk->InputAck, desktop.view.ticket, stroke.slot, 1, "");
    }
}


# EN: Handle host and chrome requests from event using desktop state. Update command for actions that follow.
# Return one when the request was consumed. File and channel operations can block the desktop owner.
# RU: Обработать запросы хоста и рамок окон из event в состоянии desktop. Заполнить command для последующих действий.
# Вернуть единицу при обработанном запросе. Файловые операции и каналы могут ждать.
handledesktoprequest(desktop: ref DesktopState, event: ref Uibridge->Message, command: ref DesktopCommand): int
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    windows := desktop.windows;
    layout := desktop.layout;

    if (desktop.paired && event.kind == codec->Request && event.code == desk->WorkspaceEdit && event.flags > 0) {
        (problem, oldpath, newpath) := chooseredit(desktop.sys, event.first, event.second, event.text);
        if (oldpath != "") {
            for (index := 0; index < len windows; index++) {
                if (windows[index] != nil &&
                    (desktop.shown[index].kind == panes->Editor || desktop.shown[index].kind == panes->Vector)) {
                    (moved, destination) := chooserretarget(desktop.shown[index].path, oldpath, newpath);
                    if (moved) {
                        panecall(windows[index], panes->Relocate, destination, nil);
                    }
                }
            }
            for (index = 0; index < len desktop.recentpaths; index++) {
                (unused, destination) := chooserretarget(desktop.recentpaths[index], oldpath, newpath);
                desktop.recentpaths[index] = destination;
            }
        }
        send(codec, desktop.output, desk->WorkspaceEdit, event.flags, problem != "", 0, problem);
        return 1;
    }
    if (event.kind == codec->Request && event.code == desktop.host->Quit) {
        if (event.flags == 1) {
            desktop.finished = 1;
            return 1;
        }
        # An editor upload may have completed before its presentation notice.
        dirty := desktop.paired && event.id == desk->UnflushedClose;
        for (index := 0; index < len windows && !dirty; index++) {
            if (windows[index] != nil &&
                (desktop.shown[index].kind == panes->Editor || desktop.shown[index].kind == panes->Vector)) {
                current := panecall(windows[index], panes->Snapshot, desktop.snapshotmode, nil);
                dirty = current.revision != current.saved;
            }
        }
        if (!dirty) {
            desktop.finished = 1;
            return 1;
        }
        desktop.closing = 0;
        desktop.request.operation = desk->Tool;
        desktop.request.window = desk->Quit;
        desktop.view = deskcall(layout, desktop.request);
        return 1;
    }
    if (event.kind == codec->Request && event.code == desk->ResizeEvent && event.flags == desktop.view.ticket) {
        desktop.request.operation = desk->Resize;
        desktop.request.x = event.first;
        desktop.request.y = event.second;
        desktop.view = deskcall(layout, desktop.request);
        if (desktop.view.status == desk->Ok) {
            desktop.width = event.first;
            desktop.height = event.second;
        }
        return 1;
    }
    if (event.kind == codec->Key && event.code == 17) {
        desktop.control = event.flags;
        if (!desktop.control) {
            desktop.request.operation = desk->Cancel;
            desktop.view = deskcall(layout, desktop.request);
        }
    }
    if (event.kind == codec->Key && event.code == 16) {
        desktop.shift = event.flags;
    }
    if (event.kind == codec->Focus && !event.flags) {
        desktop.control = 0;
        desktop.shift = 0;
        desktop.request.operation = desk->Cancel;
        desktop.view = deskcall(layout, desktop.request);
    }
    if (desktop.paired && event.kind == codec->Request && event.code == desk->WindowPlaces) {
        if (event.first != 0 || event.second != 0 || event.flags != 0 || event.text != "") {
            (ack, mirrored, stretched) := windowplaces(codec, layout, desktop.view, event, desktop.modal != 0 ||
                desktop.closing != 0, desktop.dropack);
            desktop.dropack = ack;
            desktop.view = mirrored;
            desktop.dropbase = event.flags * !stretched;
        } else {
            # EN/RU: A full view request can recover a lost scene / полный запрос может восстанавливать потерянный снимок.
            desktop.vectorpublished = nil;
        }
        desktop.refresh = 0;
        if (desktop.view.focus != desktop.active) {
            panefocuslost(windows[desktop.active-1], panes, codec);
            desktop.active = desktop.view.focus;
            desktop.control = 0;
            desktop.shift = 0;
        }
        return 1;
    }
    if (desktop.paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
        event.first == desk->ChromeLanguage) {
        if (event.flags == desktop.view.ticket && !desktop.modal && !desktop.closing &&
            event.second >= 0 && event.second <= 1 && event.text == "" && event.second != desktop.lessonlanguage) {
            saved := desktop.files->write(desktop.sys, desk->LanguageStore, string event.second);
            if (saved == desktop.files->Ok) {
                desktop.lessonlanguage = event.second;
            }
        }
        send(codec, desktop.output, desk->ChromeLabels, event.flags, 0, desktop.lessonlanguage, desktop.recentlabels);
        return 1;
    }
    if (desktop.paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
        event.first == desk->ChromeOpen && !desktop.modal && !desktop.closing && len event.text <= 256) {
        command.openedworkspace = event.text;
    }
    if (desktop.paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
        event.first == desk->ChromeRecent && !desktop.modal && !desktop.closing &&
        event.second >= 1 && event.second <= len desktop.recentpaths) {
        command.openedworkspace = desktop.recentpaths[event.second - 1];
    }
    stablefile := 0;
    stabledebug := 0;
    namedsymbols := event.first == desk->ChromeTool && event.second == Idetools->DebugSymbols &&
        len event.text > 0 && len event.text <= 513;
    namedtask := event.first == desk->ChromeTool && event.second == Idetools->DebugTaskSelect &&
        event.text != "" && len event.text <= 20;
    namedframe := event.first == desk->ChromeTool && event.second == Idetools->DebugFrameSelect &&
        desktop.debugattached && event.text != "" && len event.text <= 56;
    watchpage := event.first == desk->ChromeTool && event.second == Idetools->DebugWatchPage &&
        desktop.debugattached && event.text != "" && len event.text <= 840;
    watchedit := event.first == desk->ChromeTool && event.second == Idetools->DebugWatchEdit &&
        desktop.debugattached && event.text != "" && len event.text <= 960;
    if (desktop.paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
        event.first == desk->ChromeTool) {
        if (event.second == Idetools->DebugContinue && desktop.debugattached &&
            len event.text > 5 && len event.text <= 64 && event.text[:5] == "stop ") {
            # EN/RU: The debugger checks the retained stop; layout changes do not replace it.
            # Отладчик проверяет удерживаемую остановку независимо от изменений раскладки.
            command.debugpoint = event.text;
        } else if (event.second == desk->SaveFile || event.second == Idetools->SaveAs ||
            event.second == desk->CloseEditor) {
            stablefile = shelffiletarget(codec, event.text, windows, desktop.textids);
        } else if ((event.second == Idetools->RunBuffer || event.second == Idetools->DebugBuffer) &&
            desktop.snapshotmode == "paired-as3" && event.text != "" && !desktop.modal && !desktop.closing) {
            # EN/RU: Revisions are read from this owner at build time / Ревизии читаются у этого владельца при сборке.
            target := shelffiletarget(codec, event.text, windows, desktop.textids);
            if (target != 0 && desktop.shown[target-1].kind == panes->Editor) {
                command.buildtarget = target;
            } else {
                previewnotice(desktop, "The requested source editor was closed.", "Запрошенный редактор исходника закрыт.");
                desktop.pointercredit = 1;
                return 1;
            }
        } else if (event.second == Idetools->DebugBreak || event.second == Idetools->DebugClear) {
            if (desktop.debugattached && len event.text > 5 && event.text[:5] == "line ") {
                # EN: The source coordinate survives layout updates while a step is being acknowledged.
                # RU: Координата исходника сохраняется при смене раскладки во время подтверждения шага.
                command.debugpoint = debugtabpoint(event.text);
            } else if (len event.text > 3 && event.text[:3] == "pc " &&
                event.flags == desktop.view.ticket && len event.text <= 540) {
                command.debugpoint = event.text;
            } else if (((len event.text > 3 && event.text[:3] == "if ") ||
                (len event.text > 6 && event.text[:6] == "if-pc ")) &&
                event.second == Idetools->DebugBreak && event.flags == desktop.view.ticket &&
                len event.text <= 1056) {
                command.debugpoint = event.text;
            } else if ((len event.text == 24 || (event.second == Idetools->DebugBreak &&
                len event.text > 25 && len event.text <= 281 && event.text[24] == '\t')) &&
                len (array of byte event.text[:24]) == 24) {
                stabledebug = shelffiletarget(codec, event.text[:16], windows, desktop.textids);
                (validline, line) := codec->parseword(array of byte event.text, 16);
                if (stabledebug != 0 && validline && line > 0) {
                    source := panecall(windows[stabledebug - 1], panes->Snapshot, "", nil);
                    if (source.path != "") {
                        # EN: Resolve the captured editor key before attaching its AS3 draft.
                        # RU: Разрешить ключ редактора перед присоединением черновика AS3.
                        coordinate := string line + " " + source.path;
                        if (len event.text > 24) {
                            command.debugpoint = "if " + coordinate + event.text[24:];
                        } else {
                            command.debugpoint = "line " + coordinate;
                        }
                    }
                }
            }
        }
    }
    # EN: Watch pages are correlated to a retained stop, independently of window layout.
    # RU: Страницы Watch привязаны к удерживаемой остановке независимо от раскладки окон.
    if (desktop.paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
        (event.flags == desktop.view.ticket || stablefile != 0 || command.buildtarget != 0 || command.debugpoint != "" ||
            namedtask || namedframe || watchpage || watchedit) && (!desktop.modal || watchpage) && !desktop.closing) {
        if (event.first == desk->ChromeAppearance && event.text == "") {
            changeappearance(desktop, event.second);
            return 1;
        }
        if (event.first == desk->ChromeLibrary) {
            if (event.second == 20) {
                desktop.refresh = openplacedlibrary(desktop, event.text);
                desktop.pointercredit = !desktop.refresh;
                return 1;
            }
            openlibrary(desktop, event);
            desktop.refresh = 1;
            return 1;
        }
        if (event.first == desk->ChromeObject) {
            openobjectscript(desktop, event);
            return 1;
        }
        if (event.first == desk->ChromeScene && len event.text != 8) {
            palettecommand(desktop, event);
            return 1;
        }
        if (event.first == desk->ChromeScene && len event.text == 8) {
            (valid, slot) := codec->parseword(array of byte event.text, 0);
            if (valid && slot == desktop.active && slot >= 1 && slot <= len windows &&
                windows[slot - 1] != nil && desktop.shown[slot - 1].kind == panes->Vector) {
                if (event.second >= panes->ReadFrameSource && event.second <= panes->ClearFrameSource) {
                    framesourcecommand(desktop, slot, event.second, 2);
                } else if (event.second >= panes->FrameSourceAS1 && event.second < panes->FrameSourceAS1 + 4) {
                    framesourcecommand(desktop, slot, panes->ReadFrameSource + event.second - panes->FrameSourceAS1, 1);
                } else if (event.second >= panes->FrameSourceAS3 && event.second < panes->FrameSourceAS3 + 4) {
                    framesourcecommand(desktop, slot, panes->ReadFrameSource + event.second - panes->FrameSourceAS3, 3);
                } else if (event.second == panes->ReadImageImport) {
                    beginimagefield(desktop, slot);
                } else if (event.second == panes->DeleteVectorSelection ||
                    (event.second >= panes->SceneKeyMotion && event.second <= panes->SceneKeyShape)) {
                    revision := desktop.shown[slot - 1].revision;
                    panecall(windows[slot - 1], panes->VectorControl, "",
                        ref Uibridge->Message(codec->Request, 0, event.second, revision, 0, 0, ""));
                } else if ((event.second >= panes->ReadBounds && event.second <= panes->ReadIntersection) ||
                    (event.second >= panes->ReadFrameLabel && event.second <= panes->ReadFrameMinimum)) {
                    beginvectorfield(desktop, slot, event.second);
                } else if (librarydraftstate(desktop, slot) == nil) {
                    if (event.second == panes->ReadSceneDestination || event.second == panes->ExportSceneAS3) {
                        beginvectorfield(desktop, slot, event.second);
                    } else if (event.second == panes->PreviewScene || event.second == panes->PreviewSceneAS3) {
                        previewswfscene(desktop, slot, event.second == panes->PreviewSceneAS3);
                    }
                }
            }
            desktop.refresh = 1;
            return 1;
        }
        if (event.first == desk->ChromeWorkspace &&
            workspaceviewrequest(desktop, event)) {
            desktop.view = deskcall(layout, desktop.request);
            if (desktop.view.focus != desktop.active && desktop.view.focus > 0) {
                panefocuslost(windows[desktop.active - 1], panes, codec);
                desktop.active = desktop.view.focus;
            }
            desktop.refresh = 1;
            return 1;
        }
        if (event.first == desk->ChromeReorder && len event.text == 8) {
            (valid, destination) := codec->parseword(array of byte event.text, 0);
            if (valid && destination >= 1 && destination <= len windows &&
                event.second >= 1 && event.second <= len windows) {
                desktop.request.operation = desk->ReorderShelf;
                desktop.request.ticket = desktop.view.ticket;
                desktop.request.window = event.second;
                desktop.request.x = destination;
                desktop.view = deskcall(layout, desktop.request);
                desktop.refresh = 0;
                return 1;
            }
        }
        if (event.first == desk->ChromeViewport && len event.text == 8) {
            (valid, pan) := codec->parseword(array of byte event.text, 0);
            pan = signedoffset(pan);
            if (valid && pan >= -4096 && pan <= 4096 && event.second >= 0) {
                desktop.request.operation = desk->PlaceViewport;
                desktop.request.ticket = desktop.view.ticket;
                desktop.request.x = pan;
                desktop.request.y = event.second;
                desktop.view = deskcall(layout, desktop.request);
                desktop.viewportbase = event.flags;
                desktop.refresh = 0;
                return 1;
            }
        }
        if (event.first == desk->ChromeResize && len array of byte event.text == 32) {
            desktop.view = windowresize(codec, layout, desktop.view, event);
            if (desktop.view.focus != desktop.active) {
                panefocuslost(windows[desktop.active-1], panes, codec);
                desktop.active = desktop.view.focus;
                desktop.control = 0;
                desktop.shift = 0;
            }
            desktop.refresh = 0;
            return 1;
        }
        if (event.first == desk->ChromeFocus && event.text == "" &&
            event.second >= 1 && event.second <= len windows && windows[event.second - 1] != nil) {
            desktop.request.operation = desk->Activate;
            desktop.request.window = event.second;
            desktop.view = deskcall(layout, desktop.request);
            if (desktop.view.status == desk->Ok) {
                if (desktop.view.focus != desktop.active) {
                    panefocuslost(windows[desktop.active-1], panes, codec);
                }
                desktop.active = desktop.view.focus;
                desktop.control = 0;
                desktop.shift = 0;
                desktop.focusbase = event.flags;
                desktop.refresh = 0;
                return 1;
            }
        }
        if (selectsourcewindow(desktop, event)) {
            return 1;
        }
        filetool := event.second == desk->OpenFile || event.second == desk->SaveFile ||
            event.second == Idetools->SaveAs;
        shelftarget := int event.text;
        namedfile := filetool && shelftarget >= 1 && shelftarget <= len windows &&
            event.text == string shelftarget && windows[shelftarget - 1] != nil;
        helpdraft := event.second == Idetools->OpenHelpExample && event.text != "" && len event.text <= 48;
        if (event.first == desk->ChromeTool &&
            (helpdraft || event.text == "" || namedfile || namedtask || namedframe || namedsymbols || watchpage || watchedit ||
             command.buildtarget != 0 ||
             stablefile != 0 || command.debugpoint != "") &&
            ((event.second >= desk->OpenFile && event.second <= desk->MaxNorm) ||
             (event.second >= desk->CopySelection && event.second <= desk->DetachEditor) ||
             (event.second >= Idetools->Undo && event.second < Idetools->Recent + 4) ||
             (event.second >= Idetools->DebugFlash && event.second <= Idetools->BuildTerminal) ||
             (event.second >= Idetools->RunBuffer && event.second <= Idetools->DebugBuffer) ||
             helpdraft || event.second == Idetools->UseLimbo || event.second == Idetools->ApplyScriptTest ||
             event.second == Idetools->NewLimboApplication || event.second == Idetools->NewAS3Application ||
             event.second == Idetools->DebugRestart || event.second == Idetools->DebugStop ||
             event.second == Idetools->DebugWatch || event.second == Idetools->DebugTransport ||
             event.second == Idetools->DebugFinish || event.second == Idetools->DebugPauseAll ||
             event.second == Idetools->DebugContinueAll || event.second == Idetools->DebugDisOpIn ||
             event.second == Idetools->DebugDisOpOver || namedtask || namedframe || namedsymbols || watchpage || watchedit)) {
            command.action = event.second;
            if (namedtask || namedframe || namedsymbols || watchpage || watchedit) {
                command.debugpoint = event.text;
            }
            if (stablefile != 0) {
                command.filecommand = stablefile;
            } else if (namedfile) {
                command.filecommand = shelftarget;
            }
            if (command.action == desk->ShowAll || command.action == desk->MaxNorm ||
                command.action == desk->Help) {
                desktop.request.operation = desk->ChromeAction;
                desktop.request.window = command.action;
                desktop.request.ticket = desktop.view.ticket;
                desktop.view = deskcall(layout, desktop.request);
                if (desktop.view.focus != desktop.active) {
                    panefocuslost(windows[desktop.active-1], panes, codec);
                    desktop.active = desktop.view.focus;
                    desktop.control = 0;
                    desktop.shift = 0;
                }
                desktop.refresh = 0;
                return 1;
            }
        }
    }
    return 0;
}


# EN: Decode the viewport box, or require an empty payload for the other workspace tools.
# RU: Разобрать рамку просмотра или потребовать пустые данные для остальных команд стола.
workspaceviewrequest(desktop: ref DesktopState, event: ref Uibridge->Message): int
{
    codec := desktop.codec;
    desk := desktop.desk;
    request := desktop.request;
    action := event.second;
    if (action == desk->ZoomFrame && len event.text == 32) {
        words := array of byte event.text;
        (a, left) := codec->parseword(words, 0);
        (b, top) := codec->parseword(words, 8);
        (c, right) := codec->parseword(words, 16);
        (d, bottom) := codec->parseword(words, 24);
        if (!a || !b || !c || !d) {
            return 0;
        }
        request.x = left;
        request.y = top;
        request.caret = right;
        request.anchor = bottom;
    } else if (((action < desk->ResetScale || action > desk->RestoreAll) &&
        action != desk->ZoomOut && action != desk->ZoomIn) || event.text != "") {
        return 0;
    }
    request.operation = desk->WorkspaceView;
    request.window = action;
    request.ticket = event.flags;
    desktop.request = request;
    return 1;
}
