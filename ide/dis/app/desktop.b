implement DesktopIDE;
include "sys.m";
include "uibridge.m";
include "idecore.m";
include "idefileops.m";
include "ideinput.m";
include "idefield.m";
include "unibus.m";
include "idebulk.m";
include "idevector.m";
include "idedeskpane.m";
include "ideterminal.m";
include "idedesktop.m";
include "idepick.m";
include "idedeskclip.m";
include "idedebug.m";
include "idemdi.m";
include "idesourcedomain.m";
include "idetools.m";
include "iderecent.m";
include "limboscript.m";
include "processctl.m";
include "styxnamed.m";
include "styxexec.m";
include "fircompiler.m";
domains: Idesourcedomain; # Immutable classifier module; no document ownership.
DesktopIDE: module
{
    init: fn(); # Own the MovieClip desktop and independent pane processes.
    initpaired: fn(); # Same controllers, with portable geometry on the session's output channel.
};


# Complete one private window exchange; every admitted reply is consumed.
panecall(owner: chan of Idedeskpane->Request, operation: int, text: string,
         event: ref Uibridge->Message): Idedeskpane->Reply
{
    replies := chan of Idedeskpane->Reply;
    owner <-= Idedeskpane->Request(1, operation, text, event, replies);
    return <-replies;
}


# Compare immutable geometry segments without allocating a contiguous drawing.
# Arrays are borrowed and never mutated; nil/length differences report change.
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


# Adapt a pane kind to the separate pure navigation-domain classifier.
sourcefamily(kind: int, path: string): int
{
    return domains->family(path, kind == Idedeskpane->Vector);
}


# Exchange one membership operation. The private registry owns only copied pane
# identities/tool families; file/document processes remain independently owned.
mdicall(owner: chan of Idemdi->Request, revision, operation, document, family: int): Idemdi->Reply
{
    replies := chan of Idemdi->Reply;
    owner <-= Idemdi->Request(1, revision, operation, document, 0, family, replies);
    return <-replies;
}


# Exchange a complete membership command. owner is borrowed; revision is exact,
# operation is an Idemdi command, document/container are stable bounded IDs,
# and family is Source/Graphics for creation. Consume the copied reply before
# changing presentation. No document/file/native ownership is transferred.
mdigroupcall(owner: chan of Idemdi->Request, revision, operation, document, container, family: int): Idemdi->Reply
{
    replies := chan of Idemdi->Reply;
    owner <-= Idemdi->Request(1, revision, operation, document, container, family, replies);
    return <-replies;
}


# Complete one private layout-owner exchange without exposing mutable state.
deskcall(owner: chan of Idedesktop->Request, request: Idedesktop->Request): Idedesktop->Reply
{
    request.reply = chan of Idedesktop->Reply;
    owner <-= request;
    return <-request.reply;
}


# Exchange one private session clipboard value. owner is borrowed; text is an
# immutable copy and expected guards writes. Consume the complete acknowledgement
# before Cut may edit a document. No native/OS clipboard capability is acquired.
clipcall(owner: chan of Idedeskclip->Request, operation, expected: int, text: string): Idedeskclip->Reply
{
    replies := chan of Idedeskclip->Reply;
    owner <-= Idedeskclip->Request(1, operation, expected, text, replies);
    return <-replies;
}


# Encode one copied view value; output blocks until the actual host consumes it.
send(codec: Uibridge, output: chan of array of byte, code, flags, first, last: int, text: string)
{
    (valid, wire) := codec->encode(ref Uibridge->Message(codec->View, 0, code, flags, first, last, text));
    if (!valid) {
        raise "fail: desktop scene encoding";
    }
    output <-= wire;
}


# Interpret one decoded uint32 hit word as signed int32 on classic and NC64.
# parseword intentionally returns raw bits; toolbar cells use negative sentinels.
# Return only a copied scalar, without I/O, source mutation or native access.
signedoffset(value: int): int
{
    number := big value;
    if (number >= big 16r80000000) {
        number -= big 16r100000000;
    }
    return int number;
}


# Keep source identities readable without changing the actual destination path.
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


# EN: Run the desktop with native-private geometry channels until shutdown.
# RU: Запустить рабочий стол с локальными каналами геометрии до завершения.
init()
{
    run(0);
}


# EN: Run the desktop with ordered geometry in the paired session until shutdown.
# RU: Запустить рабочий стол с упорядоченной геометрией в парной сессии до завершения.
initpaired()
{
    run(1);
}


