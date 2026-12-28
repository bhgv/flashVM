# Copyright (c) 2026 bhgv
# EN: Refresh pane snapshots and publish the layout with copied presentation data.
# RU: Обновлять снимки окон и публиковать раскладку с данными представления.


# EN: Use kind and path to classify a document through the current domain module. Return its family.
# RU: По kind и path определить семейство документа через модуль классификации.
sourcefamily(kind: int, path: string): int
{
    return domains->family(path, kind == Idedeskpane->Vector);
}


# EN: Return the display caption for reply at window index, retaining its original path in the snapshot.
# RU: Вернуть заголовок для снимка reply окна index. Путь сохраняется в исходном снимке.
caption(reply: Idedeskpane->Reply, index: int): string
{
    title := "Editor " + string index;
    if (reply.kind == Idedeskpane->Debugger) {
        return reply.path;
    }
    if (reply.kind == Idedeskpane->Console) {
        title = "Build console";
    } else if (reply.kind == Idedeskpane->Help) {
        title = "Help / Справка";
    } else if (reply.kind == Idedeskpane->Vector && reply.path == "") {
        title = "Vector " + string index + ".svg";
    } else if (reply.path != "") {
        title = reply.path;
    }
    # Captions are one visual line. Preserve the real path while replacing only
    # presentation controls, including valid filename line/paragraph separators.
    for (scalar := 0; scalar < len title; scalar++) {
        value := title[scalar];
        if (value < 32 || value == 127 || value == 16r85 || value == 16r2028 || value == 16r2029) {
            title[scalar] = ' ';
        }
    }
    if (len title > 28) {
        title = title[len title - 28:];
    }
    if (reply.revision != reply.saved) {
        title = "* " + title;
    }
    return title;
}


# EN: Refresh the selected slots' snapshots, captions and families. Wait for their owners.
# RU: Обновить снимки, заголовки и семейства окон из маски slots. Дождаться владельцев.
refreshpanes(desktop: ref DesktopState, slots: int)
{
    panes := desktop.panes;
    projects := 0;

    for (index := 0; index < len desktop.windows; index++) {
        if (!desktop.refresh || (slots & (1 << index)) == 0 || desktop.windows[index] == nil) {
            continue;
        }
        prior := desktop.shown[index];
        snapshot := panecall(desktop.windows[index], panes->Snapshot, desktop.snapshotmode, nil);
        desktop.shown[index] = snapshot;
        if (snapshot.kind == panes->Editor || snapshot.kind == panes->Vector) {
            family := sourcefamily(snapshot.kind, snapshot.path);
            if (snapshot.path == "" && desktop.families[index] != 0) {
                family = desktop.families[index];
            }
            if (desktop.families[index] != family) {
                classified := mdicall(desktop.membership, desktop.mdirevision, desktop.mdi->Reclassify, index + 1,
                    family);
                if (classified.status != desktop.mdi->Ok) {
                    raise "fail: source family update";
                }
                desktop.mdirevision = classified.revision;
                desktop.families[index] = family;
                desktop.request.operation = desktop.desk->SetContainer;
                desktop.request.window = index + 1;
                desktop.request.phase = classified.containers[index];
                desktop.request.x = family;
                desktop.view = deskcall(desktop.layout, desktop.request);
            }
        }
        desktop.request.operation = desktop.desk->Update;
        desktop.request.phase = 0;
        desktop.request.x = desktop.buildsource;
        if (desktop.request.x == 0) {
            desktop.request.x = desktop.view.focus;
        }
        desktop.request.y = desktop.paired;
        if (desktop.startpage && (index == 1 || index == 2)) {
            desktop.request.phase = desktop.desk->Parked;
        }
        reveal := 0;
        if (desktop.windows[index] == desktop.localconsole) {
            desktop.request.phase = desktop.localconsoleview;
            reveal = desktop.request.phase == desktop.desk->RevealDocked;
        }
        desktop.request.window = index + 1;
        desktop.request.title = caption(snapshot, index + 1);
        if (snapshot.path == "" && desktop.draftnames[index] != "") {
            desktop.request.title = desktop.draftnames[index];
            if (snapshot.revision != snapshot.saved) {
                desktop.request.title = "* " + desktop.request.title;
            }
        }
        if (snapshot.kind == panes->Vector && snapshot.body != "") {
            desktop.request.title += " | " + snapshot.body;
            if (len desktop.request.title > desktop.desk->MaxCaption) {
                desktop.request.title = desktop.request.title[:desktop.desk->MaxCaption];
            }
        }
        desktop.request.body = snapshot.body;
        if (snapshot.kind == panes->Vector) {
            desktop.request.body = ""; # The copied toolbar replaces the text-only legend.
        }
        desktop.request.caret = -1;
        desktop.request.anchor = -1;
        desktop.request.line = 0;
        if (snapshot.kind == panes->Editor || snapshot.kind == panes->Terminal) {
            desktop.request.line = snapshot.line;
            desktop.request.caret = snapshot.caret;
            desktop.request.anchor = snapshot.anchor;
        }
        # An unchanged pane needs no layout call or new scene geometry.
        # Для прежнего содержимого панели пересчитывать геометрию не нужно.
        if (desktop.paired && !reveal && prior.kind == snapshot.kind &&
            desktop.publishedtitles[index] == desktop.request.title &&
            (prior.body == desktop.request.body || snapshot.kind == panes->Vector) &&
            ((snapshot.kind != panes->Editor && snapshot.kind != panes->Terminal) ||
             (prior.line == desktop.request.line && prior.caret == desktop.request.caret &&
                 prior.anchor == desktop.request.anchor))) {
            continue;
        }
        desktop.publishedtitles[index] = desktop.request.title;
        desktop.view = deskcall(desktop.layout, desktop.request);
        if (snapshot.kind == panes->Editor && snapshot.path != "" &&
            (snapshot.path != prior.path || snapshot.kind != prior.kind)) {
            entry := sourcetabentry(desktop, index+1);
            if (entry != index+1) {
                projects |= 1 << (entry-1);
            }
        }
        if (reveal && desktop.view.status == desktop.desk->Ok) {
            desktop.localconsoleview = 0;
        }
    }
    for (slot := 1; slot <= len desktop.windows; slot++) {
        if ((projects & (1 << (slot-1))) != 0) {
            groupprojecttabs(desktop, slot);
        }
    }
    desktop.refresh = 1;
}


