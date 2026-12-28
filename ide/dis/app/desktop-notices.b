# Copyright (c) 2026 bhgv
# EN: Receive desktop input and apply queued pane, debugger and script notices.
# RU: Принимать ввод рабочего стола и обрабатывать уведомления окон, отладчика и скриптов.


# EN: Compare borrowed left and right segment arrays. Return one for equal lengths and contents.
# RU: Сравнить массивы сегментов left и right. Вернуть единицу при совпадении размеров и содержимого.
sameparts(left, right: array of string): int
{
    if (len left != len right) {
        return 0;
    }
    for (index := 0; index < len left; index++) {
        if (left[index] != right[index]) {
            return 0;
        }
    }
    return 1;
}


# EN: Apply pending script, terminal and debugger updates to desktop. Preserve input captures and wait for owner replies.
# RU: Применить к desktop отложенные обновления скриптов, терминала и отладчика. Сохранить захват ввода и дождаться ответов.
applydesktopnotices(desktop: ref DesktopState)
{
    panes := desktop.panes;
    windows := desktop.windows;

    if (desktop.scriptfault != nil) {
        (slot, opened) := revealscript(desktop.sys, panes, desktop.files, windows, desktop.shown, desktop.notices,
            desktop.scriptfault);
        if (opened != "") {
            desktop.mdirevision = registersource(desktop.membership, desktop.mdirevision, slot, panes->Editor,
                desktop.families, desktop.draftnames, opened);
        }
        if (desktop.active != slot) {
            panefocuslost(windows[desktop.active - 1], panes, desktop.codec);
            desktop.active = slot;
            desktop.control = 0;
            desktop.shift = 0;
        }
        if (opened == "") {
            desktop.request.operation = desktop.desk->Select;
            desktop.request.window = desktop.active;
            desktop.view = deskcall(desktop.layout, desktop.request);
        }
        desktop.scriptfault = nil;
        desktop.refresh = 1;
    }
    if (desktop.terminaldirty && !desktop.pointing && !desktop.drawing) {
        desktop.terminaldirty = 0;
        desktop.refresh = 1;
    }
    if (desktop.debuganswer != nil && desktop.debuganswer.id == Idetools->DebugWatchPage &&
        !desktop.pointing && !desktop.drawing) {
        slot := desktop.debugpanes[WatchPanel];
        if (desktop.paired && slot != 0 && desktop.debuganswer.watch != nil) {
            desktop.watchout = desktop.debuganswer.watch;
            desktop.watchslotout = slot;
        }
        desktop.debuganswer = nil;
    }
    if (desktop.debuganswer != nil && !desktop.pointing && !desktop.drawing) {
        debugwindows(panes, windows, desktop.debugpanes, desktop.debuganswer, desktop.paired);
        taskchanged := desktop.debugtaskid != desktop.debuganswer.taskid;
        if (desktop.paired && (taskchanged || desktop.debugtasks != desktop.debuganswer.tasks ||
            desktop.debugtaskflags != desktop.debuganswer.taskflags)) {
            desktop.debugtaskid = desktop.debuganswer.taskid;
            desktop.debugtasks = desktop.debuganswer.tasks;
            desktop.debugtaskflags = desktop.debuganswer.taskflags;
            desktop.debugtaskdirty = 1;
        }
        if (desktop.paired && (desktop.debugpoints != desktop.debuganswer.points ||
            desktop.debugpointpartial != desktop.debuganswer.pointpartial)) {
            desktop.debugpoints = desktop.debuganswer.points;
            desktop.debugpointpartial = desktop.debuganswer.pointpartial;
            desktop.debugpointdirty = 1;
        }
        if (desktop.paired && desktop.debuganswer.catalog != nil) {
            desktop.debugcatalog = desktop.debuganswer.catalog;
        }
        watchslot := desktop.debugpanes[WatchPanel];
        if (desktop.paired && (desktop.debuganswer.changed || desktop.debuganswer.id != 0)) {
            desktop.debugstatusout = desktop.debuganswer;
        }
        if (desktop.paired && watchslot != 0 && windows[watchslot - 1] != nil) {
            desktop.watchreset = desktop.debuganswer.id == Idetools->DebugDetach ||
                (desktop.debuganswer.status == desktop.debugger->Ok &&
                (desktop.debuganswer.id == Idetools->DebugDis || desktop.debuganswer.id == Idetools->DebugFlash));
            desktop.watchreloaded |= desktop.debuganswer.reloaded;
            if (desktop.debuganswer.id == Idetools->DebugWatchEdit) {
                desktop.watchwriteack = 1;
                if (desktop.debuganswer.status != desktop.debugger->Ok) {
                    desktop.watchwriteack = 2;
                }
            }
            desktop.watchout = desktop.debuganswer.watch;
            desktop.watchslotout = watchslot;
        }
        slot := 0;
        if (desktop.debuganswer.id == desktop.desk->Debugger || desktop.debuganswer.id == Idetools->DebugDis ||
            desktop.debuganswer.id == Idetools->DebugFlash) {
            slot = desktop.debugpanes[0];
        } else if (desktop.debuganswer.id == Idetools->DebugWatch) {
            slot = watchslot;
        }
        if (slot != 0 && desktop.active != slot && windows[desktop.active - 1] == desktop.debugorigin &&
            desktop.modal == 0 && desktop.closing == 0) {
            panefocuslost(windows[desktop.active - 1], panes, desktop.codec);
            desktop.active = slot;
            desktop.control = 0;
            desktop.shift = 0;
            desktop.request.operation = desktop.desk->Select;
            desktop.request.window = desktop.active;
            desktop.view = deskcall(desktop.layout, desktop.request);
        }
        if (desktop.debuganswer.status != desktop.debugger->Ok && desktop.debuganswer.id != 0) {
            message := desktop.sys->sprint("Debugger command failed (%d).", desktop.debuganswer.status) +
                "\n" + desktop.debuganswer.diagnostic;
            if (desktop.debuganswer.builderror != nil) {
                problem := revealdebugfailure(desktop, desktop.debuganswer.builderror);
                if (problem != "") {
                    message += "\n" + problem;
                }
            }
            panecall(windows[1], panes->SetText, message, nil);
        }
        desktop.debuganswer = nil;
        desktop.refresh = 1;
    }
    if (!desktop.debugbusy && desktop.debugqueued != 0) {
        edits: list of ref Idedebug->Edit = nil;
        case desktop.debugqueued {
        Idetools->DebugContinue or Idetools->DebugStep or Idetools->DebugNext or Idetools->DebugFinish or
            Idetools->DebugContinueAll or Idetools->DebugDisOpIn or Idetools->DebugDisOpOver =>
            edits = desktop.debugedits;
        }
        desktop.debugrebuilding = edits != nil;
        if (desktop.debugrebuilding && desktop.localdebug != nil) {
            desktop.localrevisions = localbuildrevisions(desktop);
            edits = desktop.localrevisions;
        } else if (desktop.debugrebuilding) {
            edits = attachedbuildrevisions(desktop);
        }
        desktop.debugorigin = desktop.debugqueuedorigin;
        requestdebug(desktop.sys, desktop.debugger, desktop.session, desktop.debuganswers, desktop.debugqueued,
            desktop.debugqueuedpoint, edits, desktop.localdebug);
        desktop.debugqueued = 0;
        desktop.debugqueuedpoint = "";
        desktop.debugqueuedorigin = nil;
        if (desktop.debugcount != 0) {
            queued := desktop.debugpending[desktop.debughead];
            desktop.debugpending[desktop.debughead] = DeferredDebug(0, "", nil);
            desktop.debughead = (desktop.debughead + 1) % len desktop.debugpending;
            desktop.debugcount--;
            desktop.debugqueued = queued.action;
            desktop.debugqueuedpoint = queued.point;
            desktop.debugqueuedorigin = queued.origin;
        }
        desktop.debugbusy = 1;
    }
    if (desktop.profileanswer != nil && !desktop.pointing && !desktop.drawing) {
        if (desktop.profileorigin != nil) {
            panel := ProfilePanel;
            title := "Debug: profile";
            if (desktop.profileanswer.id == Idetools->DebugTransport) {
                panel = TransportPanel;
                title = "Debug: StyxRPC";
            }
            slot := profilewindow(panes, windows, desktop.debugpanes[panel], title, desktop.profileanswer.profile);
            desktop.debugpanes[panel] = slot;
            if (slot != 0 && windows[desktop.active - 1] == desktop.profileorigin && desktop.active != slot &&
                desktop.modal == 0 && desktop.closing == 0) {
                panefocuslost(windows[desktop.active - 1], panes, desktop.codec);
                desktop.active = slot;
                desktop.control = 0;
                desktop.shift = 0;
            } else if (slot == 0) {
                panecall(windows[1], panes->SetText, title + " needs a free window slot.", nil);
            }
        }
        desktop.profileanswer = nil;
        desktop.profileorigin = nil;
        desktop.profilepending = 0;
        desktop.refresh = 1;
    }
}