# Own the application channel registry, not window text. Each editor/log/help has
# its own spawned Limbo controller; all MovieClip capabilities stay on FlashVM.
# Native compilation/I/O remain blocking primitives. No parallel native VM claim.
run(paired: int)
{
    sys := load Sys Sys->PATH;
    recents := load Iderecent Iderecent->PATH;
    if (recents == nil) {
        raise "fail: recent path policy module";
    }
    domains = load Idesourcedomain Idesourcedomain->PATH;
    if (domains == nil) {
        raise "fail: source domain module";
    }
    codec := load Uibridge Uibridge->PATH;
    host := load Unibus Unibus->PATH;
    panes := load Idedeskpane Idedeskpane->PATH;
    desk := load Idedesktop Idedesktop->PATH;
    picking := load Idepick Idepick->PATH;
    fields := load Idefield Idefield->PATH;
    policy := load Ideinput Ideinput->PATH;
    clips := load Idedeskclip Idedeskclip->PATH;
    files := load Idefileops Idefileops->PATH;
    tools := load Idetools Idetools->PATH;
    if (sys == nil || codec == nil || host == nil || panes == nil || desk == nil || picking == nil ||
        fields == nil || policy == nil || files == nil || clips == nil || tools == nil) {
        raise "fail: desktop modules";
    }
    notices := chan[8] of int; # Stable pane identities only; snapshots remain owner-authoritative.
    terminalnotices := chan[1] of int; # Coalesce output updates while processing a view.
    scriptnotices := chan of ref Scriptfault; # Typed source diagnostics from descendant shells.
    scriptcontrol := load Processctl Processctl->PATH;
    scriptreader := startscriptfaults(scriptcontrol, scriptnotices);
    scriptfault: ref Scriptfault;
    parkedfaults := chan of ref Scriptfault;
    parkednotices := chan of int; # Keep pane notices queued while one stroke arrives.
    windows := array[desk->MaxWindows] of chan of Idedeskpane->Request;
    # EN/RU: Empty slots have no published pane / В свободных ячейках ещё нет снимка окна.
    shown := array[desk->MaxWindows] of {
        * => Idedeskpane->Reply(0, 0, 0, "", "", 0, 0, 0, -1, -1, 0, 0, "", 0, "", "", nil, 0, "", nil, nil)
    };
    publishedtitles := array[desk->MaxWindows] of string; # Titles last submitted to the layout owner.
    drawx := 0; # Last admitted logical sample, for finishing on focus loss.
    drawy := 0; # A nonpointer event must not silently erase pending ink.
    drawing := 0; # Stable vector owner receiving the current admitted single-contact gesture.
    pointing := 0; # Stable source slot for the admitted body selection gesture.
    path := host->path();
    source := "";
    initialkind := workspacekind(path);
    limit := 65536;
    if (initialkind == panes->Vector) {
        limit = Idevector->MaxSVG;
    }
    if (path != "" && !host->fresh()) {
        (status, loaded) := files->read(sys, path, limit);
        if (status != files->Ok) {
            raise "fail: desktop initial source";
        }
        source = loaded;
    }
    windows[0] = panes->startnotified(initialkind, path, source, notices, 1);
    windows[1] = panes->start(panes->Console, "", "Build output appears here. Choose Build on the right toolbar to compile a source document.");
    windows[2] = panes->start(panes->Help, "", "F1 Help; PageUp/Down pages. Drag a header to move. Double-tap/click a header or View > Max/N to maximize/restore. Ctrl+wheel/pinch: header sizes a window; table scales all. View > All fits every window. Dock when the dragging mouse/finger enters the left shelf; transitions ease over240ms. Tap/swipe a miniature right to reveal the entire pane by smoothly panning the table; drag it vertically to reorder. Two fingers move a window; three pan the table. The right Help button hides/restores this pane.\n\nBottom-right map: seven-page strip, live window previews and a viewport frame. Tap or drag the map to navigate. Buttons scroll above it; the map stays fixed. The first finger selects the shelf/table for a three-finger pan. Added fingers cancel a provisional button/paint tap.\n\nKeyboard: Ctrl+S: Save. Ctrl+O: Open. Ctrl+N: New editor. Ctrl+W: Close editor. Ctrl+C/X/V: session clipboard. Click text to place the caret. Shift-click or drag selects.\nDrag titles to move windows. Click a window to focus. Drag EMPTY table space, three fingers, middle mouse, or Ctrl+Shift+left drag to pan. Left thumbnails jump. Tools expand on the right.\n\nFiles > SVG / Ctrl+Shift+N creates a vector window. Left: Objects (V), Nodes (N), drawing tools, Undo/Redo, size +/-, Fill, Finish. Objects: drag figure, corner scale, upper handle rotate. Nodes: click/Ctrl-click handles, drag group or marquee. Node commands: Add, Delete, Break, Join, Line, Bezier, Cusp, Smooth, Symmetric. Delete/Backspace removes selected anchors or a whole selected figure. Ctrl+C/X/V copies/cuts/pastes SVG through the session clipboard; Paste replaces a selected figure. Smooth keeps opposite handle length; Symmetric mirrors angle and length. Magnifier: wheel/pinch or left-drag frame; double-click/tap magnifier resets viewport 1:1. Right: colours. Geometry uses thin XOR outlines until release. Line drags continue one figure; Finish ends it, release near the first node closes/fills it. B/P/R/E/L: brush/pen/rectangle/ellipse/line.1..6: colour. F: fill. +/-: width. Ctrl+Z/Y: Undo/Redo. Ctrl+S/O: SVG Save/Open.\n\nView > MDI / Ctrl+G groups this source or drawing. Shift+MDI / Ctrl+Shift+G creates a separate matching container. View > SDI / Ctrl+D detaches with saved geometry. MDI uses tabs; AS, Limbo and graphics have separate containers. Drag the container title.\n\nSyntax: colours and line numbers run in the source window’s AS thread. Unknown suffixes stay plain.\n\nFiles: Open chooses an editor by extension and keeps the existing windows. Save records the active editor only. New keeps existing editors open.\n\nBuild toolbar: Build compiles the source editor and opens the first located error. Error revisits that location, Log opens the build console, and Term opens the Inferno shell. Use edit filename there to open a code window. Choose a .b, .bs, .as, .as1, .as2 or .as3 path first.\n\nClose: dirty editors offer Discard this editor or Cancel/Escape. Help and console owners remain alive.\n\nQuit: unsaved editors require an explicit Discard and close action. Debug > Panels opens source, stack and data windows. Flash and Dis attach to the target supplied by the host.");
    windows[3] = panes->startnotified(panes->Editor, "", "", notices, 4);
    for (index := 0; index < 4; index++) {
        if (windows[index] == nil) {
            raise "fail: desktop pane startup";
        }
    }
    debugger := load Idedebug Idedebug->PATH;
    if (debugger == nil) {
        raise "fail: debugger session module";
    }
    session := debugger->start(1);
    mdi := load Idemdi Idemdi->PATH;
    if (mdi == nil) {
        raise "fail: MDI registry module";
    }
    membership := mdi->start();
    mdirevision := 1;
    families := array[desk->MaxWindows] of { * => 0 };
    for (index = 0; index < 4; index++) {
        if (index == 1 || index == 2) {
            continue;
        }
        family := sourcefamily(panes->Editor, "");
        if (index == 0) {
            family = sourcefamily(initialkind, path);
        }
        families[index] = family;
        registered := mdicall(membership, mdirevision, mdi->Register, index + 1, family);
        if (registered.status != mdi->Ok) {
            raise "fail: initial MDI registration";
        }
        mdirevision = registered.revision;
    }
    debugpanes := array[] of {0, 0, 0, 0, 0}; # Stable source/stack/Watch/profile/StyxRPC pane identities.
    debuganswers := chan[1] of Idedebug->Reply; # One outstanding read/control response.
    debuganswer: ref Idedebug->Reply; # Completed work deferred during a gesture.
    watchout: ref Idedebug->Watch; # Pane data sent after the matching desktop scene.
    watchslotout := 0; # Zero unless a Watch message is pending, including an empty stop.
    watchreset := 0; # Reset expansion and pins when the selected target changes.
    debugpoints := ""; # Last confirmed source-point snapshot sent to the paired view.
    debugpointpartial := 0;
    debugpointdirty := 0;
    debugtaskid := ""; # Last viewed task, used to invalidate copied frame identities.
    debugtasks := ""; # Last copied task rows from the session.
    debugtaskdirty := 0;
    debugbusy := 0; # An accepted worker operation still owns the endpoint.
    debugattached := 0; # Enable follow polling only while attached.
    debugqueued := 0; # Preserve one user command arriving during an observation.
    debugqueuedpoint := ""; # Source path and caret line captured for that command.
    debugtick := chan of int; # Timer waits when the application is disconnected.
    debugclockstop := chan[1] of int; # Retire the helper even if no tick is accepted.
    quietticks := chan of int; # No sender while periodic observation is disabled.
    debugorigin: chan of Idedeskpane->Request; # Suppress late focus changes after switching panes.
    spawn debugtimer(sys, debugtick, debugclockstop);
    profileanswers := chan[1] of Idedebug->Reply; # Holds one result without blocking the debugger.
    profileanswer: ref Idedebug->Reply; # Completed snapshot awaiting a safe scene update.
    profilepending := 0; # One outstanding read per desktop.
    profileorigin: chan of Idedeskpane->Request; # Pane focused at request, nil after an explicit close.
    clipboard := clips->start();
    layout := desk->start();
    request := Idedesktop->Request(1, desk->View, 0, 0, 0, 0, 0, "", "", -1, -1, 0, nil, nil);
    view := deskcall(layout, request);
    input := chan of array of byte;
    output := chan of array of byte;
    if (host->attach(input, output) != 0) {
        raise "fail: desktop host registration";
    }
    width := 960;
    height := 640;
    active := 1;
    buildsource := 0; # Last focused source editor while a tool pane is active.
    buildinclude := ""; # Include revealed by Build keeps the parent as the next build target.
    control := 0;
    shift := 0;
    recentpaths := recents->remember(nil, path); # Full paths remain app-owned, session-only.
    recentlabels := ""; # Last presentation-only labels sent to the layout owner.
    draftnames := array[desk->MaxWindows] of string; # Untitled language hint, never an adopted file path.
    searchtext := ""; # First stage of Replace; no source mutation until replacement is entered.
    replacing := 0; # Second-stage replacement field when1.
    modal := 0;
    filetarget := 0; # The document slot which requested the modal file operation.
    closing := 0; # Stable editor slot retained while its dirty-close decision is modal.
    field := fields->create();
    bulk := load Idebulk Idebulk->PATH;
    if (bulk == nil) {
        raise "fail: bulk sender module";
    }
    senders := array[8] of chan of ref Idebulk->Job;
    delivered := chan[8] of int; # Scalar acknowledgements, never geometry buffers.
    finished := 0;
    dropack := 0; # Last processed paired drop sequence echoed on the next scene.
    dropbase := 0; # Correlation ticket for the next placement receipt, or zero.
    viewportbase := 0; # Correlation ticket for the next camera receipt.
    focusbase := 0; # Previous layout ticket for the next local focus receipt.
    refresh := 1; # Geometry-only motion reuses immutable pane snapshots.
    terminaldirty := 0; # Defer terminal repaints until the current gesture ends.
    dirty := 0; # Last source-authoritative dirty count, refreshed after edits.
    palettebase := 0; # Ticket of the scene to retain for the next palette update, or zero.
    paletteticket := 0; # Result ticket; a later layout change instead sends the full scene.
    paletteprevious := 0; # Previous palette action whose toolbar button must be restored.
    publishedticket := 0; # Ticket of the delivered scene, including confirmed local placements.
    pointercredit := 0; # Ordinary pointer transition eligible for a same-ticket receipt.
    fileticket := 0; # Stable chooser request identity even while the layout changes.
    snapshotmode := "";
    textjobs := chan of ref PairedText;
    textpid := 0;
    actionsPid := 0;
    textowners := array[desk->MaxWindows] of chan of Idedeskpane->Request;
    textids := array[desk->MaxWindows] of { * => 0 };
    textloaded := array[desk->MaxWindows] of { * => 0 };
    if (paired) {
        snapshotmode = "paired";
        (textjobs, textpid) = starttext(codec, scriptcontrol);
        actionsPid = startframecompiler(scriptcontrol);
    }
    for (;;) {
        if (scriptfault != nil) {
            (slot, opened) := revealscript(sys, panes, files, windows, shown, notices, scriptfault);
            if (opened != "") {
                mdirevision = registersource(membership, mdirevision, slot, panes->Editor, families, draftnames, opened);
            }
            if (active != slot) {
                panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                active = slot;
                control = 0;
                shift = 0;
            }
            if (opened == "") {
                request.operation = desk->Select;
                request.window = active;
                view = deskcall(layout, request);
            }
            scriptfault = nil;
            refresh = 1;
        }
        if (terminaldirty && !pointing && !drawing) {
            terminaldirty = 0;
            refresh = 1;
        }
        if (debuganswer != nil && !pointing && !drawing) {
            debugwindows(panes, windows, debugpanes, debuganswer, paired);
            taskchanged := debugtaskid != debuganswer.taskid;
            if (paired && (taskchanged || debugtasks != debuganswer.tasks)) {
                debugtaskid = debuganswer.taskid;
                debugtasks = debuganswer.tasks;
                debugtaskdirty = 1;
            }
            if (paired && (debugpoints != debuganswer.points || debugpointpartial != debuganswer.pointpartial)) {
                debugpoints = debuganswer.points;
                debugpointpartial = debuganswer.pointpartial;
                debugpointdirty = 1;
            }
            watchslot := debugpanes[WatchPanel];
            if (paired && watchslot != 0 && windows[watchslot - 1] != nil) {
                watchreset = taskchanged || debuganswer.id == Idetools->DebugDetach || (debuganswer.status == debugger->Ok &&
                    (debuganswer.id == Idetools->DebugDis || debuganswer.id == Idetools->DebugFlash));
                watchout = debuganswer.watch;
                watchslotout = watchslot;
            }
            slot := 0;
            if (debuganswer.id == desk->Debugger || debuganswer.id == Idetools->DebugDis ||
                debuganswer.id == Idetools->DebugFlash) {
                slot = debugpanes[0];
            } else if (debuganswer.id == Idetools->DebugWatch) {
                slot = watchslot;
            }
            if (slot != 0 && active != slot && windows[active - 1] == debugorigin &&
                modal == 0 && closing == 0) {
                panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                active = slot;
                control = 0;
                shift = 0;
                request.operation = desk->Select;
                request.window = active;
                view = deskcall(layout, request);
            }
            if (debuganswer.status != debugger->Ok && debuganswer.id != 0) {
                panecall(windows[1], panes->SetText, sys->sprint("Debugger command failed (%d).", debuganswer.status), nil);
            }
            debuganswer = nil;
            refresh = 1;
        }
        if (!debugbusy && debugqueued != 0) {
            requestdebug(sys, debugger, session, debuganswers, debugqueued, debugqueuedpoint);
            debugqueued = 0;
            debugqueuedpoint = "";
            debugbusy = 1;
        }
        if (profileanswer != nil && !pointing && !drawing) {
            if (profileorigin != nil) {
                panel := ProfilePanel;
                title := "Debug: profile";
                if (profileanswer.id == Idetools->DebugTransport) {
                    panel = TransportPanel;
                    title = "Debug: StyxRPC";
                }
                slot := profilewindow(panes, windows, debugpanes[panel], title, profileanswer.profile);
                debugpanes[panel] = slot;
                if (slot != 0 && windows[active - 1] == profileorigin && active != slot &&
                    modal == 0 && closing == 0) {
                    panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    active = slot;
                    control = 0;
                    shift = 0;
                } else if (slot == 0) {
                    panecall(windows[1], panes->SetText, title + " needs a free window slot.", nil);
                }
            }
            profileanswer = nil;
            profileorigin = nil;
            profilepending = 0;
            refresh = 1;
        }
        if (refresh) {
            dirty = 0;
        }
        for (index = 0; index < len windows; index++) {
            if (!refresh || windows[index] == nil) {
                continue;
            }
            prior := shown[index];
            snapshot := panecall(windows[index], panes->Snapshot, snapshotmode, nil);
            shown[index] = snapshot;
            if (snapshot.kind == panes->Editor || snapshot.kind == panes->Vector) {
                family := sourcefamily(snapshot.kind, snapshot.path);
                if (snapshot.path == "" && families[index] != 0) {
                    family = families[index];
                }
                if (families[index] != family) {
                    classified := mdicall(membership, mdirevision, mdi->Reclassify, index + 1, family);
                    if (classified.status != mdi->Ok) {
                        raise "fail: source family update";
                    }
                    mdirevision = classified.revision;
                    families[index] = family;
                    request.operation = desk->SetContainer;
                    request.window = index + 1;
                    request.phase = classified.containers[index];
                    request.x = family;
                    view = deskcall(layout, request);
                }
            }
            dirty += snapshot.revision != snapshot.saved;
            request.operation = desk->Update;
            request.window = index + 1;
            request.title = caption(snapshot, index + 1);
            if (snapshot.path == "" && draftnames[index] != "") {
                request.title = draftnames[index];
                if (snapshot.revision != snapshot.saved) {
                    request.title = "* " + request.title;
                }
            }
            if (snapshot.kind == panes->Vector && snapshot.body != "") {
                request.title += " | " + snapshot.body;
                if (len request.title > desk->MaxCaption) {
                    request.title = request.title[:desk->MaxCaption];
                }
            }
            request.body = snapshot.body;
            if (snapshot.kind == panes->Vector) {
                request.body = ""; # The copied toolbar replaces the text-only legend.
            }
            request.caret = -1;
            request.anchor = -1;
            request.line = 0;
            if (snapshot.kind == panes->Editor || snapshot.kind == panes->Terminal) {
                request.line = snapshot.line;
                request.caret = snapshot.caret;
                request.anchor = snapshot.anchor;
            }
            # An unchanged pane needs no layout call or new scene geometry.
            # Для прежнего содержимого панели пересчитывать геометрию не нужно.
            if (paired && prior.kind == snapshot.kind && publishedtitles[index] == request.title &&
                (prior.body == request.body || snapshot.kind == panes->Vector) &&
                ((snapshot.kind != panes->Editor && snapshot.kind != panes->Terminal) ||
                 (prior.line == request.line && prior.caret == request.caret && prior.anchor == request.anchor))) {
                continue;
            }
            publishedtitles[index] = request.title;
            view = deskcall(layout, request);
        }
        refresh = 1;
        if (finished) {
            break;
        }
        if (view.focus != active) {
            request.operation = desk->Select;
            request.window = active;
            view = deskcall(layout, request);
        }
        if (buildsource != 0 && windows[buildsource - 1] == nil) {
            buildsource = 0;
            buildinclude = "";
        }
        if (shown[active - 1].kind == panes->Editor &&
            (buildinclude == "" || shown[active - 1].path != buildinclude)) {
            buildsource = active;
            buildinclude = "";
        }
        labels := recents->labels(recentpaths);
        if (labels != recentlabels) {
            if (paired) {
                send(codec, output, desk->ChromeLabels, 0, 0, 0, labels);
            } else {
                request.operation = desk->RecentLabels;
                request.body = labels;
                view = deskcall(layout, request);
            }
            recentlabels = labels;
        }
        if (focusbase != 0) {
            send(codec, output, desk->ChromeEvent, focusbase, view.ticket, active, "");
            publishedticket = view.ticket;
            focusbase = 0;
        } else if (viewportbase != 0) {
            send(codec, output, desk->ChromeEvent, viewportbase, view.ticket, 0, "");
            publishedticket = view.ticket;
            viewportbase = 0;
        } else if (dropbase != 0) {
            send(codec, output, desk->WindowPlaces, dropbase, view.ticket, dropack, "");
            publishedticket = view.ticket; # The client already placed these windows locally.
            dropbase = 0;
        } else if (pointercredit && !modal && !closing && !view.drawer && !palettebase &&
                   publishedticket == view.ticket) {
            send(codec, output, desk->InputAck, view.ticket, 0, 0, "");
        } else {
            if (!paired && (palettebase == 0 || paletteticket != view.ticket)) {
                request.operation = desk->View;
                view = deskcall(layout, request);
            }
            items := view.items;
            if (palettebase != 0 && paletteticket == view.ticket && modal == 0) {
                previous := tools->identity(tools->index(paletteprevious));
                current := tools->identity(tools->index(view.drawer));
                items = paletteitems(items, previous, current);
                send(codec, output, desk->PaletteView, palettebase, view.ticket, len items, "");
                senditems(codec, output, view.ticket, items);
                items = nil;
            } else {
                count := len items;
                if (modal != 0) {
                    count++;
                }
                send(codec, output, desk->BeginView, dropack, width, height,
                    codec->hexword(view.ticket) + codec->hexword(count) + codec->hexword(view.scroll) + codec->hexword(view.zoom) + codec->hexword(view.pan) + codec->hexword(view.reveal));
                if (paired) {
                    for (slot := 0; slot < len windows; slot++) {
                        if (windows[slot] != nil && (shown[slot].kind == panes->Editor ||
                            shown[slot].kind == panes->Terminal || shown[slot].kind == panes->Vector)) {
                            textmetadata(codec, output, view.ticket, slot + 1, windows[slot], textowners, textids,
                                shown[slot], active);
                        }
                    }
                }
            }
            palettebase = 0;
            transfers := 0;
            if (paired) {
                senditems(codec, output, view.ticket, items);
            }
            for (index = 0; index < len items; index++) {
                item := items[index];
                if (!paired) {
                    send(codec, output, desk->ItemView, view.ticket, item.id, 0, itemviewtext(codec, item));
                }
                if (paired && item.id >= 1 && item.id <= len windows && windows[item.id-1] != nil &&
                    len shown[item.id-1].parts != 0 &&
                    (shown[item.id-1].kind != panes->Vector || textloaded[item.id-1] != textids[item.id-1])) {
                    snapshot := shown[item.id-1];
                    bulk->publish(codec, output, view.ticket, item.id, snapshot.revision, snapshot.parts);
                    transfers++;
                }
            }
            if (modal != 0) {
                x := width - 416;
                if (x < 92) {
                    x = 92;
                }
                wide := width - Idetools->RightWidth - 24 - x;
                if (wide < 24) {
                    wide = 24;
                }
                first := field.caret - 120;
                if (first < 0) {
                    first = 0;
                }
                last := first + 200;
                if (last > len field.text) {
                    last = len field.text;
                }
                fieldtext := field.text[first:last];
                caret := field.caret - first;
                anchor := field.anchor - first;
                if (paired) {
                    filemode := 0;
                    if (modal == desk->OpenFile) {
                        filemode = 1;
                    } else if (modal == desk->SaveFile) {
                        filemode = 2;
                    }
                    initial := field.text;
                    if (filemode) {
                        initial = codec->hexword(fileticket) + initial;
                    }
                    send(codec, output, desk->FieldValue, view.ticket, field.caret + 65536 * filemode + 262144 * filetarget * (filemode != 0),
                         field.anchor, initial);
                    fieldtext = "";
                    caret = 0;
                    anchor = 0;
                }
                send(codec, output, desk->ItemView, view.ticket, 57, 0, codec->hexword(4) + codec->hexword(x)
                    + codec->hexword(240) + codec->hexword(wide) + codec->hexword(64)
                    + codec->hexword(3) + codec->hexword(caret) + codec->hexword(0)
                    + codec->hexword(anchor) + fieldtext);
            }
            for (index = 0; index < len items; index++) {
                id := items[index].id;
                if (id >= 1 && id <= len windows && windows[id-1] != nil) {
                    snapshot := shown[id-1];
                    if (snapshot.colors != "") {
                        send(codec, output, desk->ColorsView, view.ticket, id, snapshot.revision, snapshot.colors);
                    }
                    mark := snapshot.annotation;
                    if (paired && mark != nil) {
                        send(codec, output, desk->DiagnosticView, view.ticket, id, mark.line,
                            codec->hexword(mark.first) + codec->hexword(mark.last) + mark.note);
                    }
                }
            }
            for (index = 0; !paired && index < len windows; index++) {
                if (windows[index] == nil || len shown[index].parts == 0) {
                    continue;
                }
                if (senders[index] == nil) {
                    senders[index] = bulk->start(codec, host, index + 1, delivered);
                    if (senders[index] == nil) {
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
                send(codec, output, desk->VectorBegin, view.ticket, index + 1, extent,
                     codec->hexword(shown[index].revision) + codec->hexword(desk->VectorVersion));
                senders[index] <-= ref Idebulk->Job(view.ticket, parts, shown[index].ink);
                transfers++;
            }
            send(codec, output, desk->EndView, view.ticket, transfers, 0, "");
            publishedticket = view.ticket;
            # Keep one atomic scene publication. Encoding/fragment rendezvous belongs
            # to independent senders/brokers; other Dis owners and ports keep running.
            # Do not start a second scene or act on partially published hit geometry.
            for (index = 0; !paired && index < transfers; index++) {
                <-delivered;
            }
        }
        if (watchslotout != 0) {
            debugwatch(codec, output, watchslotout, watchreset, watchout);
            watchslotout = 0;
            watchout = nil;
        }
        if (debugpointdirty) {
            send(codec, output, desk->BreakpointView, debugpointpartial, 0, 0, debugpoints);
            debugpointdirty = 0;
        }
        if (debugtaskdirty) {
            send(codec, output, desk->DebugTaskView, 0, 0, 0, debugtaskid + "\n" + debugtasks);
            debugtaskdirty = 0;
        }
        event: ref Uibridge->Message;
        pointercredit = 0;
        stroke: ref PairedInk;
        viewchanged := 0;
        for (;;) {
            receivedinput := 0;
            # EN/RU: Keep the hit ticket until all stroke bytes arrive / сохранить билет до конца штриха.
            pendingnotices := notices;
            if (stroke != nil) {
                pendingnotices = parkednotices;
            }
            pendingfaults := parkedfaults;
            if (stroke == nil && !pointing && !drawing && !modal && !closing) {
                pendingfaults = scriptnotices;
            }
            pendingticks := quietticks;
            if (debugattached && !debugbusy && debuganswer == nil) {
                pendingticks = debugtick;
            }
            alt {
            <-pendingticks =>
                requestdebug(sys, debugger, session, debuganswers, 0, "");
                debugbusy = 1;
            sample := <-debuganswers =>
                debugbusy = 0;
                debugattached = sample.attached;
                if (sample.changed) {
                    debuganswer = ref sample;
                }
                if ((sample.changed || debugqueued != 0) && stroke == nil && !pointing && !drawing) {
                    viewchanged = 1;
                }
            job := <-textjobs =>
                textcommand(job, windows, textids, textloaded);
            raw := <-input =>
                (valid, decoded) := codec->decode(raw);
                if (!valid) {
                    raise "fail: desktop event envelope";
                }
                event = decoded;
                if (paired && event.kind == codec->Key && event.first >= 1 && event.first <= 4) {
                    control = (event.first - 1) & 1;
                    shift = (event.first - 1) >> 1;
                }
                if (paired && event.kind == codec->Request && event.code == desk->InkStroke) {
                    stroke = appendink(codec, event, view.ticket, stroke);
                    if (stroke != nil && stroke.used < len stroke.points) {
                        continue;
                    }
                } else {
                    stroke = nil;
                }
                # A modifier alone changes input state, not the displayed snapshot.
                # Модификатор сам по себе меняет состояние ввода, не показанный снимок.
                if (paired && !viewchanged && profileanswer == nil && debuganswer == nil && !pointing && !drawing &&
                    !closing && event.kind == codec->Key && event.flags >= 0 && event.flags <= 1 &&
                    (event.code == 16 || event.code == 17)) {
                    previous := view.ticket;
                    if (event.code == 17) {
                        control = event.flags;
                        if (!control) {
                            request.operation = desk->Cancel;
                            view = deskcall(layout, request);
                        }
                    } else {
                        shift = event.flags;
                    }
                    if (!modal) {
                        panecall(windows[active - 1], panes->Input, "", event);
                    }
                    if (previous != view.ticket) {
                        viewchanged = 1;
                        break;
                    }
                    send(codec, output, desk->InputAck, view.ticket, 0, 0, "");
                    continue;
                }
                receivedinput = 1;
            sample := <-profileanswers =>
                profileanswer = ref sample;
                if (stroke == nil && !pointing && !drawing) {
                    viewchanged = 1;
                }
            fault := <-pendingfaults =>
                scriptfault = fault;
                viewchanged = 1;
            id := <-terminalnotices =>
                if (id >= 1 && id <= len windows && windows[id - 1] != nil) {
                    if (paired && textowners[id - 1] == windows[id - 1] && textloaded[id - 1] != 0 &&
                        textloaded[id - 1] == textids[id - 1]) {
                        terminaloutput(codec, output, id, textids[id - 1], windows[id - 1]);
                        continue;
                    }
                    terminaldirty = 1;
                    if (stroke == nil && !pointing && !drawing) {
                        viewchanged = 1;
                    }
                }
            id := <-pendingnotices =>
                if (id < 1 || id > len windows || windows[id-1] == nil) {
                    continue;
                }
                fresh := panecall(windows[id-1], panes->Snapshot, "", nil);
                if (fresh.kind == panes->Vector && !sameparts(fresh.parts, shown[id-1].parts)) {
                    viewchanged = 1;
                    refresh = 1;
                    break;
                }
                if (fresh.revision != shown[id-1].revision || fresh.first != shown[id-1].first ||
                    fresh.body != shown[id-1].body || fresh.colors == "") {
                    continue;
                }
                # Paint-only publication keeps the completed geometry/input ticket.
                # It cannot acknowledge an outstanding keyboard edit or move a pane.
                shown[id-1].colors = fresh.colors;
                for (item := 0; item < len view.items; item++) {
                    if (view.items[item].id == id) {
                        send(codec, output, desk->ColorsView, view.ticket, id,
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
            continue;
        }
        if (paired && event.kind == codec->Request && event.code == desk->InkStroke) {
            if (stroke != nil && drawing == 0 && windows[stroke.slot-1] != nil && shown[stroke.slot-1].kind == panes->Vector &&
                shown[stroke.slot-1].revision == stroke.revision) {
                request.operation = desk->TextHit;
                request.ticket = event.flags;
                request.window = stroke.slot;
                request.x = stroke.x;
                request.y = stroke.y;
                admitted := deskcall(layout, request);
                if (admitted.status == desk->Ok) {
                    result := panecall(windows[stroke.slot-1], panes->DrawStroke, string stroke.points,
                        ref Uibridge->Message(codec->Request, 1, 0, stroke.revision,
                            (stroke.width == 11) + 2 * (stroke.width == 1), 0, ""));
                    if (result.status == Idecore->Ok) {
                        if (pointing != 0) {
                            panecall(windows[pointing-1], panes->CancelPointer, "", nil);
                            pointing = 0;
                        }
                        if (active != stroke.slot) {
                            panecall(windows[active-1], panes->Input, "",
                                ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                        }
                        active = stroke.slot;
                        request.operation = desk->Activate;
                        view = deskcall(layout, request);
                    }
                }
            }
            continue;
        }
        if ((event.kind == codec->Key && (event.flags < 0 || event.flags > 1 || event.code < 1 || event.code > 255)) ||
            (event.kind == codec->Focus && (event.flags < 0 || event.flags > 1))) {
            raise "fail: desktop input flags";
        }
        if (event.kind == codec->Request && event.code == desk->AnimationClock) {
            # Only presentation time advances; preserve document/gesture owners.
            continue;
        }
        if (paired && event.kind == codec->Request && event.code == desk->PaletteView &&
            event.flags == 0 && event.first == 0 && event.second == 0 && event.text == "") {
            # EN/RU: Reissue the complete view after a rejected palette / повторить полный снимок.
            refresh = 0;
            continue;
        }
        if (pointing != 0 && !(event.kind == codec->Request && event.code == desk->PointerEvent &&
                              len array of byte event.text == 32)) {
            panecall(windows[pointing - 1], panes->CancelPointer, "", nil);
            pointing = 0;
        }
        if (drawing != 0 && !(event.kind == codec->Request && event.code == desk->PointerEvent)) {
            if (event.kind == codec->Key && event.code == 27 && event.flags) {
                panecall(windows[drawing - 1], panes->CancelPointer, "", nil);
            } else {
                panecall(windows[drawing - 1], panes->Draw, "",
                    ref Uibridge->Message(codec->Request, 0, 3, shown[drawing - 1].revision,
                        drawx, drawy, ""));
            }
            drawing = 0;
        }
        action := 0;
        filecommand := active; # A shelf action can name a different acknowledged document.
        debugpoint := ""; # An explicit target from the editor worker, or the observed stop.
        openedworkspace := "";
        approved := 0; # Only an admitted click on the explicit discard control.
        if (paired && event.kind == codec->Request && event.code == desk->WorkspaceEdit && event.flags > 0) {
            (problem, oldpath, newpath) := chooseredit(sys, event.first, event.second, event.text);
            if (oldpath != "") {
                for (index := 0; index < len windows; index++) {
                    if (windows[index] != nil && (shown[index].kind == panes->Editor || shown[index].kind == panes->Vector)) {
                        (moved, destination) := chooserretarget(shown[index].path, oldpath, newpath);
                        if (moved) {
                            panecall(windows[index], panes->Relocate, destination, nil);
                        }
                    }
                }
                for (index = 0; index < len recentpaths; index++) {
                    (unused, destination) := chooserretarget(recentpaths[index], oldpath, newpath);
                    recentpaths[index] = destination;
                }
            }
            send(codec, output, desk->WorkspaceEdit, event.flags, problem != "", 0, problem);
            continue;
        }
        if (event.kind == codec->Request && event.code == host->Quit) {
            if (!dirty || event.flags == 1) {
                finished = 1;
                continue;
            }
            closing = 0;
            request.operation = desk->Tool;
            request.window = desk->Quit;
            view = deskcall(layout, request);
            panecall(windows[1], panes->SetText, "Unsaved editors remain open. Save them, or explicitly execute Quit to discard.", nil);
            continue;
        }
        if (event.kind == codec->Request && event.code == desk->ResizeEvent && event.flags == view.ticket) {
            request.operation = desk->Resize;
            request.x = event.first;
            request.y = event.second;
            view = deskcall(layout, request);
            if (view.status == desk->Ok) {
                width = event.first;
                height = event.second;
            }
            continue;
        }
        if (event.kind == codec->Key && event.code == 17) {
            control = event.flags;
            if (!control) {
                request.operation = desk->Cancel;
                view = deskcall(layout, request);
            }
        }
        if (event.kind == codec->Key && event.code == 16) {
            shift = event.flags;
        }
        if (event.kind == codec->Focus && !event.flags) {
            control = 0;
            shift = 0;
            request.operation = desk->Cancel;
            view = deskcall(layout, request);
        }
        if (paired && event.kind == codec->Request && event.code == desk->WindowPlaces) {
            if (event.first != 0 || event.second != 0 || event.flags != 0 || event.text != "") {
                (ack, mirrored, stretched) := windowplaces(codec, layout, view, event, modal != 0 || closing != 0, dropack);
                dropack = ack;
                view = mirrored;
                dropbase = event.flags * !stretched;
            }
            refresh = 0;
            if (view.focus != active) {
                panecall(windows[active-1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                active = view.focus;
                control = 0;
                shift = 0;
            }
            continue;
        }
        if (paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
            event.first == desk->ChromeOpen && !modal && !closing && len event.text <= 256) {
            openedworkspace = event.text;
        }
        stablefile := 0;
        stabledebug := 0;
        namedtask := event.first == desk->ChromeTool && event.second == Idetools->DebugTaskSelect &&
            event.text != "" && len event.text <= 20;
        if (paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
            event.first == desk->ChromeTool) {
            if (event.second == desk->SaveFile || event.second == Idetools->SaveAs) {
                stablefile = shelffiletarget(codec, event.text, windows, textids);
            } else if ((event.second == Idetools->DebugBreak || event.second == Idetools->DebugClear) &&
                len event.text == 24 && len (array of byte event.text) == 24) {
                stabledebug = shelffiletarget(codec, event.text[:16], windows, textids);
                (validline, line) := codec->parseword(array of byte event.text, 16);
                if (stabledebug != 0 && validline && line > 0) {
                    source := panecall(windows[stabledebug - 1], panes->Snapshot, "", nil);
                    if (source.path != "") {
                        debugpoint = "line " + string line + " " + source.path;
                    }
                }
            }
        }
        if (paired && event.kind == codec->Request && event.code == desk->ChromeEvent &&
            (event.flags == view.ticket || stablefile != 0 || debugpoint != "" || namedtask) && !modal && !closing) {
            if (event.first == desk->ChromeViewport && len event.text == 8) {
                (valid, pan) := codec->parseword(array of byte event.text, 0);
                if (valid && pan >= -4096 && pan <= 4096 && event.second >= 0 && event.second <= 26000) {
                    request.operation = desk->PlaceViewport;
                    request.ticket = view.ticket;
                    request.x = pan;
                    request.y = event.second;
                    view = deskcall(layout, request);
                    viewportbase = event.flags;
                    refresh = 0;
                    continue;
                }
            }
            if (event.first == desk->ChromeResize && len array of byte event.text == 32) {
                view = windowresize(codec, layout, view, event);
                if (view.focus != active) {
                    panecall(windows[active-1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    active = view.focus;
                    control = 0;
                    shift = 0;
                }
                refresh = 0;
                continue;
            }
            if (event.first == desk->ChromeFocus && event.text == "" &&
                event.second >= 1 && event.second <= len windows && windows[event.second - 1] != nil) {
                request.operation = desk->Activate;
                request.window = event.second;
                view = deskcall(layout, request);
                if (view.status == desk->Ok) {
                    if (view.focus != active) {
                        panecall(windows[active-1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    }
                    active = view.focus;
                    control = 0;
                    shift = 0;
                    focusbase = event.flags;
                    refresh = 0;
                    continue;
                }
            }
            if ((event.first == desk->ChromeSelect && event.text == "") ||
                (event.first == desk->ChromeMaximize && (event.text == "0" || event.text == "1"))) {
                request.operation = desk->Select;
                if (event.first == desk->ChromeMaximize) {
                    request.operation = desk->MaximizeWindow;
                }
                request.ticket = view.ticket;
                request.window = event.second;
                request.x = int event.text;
                view = deskcall(layout, request);
                if (view.status == desk->Ok && view.focus != active) {
                    panecall(windows[active-1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    active = view.focus;
                    control = 0;
                    shift = 0;
                }
                refresh = 0;
                continue;
            }
            filetool := event.second == desk->OpenFile || event.second == desk->SaveFile || event.second == Idetools->SaveAs;
            shelftarget := int event.text;
            namedfile := filetool && shelftarget >= 1 && shelftarget <= len windows &&
                event.text == string shelftarget && windows[shelftarget - 1] != nil;
            if (event.first == desk->ChromeTool && (event.text == "" || namedfile || namedtask || stablefile != 0 || debugpoint != "") &&
                ((event.second >= desk->OpenFile && event.second <= desk->MaxNorm) ||
                 (event.second >= desk->CopySelection && event.second <= desk->DetachEditor) ||
                 (event.second >= Idetools->Undo && event.second < Idetools->Recent + 4) ||
                 (event.second >= Idetools->DebugFlash && event.second <= Idetools->BuildTerminal) ||
                 event.second == Idetools->DebugWatch || event.second == Idetools->DebugTransport || namedtask)) {
                action = event.second;
                if (namedtask) {
                    debugpoint = event.text;
                }
                if (stablefile != 0) {
                    filecommand = stablefile;
                } else if (namedfile) {
                    filecommand = shelftarget;
                }
                if (action == desk->ShowAll || action == desk->MaxNorm || action == desk->Help) {
                    request.operation = desk->ChromeAction;
                    request.window = action;
                    request.ticket = view.ticket;
                    view = deskcall(layout, request);
                    if (view.focus != active) {
                        panecall(windows[active-1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                        active = view.focus;
                        control = 0;
                        shift = 0;
                    }
                    refresh = 0;
                    continue;
                }
            }
        }
        if (closing != 0) {
            # Only explicit close/cancel controls may resolve this decision.
            # No keyboard edit, focus switch or new file may alter its target.
            if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
                closing = 0;
                request.operation = desk->Tool;
                request.window = 0;
                view = deskcall(layout, request);
                continue;
            }
            left := width - 424;
            if (left < 84) {
                left = 84;
            }
            if (event.kind != codec->Request || event.code != desk->PointerEvent ||
                event.first < left + 8 || event.first >= width - Idetools->RightWidth - 16 ||
                !((event.second >= 320 && event.second < 356) ||
                  (event.second >= 364 && event.second < 400))) {
                continue;
            }
        }
        if (modal != 0) {
            # EN/RU: Validate the complete edit once, on Enter / Проверить всё поле один раз при Enter.
            if (paired && event.kind == codec->Request && event.code == desk->FieldValue) {
                ticket := view.ticket;
                choosing := modal == desk->OpenFile || modal == desk->SaveFile;
                if (choosing) {
                    ticket = fileticket;
                }
                if (event.flags != ticket || event.first != 0 || event.second != 0) {
                    continue;
                }
                if (fields->set(field, event.text, 0) != fields->Ok) {
                    if (choosing) {
                        send(codec, output, desk->FileFieldRefused, fileticket, 0, 0, "Invalid workspace path.");
                    }
                    continue;
                }
                event = ref Uibridge->Message(codec->Key, 0, 13, 1, 0, 0, "");
            }
            if (event.kind == codec->Key && event.flags == 1 && event.code == 27) {
                modal = 0;
                request.operation = desk->Tool;
                request.window = 0;
                view = deskcall(layout, request);
            } else if (event.kind == codec->Key && event.flags == 1 && event.code == 13) {
                if (modal == Idetools->Find || modal == Idetools->Replace) {
                    if (modal == Idetools->Replace && !replacing) {
                        if (field.text != "") {
                            searchtext = field.text;
                            replacing = 1;
                            fields->set(field, "", 0);
                        }
                        continue;
                    }
                    needle := field.text;
                    replacement := "";
                    operation := panes->FindText;
                    if (modal == Idetools->Replace) {
                        operation = panes->ReplaceText;
                        needle = searchtext;
                        replacement = field.text;
                    }
                    if (textloaded[active - 1] != 0 && textloaded[active - 1] == textids[active - 1]) {
                        send(codec, output, desk->SourceSearch, view.ticket, active,
                            operation == panes->ReplaceText, needle + "\n" + replacement);
                    } else {
                        current := panecall(windows[active - 1], panes->Snapshot, "", nil);
                        result := panecall(windows[active - 1], operation, needle,
                            ref Uibridge->Message(codec->Request, 0, 0, current.revision, 0, 0, replacement));
                        panecall(windows[1], panes->SetText, "Search status=" + string result.status, nil);
                    }
                    modal = 0;
                    replacing = 0;
                    request.operation = desk->Tool;
                    request.window = 0;
                    view = deskcall(layout, request);
                    continue;
                }
                operation := panes->Open;
                if (modal == desk->SaveFile) {
                    operation = panes->Save;
                }
                result := panecall(windows[filetarget - 1], operation, field.text, nil);
                panecall(windows[1], panes->SetText, "File status=" + string result.status + " " + result.path, nil);
                if (result.status == Idecore->Ok) {
                    recentpaths = recents->remember(recentpaths, result.path);
                    modal = 0;
                    request.operation = desk->Tool;
                    request.window = 0;
                    view = deskcall(layout, request);
                } else if (paired) {
                    send(codec, output, desk->FileFieldRefused, fileticket, result.status, 0,
                        "Could not access this file.");
                }
            } else {
                fields->apply(policy, field, event, control, shift);
            }
            continue;
        }
        if (event.kind == codec->Request && event.code == desk->PointerEvent && (len array of byte event.text == 32 || len array of byte event.text == 40)) {
            (phaseok, phase) := codec->parseword(array of byte event.text, 0);
            (codeok, code) := codec->parseword(array of byte event.text, 8);
            (hitok, hit) := codec->parseword(array of byte event.text, 16);
            (offsetok, offset) := codec->parseword(array of byte event.text, 24);
            offset = signedoffset(offset);
            if (len array of byte event.text == 40 && ((phase != 1 && phase != 3) || code != 1 ||
                (phase == 3 && (hit != drawing || drawing == 0)))) {
                continue;
            }
            if (phaseok && codeok && hitok && offsetok && paired && code == desk->PalettePress &&
                phase == 1 && len array of byte event.text == 32) {
                previous := view.ticket;
                previousdrawer := view.drawer;
                request.operation = desk->Pointer;
                request.ticket = event.flags;
                request.x = event.first;
                request.y = event.second;
                request.phase = desk->PalettePhase;
                view = deskcall(layout, request);
                if (view.status == desk->Ok && view.ticket != previous && event.flags == previous &&
                    (previousdrawer == 0 || tools->palette(previousdrawer)) &&
                    (view.drawer == 0 || tools->palette(view.drawer))) {
                    palettebase = previous;
                    paletteticket = view.ticket;
                    paletteprevious = previousdrawer;
                }
                refresh = 0; # A palette changes no pane owners or snapshots.
                continue;
            }
            if (phaseok && codeok && hitok && offsetok && (code == 1 || code == 4 || code == 5 || code == 6 || code == 7 || code == 8 || code == 9 || code == 10 || code == 12 || code == desk->ContactCancel)) {
                if (code == 12 && event.flags == view.ticket && hit >= 1 && hit <= len windows &&
                    windows[hit-1] != nil && shown[hit-1].kind == panes->Vector && offset == -21) {
                    if (paired) {
                        request.operation = desk->PaneHit;
                        request.ticket = event.flags;
                        request.window = hit;
                        request.x = event.first;
                        request.y = event.second;
                        admitted := deskcall(layout, request);
                        if (admitted.status != desk->Ok) {
                            continue;
                        }
                    }
                    panecall(windows[hit-1],panes->VectorControl,"",
                        ref Uibridge->Message(codec->Request,0,23,shown[hit-1].revision,0,0,""));
                    continue;
                }
                if ((code == 4 || code == 5 || code == 8 || code == 9) && event.flags == view.ticket && hit >= 1 &&
                    hit <= len windows && windows[hit-1] != nil && offset >= 0 && offset <= 601600 &&
                    shown[hit-1].kind == panes->Vector) {
                    command := 21;
                    if (code == 5 || code == 9) {
                        command = 22;
                    }
                    panecall(windows[hit-1],panes->VectorControl,"",
                        ref Uibridge->Message(codec->Request,0,command,shown[hit-1].revision,
                            offset % 1001,offset / 1001,""));
                    continue;
                }
                if (code == desk->ContactCancel) {
                    if (pointing != 0) {
                        panecall(windows[pointing-1], panes->CancelPointer, "", nil);
                        pointing = 0;
                    }
                    if (drawing != 0) {
                        panecall(windows[drawing-1], panes->CancelPointer, "", nil);
                        drawing = 0;
                    }
                    request.operation = desk->Cancel;
                    view = deskcall(layout, request);
                    continue;
                }
                if (drawing != 0 && code != 1) {
                    panecall(windows[drawing-1], panes->CancelPointer, "", nil);
                    drawing = 0;
                }
                if (code == 1 && hit >= 1 && hit <= len windows && windows[hit-1] != nil &&
                    shown[hit-1].kind == panes->Vector && pointing != 0) {
                    panecall(windows[pointing-1], panes->CancelPointer, "", nil);
                    pointing = 0;
                }
                if (code == 1 && (drawing != 0 || (hit >= 1 && hit <= len windows &&
                    windows[hit-1] != nil && shown[hit-1].kind == panes->Vector))) {
                    if (event.flags != view.ticket || hit < 1 || hit > len windows ||
                        windows[hit-1] == nil || shown[hit-1].kind != panes->Vector ||
                        offset < -33 || offset == -1 || offset > 601600 || (drawing != 0 && drawing != hit)) {
                        if (drawing != 0) {
                            panecall(windows[drawing-1], panes->CancelPointer, "", nil);
                            drawing = 0;
                        }
                        continue;
                    }
                    request.operation = desk->TextHit;
                    if (paired && offset == -21) {
                        request.operation = desk->PaneHit;
                    }
                    request.ticket = event.flags;
                    request.window = hit;
                    request.x = event.first;
                    request.y = event.second;
                    admitted := view;
                    if (phase == 1) {
                        admitted = deskcall(layout, request);
                    }
                    if (admitted.status != desk->Ok || (phase != 1 && drawing != hit)) {
                        continue;
                    }
                    if (offset < -1) {
                        if (drawing != 0) {
                            panecall(windows[drawing-1], panes->CancelPointer, "", nil);
                            drawing = 0;
                            continue;
                        }
                        if (phase == 1) {
                            if (active != hit) {
                                panecall(windows[active-1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                            }
                            active = hit;
                            request.operation = desk->Activate;
                            view = deskcall(layout, request);
                            panecall(windows[hit-1], panes->VectorControl, "",
                                ref Uibridge->Message(codec->Request, 0, -offset - 1, shown[hit-1].revision, 0, 0, ""));
                        }
                        continue;
                    }
                    if (phase == 1) {
                        if (active != hit) {
                            panecall(windows[active-1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                        }
                        active = hit;
                        drawing = hit;
                        request.operation = desk->Activate;
                        view = deskcall(layout, request);
                    }
                    drawx = offset % 1001;
                    drawy = offset / 1001;
                    result := panecall(windows[hit-1], panes->Draw, "",
                        ref Uibridge->Message(codec->Request, event.id, phase, shown[hit-1].revision,
                            offset % 1001, offset / 1001, event.text[32:]));
                    if (phase == 1 && len array of byte event.text == 40) {
                        (tokenok, token) := codec->parseword(array of byte event.text, 32);
                        if (tokenok) {
                            host->inkadmit(token, result.status == Idecore->Ok);
                        }
                    }
                    if (phase == 3 || result.status != Idecore->Ok) {
                        panecall(windows[hit-1], panes->CancelPointer, "", nil);
                        drawing = 0;
                    }
                    continue;
                }
                request.ticket = event.flags;
                request.operation = desk->Pointer;
                request.x = event.first;
                request.y = event.second;
                request.phase = phase;
                if (code == 6 || code == 7) {
                    request.phase += 4 * (code - 4);
                }
                if (code == 8 || code == 9 || code == 10) {
                    request.phase = code - 4;
                }
                if (code == 4 || code == 5) {
                    # Native same-direction bursts carry2..16 packet steps in
                    # private phases18..32. Legacy pointer phases0..3 stay one.
                    steps := 1;
                    if (phase >= 18 && phase <= 32) {
                        steps = phase - 16;
                    } else if (phase < 0 || phase > 3) {
                        continue;
                    }
                    request.operation = desk->Scroll;
                    request.y = event.second;
                    if (event.first < 80 || event.first >= width - Idetools->RightWidth) {
                        request.operation = desk->RailScroll;
                        request.window = 2;
                        if (event.first >= width - Idetools->RightWidth) {
                            request.window = 3;
                        }
                    }
                    request.x = steps * 120;
                    if (code == 4) {
                        request.x = -steps * 120;
                    }
                }
                if (phase == 2 && pointing == 0 && (code == 1 || code == 6 || code == 7)) {
                    refresh = 0;
                }
                previousdrawer := view.drawer;
                view = deskcall(layout, request);
                action = view.action;
                pointercredit = paired && code == 1 && phase >= 1 && phase <= 3 &&
                    view.status == desk->Ok && action == 0 && len array of byte event.text == 32;
                left := width - 424;
                if (left < 84) {
                    left = 84;
                }
                approved = action == desk->CloseEditor && previousdrawer == desk->CloseEditor &&
                    phase == 1 && code == 1 && event.first >= left + 8 && event.first < width - Idetools->RightWidth - 16 &&
                    event.second >= 320 && event.second < 356;
                # Native glyph geometry proposes an offset. Layout independently
                # admits its pane, and that pane checks the shown source revision.
                placed := 0;
                if (view.status == desk->Ok && code == 1 && hit >= 1 && hit <= len windows &&
                    windows[hit - 1] != nil && shown[hit - 1].kind == panes->Editor && closing == 0) {
                    prefix := len caption(shown[hit - 1], hit) + 1;
                    if (offset >= prefix && offset <= prefix + len shown[hit - 1].body &&
                        (phase == 1 || pointing == hit)) {
                        request.operation = desk->TextHit;
                        request.ticket = view.ticket;
                        request.window = hit;
                        admitted := deskcall(layout, request);
                        if (admitted.status == desk->Ok) {
                            extend := shift;
                            if (phase == 1) {
                                if (active != hit) {
                                    panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                                    active = hit;
                                    control = 0;
                                    shift = 0;
                                }
                                request.operation = desk->Activate;
                                request.window = hit;
                                view = deskcall(layout, request);
                                pointing = hit;
                            }
                            result := panecall(windows[hit - 1], panes->Place, "",
                                ref Uibridge->Message(codec->Request, 0, phase, shown[hit - 1].revision,
                                    shown[hit - 1].first + offset - prefix, extend, ""));
                            placed = result.status == Idecore->Ok;
                        }
                    }
                }
                if (pointing != 0 && (!placed || phase == 3 || code != 1)) {
                    panecall(windows[pointing - 1], panes->CancelPointer, "", nil);
                    pointing = 0;
                }
                if (placed) {
                    continue;
                }
                if (action == desk->Focus) {
                    panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    active = view.focus;
                    control = 0;
                    shift = 0;
                    continue;
                }
            } else if (pointing != 0) {
                panecall(windows[pointing - 1], panes->CancelPointer, "", nil);
                pointing = 0;
            }
        } else if (event.kind == codec->Key && event.flags == 1) {
            if (event.code == 112) {
                panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                active = 3;
                control = 0;
                shift = 0;
                request.operation = desk->Tool;
                request.window = desk->Help;
                view = deskcall(layout, request);
                continue;
            }
            if (event.code == 27) {
                request.operation = desk->Tool;
                request.window = 0;
                view = deskcall(layout, request);
                continue;
            }
            if (event.code == 118) {
                action = desk->Compile;
            } else if (control && event.code == 83) {
                action = desk->SaveFile;
            } else if (control && event.code == 70) {
                action = Idetools->Find;
            } else if (control && event.code == 72) {
                action = Idetools->Replace;
            } else if (control && event.code == 79) {
                action = desk->OpenFile;
            } else if (control && event.code == 78) {
                action = desk->NewEditor;
                if (shift) {
                    action = desk->VectorEditor;
                }
            } else if (control && event.code == 71) {
                action = desk->GroupEditor;
            } else if (control && event.code == 68 && shown[active - 1].kind != panes->Terminal) {
                action = desk->DetachEditor;
            } else if (control && event.code == 67) {
                action = desk->CopySelection;
            } else if (control && event.code == 88) {
                action = desk->CutSelection;
            } else if (control && event.code == 86) {
                action = desk->PasteSelection;
            } else if (control && event.code == 87) {
                action = desk->CloseEditor;
            } else if (event.code == 119) {
                action = Idetools->BuildDiagnostic;
            }
        }
        if (paired && action >= Idetools->Recent && action < Idetools->Recent + 4) {
            openedworkspace = recentpaths[action - Idetools->Recent];
        }
        if (openedworkspace != "") {
            (selected, created, problem) := openworkspacefile(sys, panes, files, windows, shown, notices, openedworkspace, active);
            if (selected != 0) {
                if (created) {
                    mdirevision = registersource(membership, mdirevision, selected, workspacekind(openedworkspace),
                        families, draftnames, openedworkspace);
                }
                if (selected != active) {
                    panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    active = selected;
                    control = 0;
                    shift = 0;
                }
                recentpaths = recents->remember(recentpaths, openedworkspace);
            } else {
                panecall(windows[1], panes->SetText, problem, nil);
            }
        } else if (action >= Idetools->Recent && action < Idetools->Recent + 4) {
            slot := action - Idetools->Recent;
            if (recentpaths[slot] != "") {
                result := panecall(windows[active - 1], panes->Open, recentpaths[slot], nil);
                panecall(windows[1], panes->SetText, "Recent Open status=" + string result.status, nil);
                if (result.status == Idecore->Ok) {
                    recentpaths = recents->remember(recentpaths, result.path);
                }
            } else {
                panecall(windows[1], panes->SetText, "No recent file in this session slot.", nil);
            }
        } else if (action == Idetools->Undo || action == Idetools->Redo) {
            key := 90;
            if (action == Idetools->Redo) {
                key = 89;
            }
            panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
            panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Key, 0, 17, 1, 0, 0, ""));
            panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Key, 0, key, 1, 0, 0, ""));
            panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Key, 0, key, 0, 0, 0, ""));
            panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Key, 0, 17, 0, 0, 0, ""));
            control = 0;
            shift = 0;
        } else if (action == Idetools->Find || action == Idetools->Replace) {
            current := panecall(windows[active - 1], panes->Snapshot, "", nil);
            if (current.kind == panes->Editor) {
                modal = action;
                replacing = 0;
                field = fields->create();
                request.operation = desk->Tool;
                request.window = action;
                view = deskcall(layout, request);
            }
        } else if (action == desk->CopySelection || action == desk->CutSelection || action == desk->PasteSelection) {
            current := panecall(windows[active - 1], panes->Snapshot, "", nil);
            if (current.kind != panes->Editor && current.kind != panes->Vector) {
                panecall(windows[1], panes->SetText, "Session clipboard: select a source or vector editor first.", nil);
            } else {
                stored := clipcall(clipboard, clips->Get, 0, "");
                status := current.status;
                note := "";
                if (action == desk->PasteSelection) {
                    copied := panecall(windows[active - 1], panes->PasteSelection, stored.text,
                        ref Uibridge->Message(codec->Request, 0, 0, current.revision,
                                             current.rangefirst, current.rangelast, ""));
                    status = copied.status;
                    if (stored.text == "") {
                        note = "Session clipboard: empty; source kept unchanged.";
                    }
                } else {
                    exported := panecall(windows[active - 1], panes->ExportSelection, "", nil);
                    status = exported.status;
                    if (exported.rangefirst == exported.rangelast) {
                        note = "Session clipboard: no selection; previous value kept.";
                    }
                    if (status == Idecore->Ok && exported.rangefirst != exported.rangelast) {
                        stored = clipcall(clipboard, clips->Put, stored.generation, exported.transfer);
                        status = stored.status;
                        if (stored.status == clips->Ok && action == desk->CutSelection) {
                            cut := panecall(windows[active - 1], panes->CutSelection, "",
                                ref Uibridge->Message(codec->Request, 0, 0, exported.revision,
                                                     exported.rangefirst, exported.rangelast, ""));
                            status = cut.status;
                        }
                    }
                }
                if (status != 0) {
                    note = "Session clipboard: command rejected; no source edit. Requires a fresh selection, valid Unicode and at most 64 KiB.";
                } else if (note == "") {
                    verb := "Copied";
                    if (action == desk->CutSelection) {
                        verb = "Cut";
                    }
                    if (action == desk->PasteSelection) {
                        verb = "Pasted";
                    }
                    note = "Session clipboard: " + verb + " " + string stored.bytes + " bytes inside this IDE.";
                }
                panecall(windows[1], panes->SetText, note, nil);
            }
        } else if (action == desk->CancelClose) {
            closing = 0;
        } else if (action == desk->CloseEditor) {
            # A title button may target an inactive window. Change focus only
            # after layout admission and preserve every other document owner.
            if (view.focus != active) {
                panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                active = view.focus;
            }
            current := panecall(windows[active - 1], panes->Snapshot, "", nil);
            if (current.kind != panes->Editor && current.kind != panes->Vector &&
                current.kind != panes->Debugger && current.kind != panes->Terminal) {
                panecall(windows[1], panes->SetText, "Help and build console stay open. Select an editor to close.", nil);
            } else if (current.revision != current.saved && closing == 0 && !approved) {
                closing = active;
                panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                request.operation = desk->Tool;
                request.window = desk->CloseEditor;
                view = deskcall(layout, request);
            } else {
                if (current.kind == panes->Editor || current.kind == panes->Vector) {
                    before := mdicall(membership, mdirevision, mdi->Snapshot, 0, 0);
                    oldcontainer := before.containers[active - 1];
                    removed := mdicall(membership, mdirevision, mdi->Remove, active, 0);
                    if (removed.status != mdi->Ok) {
                        raise "fail: MDI document retirement";
                    }
                    mdirevision = removed.revision;
                    if (oldcontainer != 0) {
                        remaining := 0;
                        for (member := 0; member < mdi->Limit; member++) {
                            remaining += removed.containers[member] == oldcontainer;
                        }
                        if (!remaining) {
                            dissolved := mdigroupcall(membership, mdirevision, mdi->Dissolve, 0, oldcontainer, 0);
                            mdirevision = dissolved.revision;
                        }
                    }
                }
                # Consume the terminal acknowledgement before reusing the slot.
                panecall(windows[active - 1], panes->Shutdown, "", nil);
                windows[active - 1] = nil;
                shown[active - 1].kind = 0;
                if (debugpanes[ProfilePanel] == active) {
                    profileorigin = nil;
                }
                for (panel := 0; panel < len debugpanes; panel++) {
                    if (debugpanes[panel] == active) {
                        debugpanes[panel] = 0;
                    }
                }
                request.operation = desk->Remove;
                request.window = active;
                view = deskcall(layout, request);
                active = view.focus;
                closing = 0;
            }
            control = 0;
            shift = 0;
        } else if (action == desk->OpenFile || action == desk->SaveFile || action == Idetools->SaveAs) {
            current := panecall(windows[filecommand - 1], panes->Snapshot, "", nil);
            if (current.kind == panes->Editor || current.kind == panes->Vector) {
                if (action == desk->SaveFile && current.path != "" && !shift) {
                    result := panecall(windows[filecommand - 1], panes->Save, "", nil);
                    panecall(windows[1], panes->SetText, "Save status=" + string result.status, nil);
                    if (result.status == Idecore->Ok) {
                        recentpaths = recents->remember(recentpaths, result.path);
                    }
                } else {
                    modal = action;
                    filetarget = filecommand;
                    if (action == Idetools->SaveAs) {
                        modal = desk->SaveFile;
                    }
                    panecall(windows[filecommand - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    field = fields->create();
                    destination := current.path;
                    if (destination == "") {
                        destination = draftnames[filecommand - 1];
                    }
                    fields->set(field, destination, 1);
                    request.operation = desk->Tool;
                    request.window = modal;
                    view = deskcall(layout, request);
                    fileticket = view.ticket;
                }
            }
        } else if (action == desk->GroupEditor || action == desk->DetachEditor) {
            current := panecall(windows[active - 1], panes->Snapshot, "", nil);
            if (current.kind == panes->Editor || current.kind == panes->Vector) {
                family := families[active - 1];
                before := mdicall(membership, mdirevision, mdi->Snapshot, 0, 0);
                target := 0;
                if (action == desk->GroupEditor) {
                    if (!shift) {
                        for (group := 0; group < mdi->Limit; group++) {
                            if (before.tools[group] == family) {
                                target = group + 1;
                                break;
                            }
                        }
                    }
                    if (target == 0) {
                        for (group := 0; group < mdi->Limit; group++) {
                            if (before.tools[group] == 0) {
                                target = group + 1;
                                break;
                            }
                        }
                        if (target != 0) {
                            made := mdigroupcall(membership, mdirevision, mdi->Create, 0, target, family);
                            if (made.status != mdi->Ok) {
                                raise "fail: MDI container creation";
                            }
                            mdirevision = made.revision;
                        }
                    }
                }
                if (action == desk->DetachEditor || target != 0) {
                    operation := mdi->Join;
                    if (target == 0) {
                        operation = mdi->Leave;
                    }
                    changed := mdigroupcall(membership, mdirevision, operation, active, target, 0);
                    if (changed.status != mdi->Ok) {
                        raise "fail: MDI membership change";
                    }
                    mdirevision = changed.revision;
                    request.operation = desk->SetContainer;
                    request.window = active;
                    request.phase = target;
                    request.x = family;
                    view = deskcall(layout, request);
                    if (view.status != desk->Ok) {
                        raise "fail: MDI presentation change";
                    }
                    request.operation = desk->Select;
                    request.window = active;
                    view = deskcall(layout, request);
                    old := before.containers[active - 1];
                    if (old != 0 && old != target) {
                        used := 0;
                        for (document := 0; document < mdi->Limit; document++) {
                            used += changed.containers[document] == old;
                        }
                        if (!used) {
                            dissolved := mdigroupcall(membership, mdirevision, mdi->Dissolve, 0, old, 0);
                            mdirevision = dissolved.revision;
                        }
                    }
                } else {
                    panecall(windows[1], panes->SetText, "MDI container limit reached; document kept unchanged.", nil);
                }
            } else {
                panecall(windows[1], panes->SetText, "MDI/SDI applies to source and graphics documents; debugger panels stay independent.", nil);
            }
        } else if (action == Idetools->DebugProfile || action == Idetools->DebugTransport) {
            if (!profilepending) {
                profilepending = 1;
                profileorigin = windows[active - 1];
                requestprofile(debugger, session, profileanswers, paired, action);
            }
        } else if (action == desk->Debugger || action == Idetools->DebugWatch || action == Idetools->DebugTaskSelect ||
            (action >= Idetools->DebugFlash && action <= Idetools->DebugDetach)) {
            if (debugqueued == 0) {
                debugorigin = windows[active - 1];
                debugqueued = action;
                debugqueuedpoint = debugpoint;
            }
        } else if (action == desk->NewEditor || action == desk->VectorEditor || (action >= Idetools->NewLimbo && action <= Idetools->NewAS3)) {
            created := 0;
            for (index = 0; index < len windows; index++) {
                if (windows[index] == nil) {
                    kind := panes->Editor;
                    if (action == desk->VectorEditor) {
                        kind = panes->Vector;
                    }
                    owner := panes->startnotified(kind, "", "", notices, index + 1);
                    if (owner == nil) {
                        panecall(windows[1], panes->SetText, "Cannot start an editor owner.", nil);
                        break;
                    }
                    family := sourcefamily(kind, "");
                    draftnames[index] = "";
                    if (action >= Idetools->NewLimbo && action <= Idetools->NewAS3) {
                        suffix := array[] of {".b", ".as1", ".as2", ".as3"};
                        draftnames[index] = "Untitled" + string (index + 1) + suffix[action - Idetools->NewLimbo];
                        if (action != Idetools->NewLimbo) {
                            family = 3;
                        }
                    }
                    families[index] = family;
                    registered := mdicall(membership, mdirevision, mdi->Register, index + 1, family);
                    if (registered.status != mdi->Ok) {
                        raise "fail: new MDI registration";
                    }
                    mdirevision = registered.revision;
                    windows[index] = owner;
                    created = 1;
                    panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    active = index + 1;
                    control = 0;
                    shift = 0;
                    break;
                }
            }
            if (!created && index == len windows) {
                panecall(windows[1], panes->SetText, "Desktop window limit reached (8).", nil);
            }
        } else if (action == desk->Compile || (action >= Idetools->BuildDiagnostic && action <= Idetools->BuildTerminal)) {
            source := buildsource;
            if (shown[active - 1].kind == panes->Vector) {
                source = 0;
            }
            selected := 0;
            if (action == Idetools->BuildTerminal) {
                selected = shellwindow(panes, windows, shown, terminalnotices);
            } else {
                (target, opened) := buildcommand(sys, panes, files, windows, shown, notices, source, action);
                selected = target;
                if (opened != "") {
                    mdirevision = registersource(membership, mdirevision, selected, panes->Editor, families, draftnames, opened);
                    buildinclude = opened;
                } else if (selected != 0 && selected != source && shown[selected - 1].kind == panes->Editor) {
                    buildinclude = shown[selected - 1].path;
                }
            }
            if (selected) {
                if (active != selected) {
                    panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
                    control = 0;
                    shift = 0;
                }
                active = selected;
                if (shown[active - 1].kind != 0) {
                    request.operation = desk->Select;
                    request.window = active;
                    view = deskcall(layout, request);
                    if (view.status == desk->Ok) {
                        active = view.focus;
                    }
                }
            }
        } else if (action == desk->Help) {
            panecall(windows[active - 1], panes->Input, "", ref Uibridge->Message(codec->Focus, 0, 0, 0, 0, 0, ""));
            active = 3;
            control = 0;
            shift = 0;
            request.operation = desk->Tool;
            request.window = desk->Help;
            view = deskcall(layout, request);
        } else if (action == desk->Quit) {
            finished = 1;
        } else if (event.kind == codec->Key || event.kind == codec->Text || event.kind == codec->Focus) {
            panecall(windows[active - 1], panes->Input, "", event);
        }
    }
    if (scriptreader != 0) {
        scriptcontrol->killwait(scriptreader);
    }
    if (textpid != 0) {
        scriptcontrol->killwait(textpid);
    }
    if (actionsPid != 0) {
        scriptcontrol->killwait(actionsPid);
    }
    for (index = 0; index < len windows; index++) {
        if (windows[index] != nil) {
            stopped := panecall(windows[index], panes->Shutdown, "", nil);
            if (stopped.status != Idecore->Ok) {
                raise "fail: desktop pane shutdown";
            }
        }
    }
    clipcall(clipboard, clips->Shutdown, 0, "");
    request.operation = desk->Shutdown;
    stopped := deskcall(layout, request);
    if (stopped.status != desk->Ok) {
        raise "fail: desktop layout shutdown";
    }
    mdistopped := mdicall(membership, mdirevision, mdi->Shutdown, 0, 0);
    if (mdistopped.status != mdi->Ok) {
        raise "fail: MDI registry shutdown";
    }
    debugclockstop <-= 1;
    debugreply := chan of Idedebug->Reply;
    session <-= Idedebug->Request(1, 1, debugger->Shutdown, nil, nil, debugreply);
    debugstopped := <-debugreply;
    if (debugstopped.status != debugger->Ok) {
        raise "fail: debugger session shutdown";
    }
    for (index = 0; index < len senders; index++) {
        if (senders[index] != nil) {
            senders[index] <-= nil;
            <-delivered;
        }
    }
    host->detach();
    sys->print("PASS MovieClip desktop: independent panes and acknowledged shutdown\n");
}

include "desktop-ink.b";
include "desktop-drop.b";
include "desktop-palette.b";
include "desktop-profile.b";
include "desktop-debug.b";
include "desktop-build.b";
include "desktop-open.b";
include "desktop-file-edit.b";
include "desktop-script.b";
include "desktop-text.b";
include "desktop-actions.b";