# EN: Publish desktop layout, geometry and queued debugger data. Exchange snapshots and acknowledgements with owners.
# RU: Опубликовать раскладку desktop, геометрию и отложенные данные отладчика. Обменяться снимками и подтверждениями.
presentdesktop(desktop: ref DesktopState)
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    windows := desktop.windows;
    shown := desktop.shown;
    output := desktop.output;

    scopelayout(desktop);
    if (desktop.view.focus != desktop.active) {
        desktop.request.operation = desk->Select;
        desktop.request.window = desktop.active;
        desktop.view = deskcall(desktop.layout, desktop.request);
    }
    if (desktop.buildsource != 0 && windows[desktop.buildsource - 1] == nil) {
        desktop.buildsource = 0;
        desktop.buildinclude = "";
    }
    if (shown[desktop.active - 1].kind == panes->Editor &&
        (desktop.buildinclude == "" || shown[desktop.active - 1].path != desktop.buildinclude)) {
        desktop.buildsource = desktop.active;
        sourcepath := shown[desktop.active-1].path;
        if (len sourcepath >= 13 && sourcepath[:13] == "/HelpExample-") {
            desktop.buildsource = sourcetabentry(desktop, desktop.active);
        }
        desktop.buildinclude = "";
    }
    limit := 4;
    if (desktop.paired) {
        limit = desktop.recents->Limit;
    }
    labels := desktop.recents->labels(desktop.recentpaths, limit);
    if (labels != desktop.recentlabels) {
        if (desktop.paired) {
            welcome := 0;
            if (desktop.startpage && desktop.recentlabels == "") {
                welcome = 1;
            }
            send(codec, output, desk->ChromeLabels, 0, welcome, desktop.lessonlanguage, labels);
        } else {
            desktop.request.operation = desk->RecentLabels;
            desktop.request.body = labels;
            desktop.view = deskcall(desktop.layout, desktop.request);
        }
        desktop.recentlabels = labels;
    }
    if (desktop.focusbase != 0) {
        camera := "";
        if (desktop.viewportbase == desktop.focusbase) {
            # EN/RU: Reopen a visible source and reveal it without rebuilding its retained layout.
            # Поднять видимый редактор и показать его без пересборки сохранённой раскладки.
            camera = codec->hexword(desktop.view.scroll) + codec->hexword(desktop.view.pan);
            desktop.viewportbase = 0;
        }
        send(codec, output, desk->ChromeEvent, desktop.focusbase, desktop.view.ticket, desktop.active, camera);
        desktop.publishedticket = desktop.view.ticket;
        desktop.focusbase = 0;
    } else if (desktop.viewportbase != 0) {
        send(codec, output, desk->ChromeEvent, desktop.viewportbase, desktop.view.ticket, 0,
            codec->hexword(desktop.view.scroll) + codec->hexword(desktop.view.pan));
        desktop.publishedticket = desktop.view.ticket;
        desktop.viewportbase = 0;
    } else if (desktop.dropbase != 0) {
        send(codec, output, desk->WindowPlaces, desktop.dropbase, desktop.view.ticket, desktop.dropack, "");
        desktop.publishedticket = desktop.view.ticket; # The client already placed these windows locally.
        desktop.dropbase = 0;
    } else if (desktop.pointercredit && !desktop.modal && !desktop.closing && !desktop.view.drawer &&
        !desktop.palettebase &&
               desktop.publishedticket == desktop.view.ticket) {
        send(codec, output, desk->InputAck, desktop.view.ticket, 0, 0, "");
    } else {
        if (!desktop.paired && (desktop.palettebase == 0 || desktop.paletteticket != desktop.view.ticket)) {
            desktop.request.operation = desk->View;
            desktop.view = deskcall(desktop.layout, desktop.request);
        }
        items := desktop.view.items;
        nextvectors, bases: array of ref PublishedVector;
        vectorparts: array of array of string;
        reused: array of int;
        if (desktop.palettebase != 0 && desktop.paletteticket == desktop.view.ticket && desktop.modal == 0) {
            previous := desktop.tools->identity(desktop.tools->index(desktop.paletteprevious));
            current := desktop.tools->identity(desktop.tools->index(desktop.view.drawer));
            items = paletteitems(items, previous, current);
            send(codec, output, desk->PaletteView, desktop.palettebase, desktop.view.ticket, len items, "");
            senditems(codec, output, desktop.view.ticket, items);
            items = nil;
        } else {
            if (desktop.snapshotmode == "paired-as3") {
                nextvectors = array[len windows] of ref PublishedVector;
                bases = array[len windows] of ref PublishedVector;
                vectorparts = array[len windows] of array of string;
                reused = array[len windows] of { * => 0 };
            }
            count := len items;
            if (desktop.modal != 0) {
                count++;
            }
            send(codec, output, desk->BeginView, desktop.dropack, desktop.width, desktop.height,
                codec->hexword(desktop.view.ticket) + codec->hexword(count) + codec->hexword(desktop.view.scroll) + codec->hexword(desktop.view.zoom) + codec->hexword(desktop.view.pan) + codec->hexword(desktop.view.reveal));
            if (desktop.paired) {
                for (slot := 0; slot < len windows; slot++) {
                    if (windows[slot] != nil && (shown[slot].kind == panes->Editor ||
                        shown[slot].kind == panes->Terminal || shown[slot].kind == panes->Vector)) {
                        emptydraft := 0;
                        if (desktop.snapshotmode == "paired-as3" && shown[slot].kind == panes->Editor &&
                            desktop.textowners[slot] != windows[slot]) {
                            draft := objectdraft(desktop, slot+1);
                            emptydraft = draft != nil && draft.base == "~" && shown[slot].body == "" &&
                                shown[slot].revision == shown[slot].saved && shown[slot].rangefirst == 0 &&
                                shown[slot].rangelast == 0;
                        }
                        retain := 0;
                        if (nextvectors != nil && shown[slot].kind == panes->Vector) {
                            vectorparts[slot] = scopeparts(desktop, slot+1, shown[slot].parts);
                            base: ref PublishedVector;
                            if (desktop.vectorpublished != nil) {
                                base = desktop.vectorpublished[slot];
                            }
                            if (base != nil && base.owner == windows[slot]) {
                                bases[slot] = base;
                                retain = samevectorparts(vectorparts[slot], base.parts);
                                reused[slot] = retain;
                            }
                        }
                        textmetadata(codec, output, desktop.view.ticket, slot + 1, windows[slot],
                            desktop.textowners, desktop.textids,
                            shown[slot], desktop.active, desktop.draftnames[slot], bounddraftmode(desktop, slot+1),
                            emptydraft, retain);
                        if (emptydraft) {
                            # The new owner's empty buffer is included in the published metadata.
                            # Пустой буфер нового владельца передан в метаданных снимка.
                            desktop.textloaded[slot] = desktop.textids[slot];
                        }
                    }
                }
            }
        }
        desktop.palettebase = 0;
        transfers := 0;
        if (desktop.paired) {
            senditems(codec, output, desktop.view.ticket, items);
        }
        for (index := 0; index < len items; index++) {
            item := items[index];
            if (!desktop.paired) {
                send(codec, output, desk->ItemView, desktop.view.ticket, item.id, 0, itemviewtext(codec, item));
            }
            if (desktop.paired && item.id >= 1 && item.id <= len windows && windows[item.id-1] != nil &&
                len shown[item.id-1].parts != 0 &&
                (shown[item.id-1].kind != panes->Vector ||
                    desktop.textloaded[item.id-1] != desktop.textids[item.id-1])) {
                snapshot := shown[item.id-1];
                if (nextvectors == nil || snapshot.kind != panes->Vector) {
                    desktop.bulk->publish(codec, output, desktop.view.ticket, item.id, snapshot.revision,
                        snapshot.parts);
                    transfers++;
                } else if (reused[item.id-1]) {
                    nextvectors[item.id-1] = bases[item.id-1];
                } else {
                    nextvectors[item.id-1] = publishvector(desktop, item.id, snapshot.revision,
                        vectorparts[item.id-1], windows[item.id-1], bases[item.id-1]);
                    transfers++;
                }
            }
        }
        if (desktop.modal != 0) {
            x := desktop.width - 416;
            if (x < 92) {
                x = 92;
            }
            wide := desktop.width - Idetools->RightWidth - 24 - x;
            if (wide < 24) {
                wide = 24;
            }
            first := desktop.field.caret - 120;
            if (first < 0) {
                first = 0;
            }
            last := first + 200;
            if (last > len desktop.field.text) {
                last = len desktop.field.text;
            }
            fieldtext := desktop.field.text[first:last];
            caret := desktop.field.caret - first;
            anchor := desktop.field.anchor - first;
            if (desktop.paired) {
                filemode := 0;
                if (desktop.modal == desk->OpenFile) {
                    filemode = 1;
                } else if (desktop.modal == desk->SaveFile) {
                    filemode = 2;
                } else if ((desktop.modal >= desk->BoundsModal && desktop.modal <= desk->ImageImportModal) ||
                    desktop.modal == desk->AppearanceModal || desktop.modal == desk->LayerNameModal ||
                    desktop.modal == desk->SceneExportModal) {
                    filemode = 3;
                }
                layerflag := 0;
                if (desktop.modal >= desk->BoundsModal && desktop.modal <= desk->ImageImportModal) {
                    layerflag = desk->VectorField * (1 + desktop.modal - desk->BoundsModal);
                }
                if (desktop.modal == desk->LayerNameModal) {
                    layerflag = desk->LayerNameField;
                } else if (desktop.modal == desk->SceneExportModal) {
                    layerflag = desk->SceneExportField;
                }
                initial := desktop.field.text;
                if (filemode) {
                    initial = codec->hexword(desktop.fileticket) + initial;
                }
                send(codec, output, desk->FieldValue, desktop.view.ticket,
                    desktop.field.caret + 65536 * filemode + 262144 * desktop.filetarget * (filemode != 0) + layerflag,
                     desktop.field.anchor, initial);
                if (desktop.modal == Idetools->Find || desktop.modal == Idetools->Replace) {
                    mode := 1;
                    if (desktop.modal == Idetools->Replace) {
                        mode = 2 + desktop.replacing;
                    }
                    send(codec, output, desk->SearchField, desktop.view.ticket, mode, 0, desktop.field.text);
                }
                fieldtext = "";
                caret = 0;
                anchor = 0;
            }
            send(codec, output, desk->ItemView, desktop.view.ticket, 57, 0, codec->hexword(4) + codec->hexword(x)
                + codec->hexword(240) + codec->hexword(wide) + codec->hexword(64)
                + codec->hexword(3) + codec->hexword(caret) + codec->hexword(0)
                + codec->hexword(anchor) + fieldtext);
        }
        for (index = 0; index < len items; index++) {
            id := items[index].id;
            if (id >= 1 && id <= len windows && windows[id-1] != nil) {
                snapshot := shown[id-1];
                # EN/RU: AS3 reads vector paint from VectorView / AS3 берёт оформление из VectorView.
                if (snapshot.colors != "" && !(desktop.snapshotmode == "paired-as3" &&
                    snapshot.kind == panes->Vector)) {
                    send(codec, output, desk->ColorsView, desktop.view.ticket, id, snapshot.revision,
                        snapshot.colors);
                }
                mark := snapshot.annotation;
                if (desktop.paired && mark != nil) {
                    send(codec, output, desk->DiagnosticView, desktop.view.ticket, id, mark.line,
                        codec->hexword(snapshot.revision) + codec->hexword(mark.first) +
                        codec->hexword(mark.last) + codec->hexword(mark.serial) + mark.note);
                }
            }
        }
        for (index = 0; !desktop.paired && index < len windows; index++) {
            if (windows[index] == nil || len shown[index].parts == 0) {
                continue;
            }
            if (desktop.senders[index] == nil) {
                desktop.senders[index] = desktop.bulk->start(codec, desktop.host, index + 1, desktop.delivered);
                if (desktop.senders[index] == nil) {
                    raise "fail: private geometry broker";
                }
            }
            parts := shown[index].parts;
            extent := 0;
            for (part := 0; part < len parts; part++) {
                extent += len parts[part];
            }
            # Declare extents on the ordinary stream before its private sender
            # runs. The native owner drains ordinary metadata before bulk data.
            send(codec, output, desk->VectorBegin, desktop.view.ticket, index + 1, extent,
                 codec->hexword(shown[index].revision) + codec->hexword(desk->VectorVersion));
            desktop.senders[index] <-= ref Idebulk->Job(desktop.view.ticket, parts, shown[index].ink);
            transfers++;
        }
        send(codec, output, desk->EndView, desktop.view.ticket, transfers, 0, "");
        if (nextvectors != nil) {
            # EN/RU: Only the prior complete view is reusable / повторно используется только полный предшествующий снимок.
            desktop.vectorpublished = nextvectors;
        }
        desktop.publishedticket = desktop.view.ticket;
        # Keep one atomic scene publication. Encoding/fragment rendezvous belongs
        # to independent senders/brokers; other Dis owners and ports keep running.
        # Do not start a second scene or act on partially published hit geometry.
        for (index = 0; !desktop.paired && index < transfers; index++) {
            <-desktop.delivered;
        }
    }
    publishappearance(desktop);
    if (desktop.removalreview != "") {
        send(codec, output, desk->LibraryRemovalView, desktop.view.ticket, desktop.lessonlanguage, 0, desktop.removalreview);
        desktop.removalreview = "";
    }
    if (desktop.objectmessage != "") {
        send(codec, output, desk->ObjectNotice, desktop.view.ticket, desktop.objectaccepted, 0, desktop.objectmessage);
        desktop.objectmessage = "";
    }
    if (desktop.localpublish) {
        sendlocaldebug(desktop);
    }
    if (desktop.attachedpublish) {
        sendattachedsources(desktop);
    }
    if (desktop.debugtaskdirty) {
        send(codec, output, desk->DebugTaskView, desktop.debugtaskflags, 0, 0, desktop.debugtaskid + "\n" + desktop.debugtasks);
        desktop.debugtaskdirty = 0;
    }
    if (desktop.debugstatusout != nil) {
        publishdebugstatus(desktop, desktop.debugpanes[WatchPanel], desktop.debugstatusout);
        desktop.debugstatusout = nil;
    }
    if (desktop.watchslotout != 0) {
        debugwatch(codec, output, desktop.watchslotout, desktop.watchreset, desktop.watchreloaded,
            desktop.watchwriteack, desktop.watchout);
        desktop.watchreloaded = 0;
        desktop.watchwriteack = 0;
        desktop.watchslotout = 0;
        desktop.watchout = nil;
    }
    if (desktop.debugcatalog != nil) {
        catalog := desktop.debugcatalog;
        for (offset := 0; offset < len catalog;) {
            end := offset + Uibridge->MaxText;
            if (end > len catalog) {
                end = len catalog;
            }
            send(codec, output, desk->DebugSourceView, 0, offset, len catalog, catalog[offset:end]);
            offset = end;
        }
        desktop.debugcatalog = nil;
    }
    if (desktop.debugpointdirty) {
        points := desktop.debugpoints;
        if (len points == 0) {
            send(codec, output, desk->BreakpointView, desktop.debugpointpartial, 0, 0, "");
        }
        for (offset := 0; offset < len points;) {
            end := offset + Uibridge->MaxText;
            if (end > len points) {
                end = len points;
            }
            send(codec, output, desk->BreakpointView, desktop.debugpointpartial, offset, len points, points[offset:end]);
            offset = end;
        }
        desktop.debugpointdirty = 0;
    }

}