# EN: Wait for an input event or a view update on desktop channels. Return the event and its optional ink stroke.
# A nil event asks the caller to publish pending updates first. Invalid input envelopes raise.
# RU: Ждать события ввода или изменения вида на каналах desktop. Вернуть событие и необязательный штрих.
# При nil сначала показать накопившиеся обновления. Неверный пакет вызывает исключение.
recvdesktopinput(desktop: ref DesktopState): (ref Uibridge->Message, ref PairedInk)
{
    codec := desktop.codec;
    windows := desktop.windows;
    shown := desktop.shown;

    event: ref Uibridge->Message;
    desktop.pointercredit = 0;
    stroke: ref PairedInk;
    viewchanged := 0;
    for (;;) {
        receivedinput := 0;
        # EN/RU: Keep the hit ticket until all stroke bytes arrive / сохранить билет до конца штриха.
        pendingnotices := desktop.notices;
        if (stroke != nil) {
            pendingnotices = desktop.parkednotices;
        }
        pendingfaults := desktop.parkedfaults;
        if (stroke == nil && !desktop.pointing && !desktop.drawing && !desktop.modal && !desktop.closing) {
            pendingfaults = desktop.scriptnotices;
        }
        pendingticks := desktop.quietticks;
        pendingevents := desktop.quietticks;
        if (desktop.debugattached && !desktop.debugbusy && desktop.debuganswer == nil) {
            pendingticks = desktop.debugtick;
            if (desktop.debugevents != nil) {
                pendingevents = desktop.debugevents;
            }
        }
        alt {
        changed := <-pendingevents =>
            if (changed <= 0) {
                stopdebugmonitor(desktop);
                desktop.debugstride = 0;
                desktop.debugskip = 0;
            }
            requestdebug(desktop.sys, desktop.debugger, desktop.session, desktop.debuganswers, 0, "", nil, nil);
            desktop.debugbusy = 1;
        <-pendingticks =>
            if (desktop.debugskip > 0) {
                --desktop.debugskip;
                continue;
            }
            desktop.debugskip = desktop.debugstride;
            requestdebug(desktop.sys, desktop.debugger, desktop.session, desktop.debuganswers, 0, "", nil, nil);
            desktop.debugbusy = 1;
        sample := <-desktop.debuganswers =>
            desktop.debugbusy = 0;
            desktop.debugrebuilding = 0;
            if (sample.id == Idetools->DebugWatchPage && desktop.snapshotmode == "paired-as3" &&
                desktop.localdebug != nil && desktop.debugattached && sample.status == Idedebug->Ok &&
                sample.watch != nil && sample.watch.page != nil &&
                desktop.debuganswer == nil && desktop.debugqueued == 0 && desktop.debugcount == 0 &&
                stroke == nil && !desktop.pointing && !desktop.drawing && !desktop.modal && !desktop.closing &&
                desktop.publishedticket == desktop.view.ticket) {
                # EN: The copied array page extends the displayed Watch without a layout publication.
                # RU: Копия страницы массива дополняет открытый Watch без публикации раскладки.
                watchslot := desktop.debugpanes[WatchPanel];
                if (watchslot != 0 && windows[watchslot - 1] != nil && shown[watchslot - 1].kind == desktop.panes->Debugger) {
                    debugwatch(codec, desktop.output, watchslot, 0, 0, 0, sample.watch);
                    continue;
                }
            }
            ending := sample.id == Idetools->DebugStop || sample.id == Idetools->DebugRestart;
            if (ending && !sample.attached && desktop.localdebug != nil) {
                desktop.debugattached = 0;
                finishlocaldebug(desktop, sample.id == Idetools->DebugRestart);
            } else if (desktop.localdebug != nil && sample.id != Idetools->DebugWatchPage) {
                if (sample.reloaded && desktop.localrevisions != nil) {
                    commitlocalrevisions(desktop);
                } else if (sample.id == Idetools->DebugDis && sample.status == Idedebug->Ok &&
                    desktop.debugorigin == desktop.localconsole) {
                    publishlocaldebug(desktop);
                } else if (sample.id == Idetools->DebugDetach || !sample.attached) {
                    clearlocaldebug(desktop);
                }
            }
            if (ending && !sample.attached) {
                sample.id = Idetools->DebugDetach;
            }
            if (desktop.localdebug == nil && sample.reloaded) {
                desktop.attachedsources = attachedbuildrevisions(desktop);
                desktop.attachedpublish = desktop.paired;
            } else if (ending || sample.id == Idetools->DebugDetach ||
                (sample.status == Idedebug->Ok && (sample.id == Idetools->DebugFlash || sample.id == Idetools->DebugDis))) {
                desktop.attachedsources = nil;
                desktop.attachedpublish = desktop.paired;
            }
            if (sample.reloaded || ending || sample.id == Idetools->DebugDetach ||
                (sample.status == Idedebug->Ok && (sample.id == Idetools->DebugFlash || sample.id == Idetools->DebugDis))) {
                desktop.debugedits = nil;
            }
            if (sample.id == Idetools->DebugWatchPage) {
                sample.changed = 1;
                desktop.debuganswer = ref sample;
            } else {
                desktop.debugattached = sample.attached;
                if (!sample.attached) {
                    stopdebugmonitor(desktop);
                } else if (sample.id == Idetools->DebugDis && sample.status == Idedebug->Ok && sample.events != nil) {
                    startdebugmonitor(desktop, sample.events);
                }
                if (sample.changed) {
                    desktop.debugstride = debugpollstride(desktop.sys, sample);
                    if (desktop.debugevents != nil) {
                        desktop.debugstride = 3;
                    }
                    desktop.debugskip = desktop.debugstride;
                    desktop.debuganswer = ref sample;
                }
            }
            if ((sample.changed || ending || desktop.debugqueued != 0) && stroke == nil && !desktop.pointing &&
                !desktop.drawing) {
                viewchanged = 1;
            }
        job := <-desktop.textjobs =>
            textcommand(job, desktop);
        raw := <-desktop.input =>
            (valid, decoded) := codec->decode(raw);
            if (!valid) {
                raise "fail: desktop event envelope";
            }
            event = decoded;
            if (desktop.paired && event.kind == codec->Request && event.code == desktop.desk->FieldValue &&
                desktop.modal >= desktop.desk->BoundsModal && desktop.modal <= desktop.desk->IntersectionModal &&
                event.flags == desktop.fileticket && (event.first == 2 || event.first == 3)) {
                if (appendgeometry(desktop, event)) {
                    continue;
                }
                # EN: The AS3 worker refused this input. Keep the dialog ticket and
                # avoid a round trip through every pane and the unchanged geometry.
                # RU: Поток AS3 отклонил ввод. Сохранить билет диалога без повторного
                # опроса всех окон и передачи тех же контуров.
                if (event.text == "!" && !desktop.closing) {
                    problem := "Choose other filled paths. Check the selection and boundary complexity.";
                    if (desktop.modal == desktop.desk->BoundsModal) {
                        problem = "Enter four integers X, Y, W, H inside the SVG workspace. Preserve flat axes.";
                    }
                    send(codec, desktop.output, desktop.desk->FileFieldRefused, desktop.fileticket,
                        Idecore->Invalid, 0, problem);
                    continue;
                }
            }
            if (desktop.paired && event.kind == codec->Key && event.first >= 1 && event.first <= 4) {
                desktop.control = (event.first - 1) & 1;
                desktop.shift = (event.first - 1) >> 1;
            }
            if (desktop.paired && event.kind == codec->Request && event.code == desktop.desk->InkStroke) {
                documentwrite := documentinkfragment(event.text);
                previous := stroke;
                if (documentwrite) {
                    previous = desktop.inktransfer;
                }
                stroke = appendink(codec, event, desktop.view.ticket, previous);
                partial := stroke != nil && stroke.used < len stroke.points;
                if (documentwrite) {
                    desktop.inktransfer = nil;
                    if (partial) {
                        # EN/RU: Keep document bytes while other input events are handled.
                        # Сохранить байты контура до обработки следующих фрагментов.
                        desktop.inktransfer = stroke;
                        stroke = nil;
                    }
                }
                if (partial) {
                    continue;
                }
            } else {
                stroke = nil;
            }
            # A modifier alone changes input state, not the displayed snapshot.
            # Модификатор сам по себе меняет состояние ввода, не показанный снимок.
            if (desktop.paired && !viewchanged && desktop.profileanswer == nil && desktop.debuganswer == nil &&
                !desktop.pointing && !desktop.drawing &&
                !desktop.closing && event.kind == codec->Key && event.flags >= 0 && event.flags <= 1 &&
                (event.code == 16 || event.code == 17)) {
                previous := desktop.view.ticket;
                if (event.code == 17) {
                    desktop.control = event.flags;
                    if (!desktop.control) {
                        desktop.request.operation = desktop.desk->Cancel;
                        desktop.view = deskcall(desktop.layout, desktop.request);
                    }
                } else {
                    desktop.shift = event.flags;
                }
                if (!desktop.modal) {
                    panecall(windows[desktop.active - 1], desktop.panes->Input, "", event);
                }
                if (previous != desktop.view.ticket) {
                    viewchanged = 1;
                    break;
                }
                send(codec, desktop.output, desktop.desk->InputAck, desktop.view.ticket, 0, 0, "");
                continue;
            }
            receivedinput = 1;
        preview := <-desktop.previewanswers =>
            desktop.previewbusy = 0;
            if (windows[preview.slot-1] == preview.owner) {
                if (preview.movie == nil) {
                    revealvectorfailure(desktop, preview);
                    objectnote(desktop, preview.error, 0);
                } else {
                    if (preview.debug) {
                        desktop.debugpreviewcache = preview;
                    } else if (preview.profile == 3) {
                        desktop.as3previewcache = preview;
                    } else {
                        desktop.previewcache = preview;
                    }
                    publishvectorpreview(desktop, preview, preview.path, preview.owner);
                    if (desktop.snapshotmode == "paired-as3" && stroke == nil &&
                        !desktop.pointing && !desktop.drawing) {
                        # The result changes only the preview and notice, not the pane snapshots.
                        # Результат меняет лишь предпросмотр и уведомление, сохраняя снимки окон.
                        desktop.refresh = 0;
                        desktop.pointercredit = 1;
                    }
                }
                viewchanged = 1;
            }
        sample := <-desktop.profileanswers =>
            desktop.profileanswer = ref sample;
            if (stroke == nil && !desktop.pointing && !desktop.drawing) {
                viewchanged = 1;
            }
        fault := <-pendingfaults =>
            desktop.scriptfault = fault;
            viewchanged = 1;
        id := <-desktop.terminalnotices =>
            if (id >= 1 && id <= len windows && windows[id - 1] != nil) {
                if (windows[id - 1] == desktop.localconsole && desktop.localconsoleview == desktop.desk->Docked) {
                    desktop.localconsoleview = desktop.desk->RevealDocked;
                    desktop.refresh = 1;
                    if (stroke == nil && !desktop.pointing && !desktop.drawing) {
                        viewchanged = 1;
                    }
                }
                if (desktop.paired && desktop.textowners[id - 1] == windows[id - 1] &&
                    desktop.textloaded[id - 1] != 0 &&
                    desktop.textloaded[id - 1] == desktop.textids[id - 1]) {
                    terminaloutput(codec, desktop.output, id, desktop.textids[id - 1], windows[id - 1]);
                } else {
                    desktop.terminaldirty = 1;
                    if (stroke == nil && !desktop.pointing && !desktop.drawing) {
                        viewchanged = 1;
                    }
                }
            }
        id := <-pendingnotices =>
            if (id < 1 || id > len windows || windows[id-1] == nil) {
                continue;
            }
            # EN/RU: Root scenes prefix held frames with the library catalog (b).
            # В корневых сценах каталог (b) предшествует данным кадра даже при неизменных контурах.
            colors := shown[id-1].colors;
            scene := shown[id-1].kind == desktop.panes->Vector && len colors > 0 &&
                (colors[0] == 'b' || colors[0] == 't' || colors[0] == 'T' || colors[0] == 'u');
            mode := "";
            if (scene) {
                mode = desktop.snapshotmode;
            }
            fresh := panecall(windows[id-1], desktop.panes->Snapshot, mode, nil);
            if (fresh.kind == desktop.panes->Vector &&
                (!sameparts(fresh.parts, shown[id-1].parts) || (scene && fresh.colors != shown[id-1].colors))) {
                viewchanged = 1;
                desktop.refresh = 1;
                break;
            }
            if (fresh.revision != shown[id-1].revision || fresh.first != shown[id-1].first ||
                fresh.body != shown[id-1].body || fresh.colors == "") {
                continue;
            }
            # Paint-only publication keeps the completed geometry/input ticket.
            # It cannot acknowledge an outstanding keyboard edit or move a pane.
            shown[id-1].colors = fresh.colors;
            for (item := 0; item < len desktop.view.items; item++) {
                if (desktop.view.items[item].id == id) {
                    send(codec, desktop.output, desktop.desk->ColorsView, desktop.view.ticket, id,
                        fresh.revision, fresh.colors);
                    break;
                }
            }
        }
        if (receivedinput || viewchanged) {
            break;
        }
    }
    if (viewchanged) {
        return (nil, nil);
    }
    return (event, stroke);
}
