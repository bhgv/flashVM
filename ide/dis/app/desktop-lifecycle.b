# Copyright (c) 2026 bhgv
# EN: Load the desktop services, attach the host and stop workers on completion.
# RU: Загружать службы рабочего стола, подключать хост и останавливать рабочие потоки.


# EN: Start a session. paired selects paired geometry and text actors. Return its owned state.
# Module, file and channel operations can block. Startup failures raise.
# RU: Запустить сеанс. paired включает парную геометрию и текстовые процессы. Вернуть состояние сеанса.
# Загрузка, файлы и каналы могут блокировать поток. Ошибки запуска вызывают исключение.
startdesktop(paired: int): ref DesktopState
{
    desktop := ref DesktopState;
    desktop.paired = paired;
    desktop.as3movieid = 0;
    desktop.sys = load Sys Sys->PATH;
    desktop.recents = load Iderecent Iderecent->PATH;
    if (desktop.recents == nil) {
        raise "fail: recent path policy module";
    }
    domains = load Idesourcedomain Idesourcedomain->PATH;
    if (domains == nil) {
        raise "fail: source domain module";
    }
    desktop.codec = load Uibridge Uibridge->PATH;
    desktop.host = load Unibus Unibus->PATH;
    desktop.panes = load Idedeskpane Idedeskpane->PATH;
    desktop.desk = load Idedesktop Idedesktop->PATH;
    desktop.picking = load Idepick Idepick->PATH;
    desktop.fields = load Idefield Idefield->PATH;
    desktop.policy = load Ideinput Ideinput->PATH;
    desktop.clips = load Idedeskclip Idedeskclip->PATH;
    desktop.files = load Idefileops Idefileops->PATH;
    desktop.tools = load Idetools Idetools->PATH;
    if (desktop.sys == nil || desktop.codec == nil || desktop.host == nil || desktop.panes == nil ||
        desktop.desk == nil || desktop.picking == nil ||
        desktop.fields == nil || desktop.policy == nil || desktop.files == nil || desktop.clips == nil ||
            desktop.tools == nil) {
        raise "fail: desktop modules";
    }
    desktop.notices = chan[8] of int; # Stable pane identities only; snapshots remain owner-authoritative.
    desktop.terminalnotices = chan[1] of int; # Coalesce output updates while processing a view.
    desktop.scriptnotices = chan of ref Scriptfault; # Typed source diagnostics from descendant shells.
    desktop.scriptcontrol = load Processctl Processctl->PATH;
    desktop.scriptreader = startscriptfaults(desktop.scriptcontrol, desktop.scriptnotices);
    desktop.parkedfaults = chan of ref Scriptfault;
    desktop.parkednotices = chan of int; # Keep pane notices queued while one stroke arrives.
    desktop.windows = array[desktop.desk->MaxWindows] of chan of Idedeskpane->Request;
    # EN/RU: Empty slots have no published pane / В свободных ячейках ещё нет снимка окна.
    desktop.shown = array[desktop.desk->MaxWindows] of {
        * => Idedeskpane->Reply(0, 0, 0, "", "", 0, 0, 0, -1, -1, 0, 0, "", 0, "", "", nil, 0, "", nil, nil, nil, nil, "")
    };
    desktop.publishedtitles = array[desktop.desk->MaxWindows] of string; # Titles last submitted to the layout owner.
    desktop.drawx = 0; # Last admitted logical sample, for finishing on focus loss.
    desktop.drawy = 0; # A nonpointer event must not silently erase pending ink.
    desktop.drawing = 0; # Stable vector owner receiving the current admitted single-contact gesture.
    desktop.pointing = 0; # Stable source slot for the admitted body selection gesture.
    path := desktop.host->path();
    desktop.startpage = paired && path == "";
    source := "";
    initialkind := workspacekind(path);
    limit := Idefileops->WholeFile;
    if (initialkind == desktop.panes->Vector) {
        limit = Idevector->MaxSVG;
    }
    if (path != "" && !desktop.host->fresh()) {
        (status, loaded) := desktop.files->read(desktop.sys, path, limit);
        if (status != desktop.files->Ok) {
            raise "fail: desktop initial source";
        }
        source = loaded;
    }
    if (!desktop.startpage) {
        desktop.windows[0] = desktop.panes->startnotified(initialkind, path, source, desktop.notices, 1);
        desktop.windows[3] = desktop.panes->startnotified(desktop.panes->Editor, "", "", desktop.notices, 4);
    }
    desktop.windows[1] = desktop.panes->start(desktop.panes->Console, "",
        "Build output appears here. Choose Build on the right toolbar to compile a source document.");
    (helpstatus, shortcuts) := desktop.files->read(desktop.sys, "/ide-assets/help/shortcuts.txt", 16384);
    if (helpstatus != desktop.files->Ok) {
        (helpstatus, shortcuts) = desktop.files->read(desktop.sys, "help/shortcuts.txt", 16384);
    }
    if (helpstatus != desktop.files->Ok) {
        shortcuts = "Help files are unavailable.";
    }
    desktop.windows[2] = desktop.panes->start(desktop.panes->Help, "", shortcuts);
    for (index := 0; index < 4; index++) {
        if (desktop.windows[index] == nil && (!desktop.startpage || index == 1 || index == 2)) {
            raise "fail: desktop pane startup";
        }
    }
    desktop.debugger = load Idedebug Idedebug->PATH;
    if (desktop.debugger == nil) {
        raise "fail: debugger session module";
    }
    (desktop.session, desktop.debugpid) = desktop.debugger->starttracked(1);
    if (desktop.session == nil || desktop.debugpid <= 0) {
        raise "fail: debugger session owner";
    }
    desktop.mdi = load Idemdi Idemdi->PATH;
    if (desktop.mdi == nil) {
        raise "fail: MDI registry module";
    }
    desktop.membership = desktop.mdi->start();
    desktop.mdirevision = 1;
    desktop.families = array[desktop.desk->MaxWindows] of { * => 0 };
    for (index = 0; index < 4; index++) {
        if (index == 1 || index == 2 || desktop.windows[index] == nil) {
            continue;
        }
        family := sourcefamily(desktop.panes->Editor, "");
        if (index == 0) {
            family = sourcefamily(initialkind, path);
        }
        desktop.families[index] = family;
        registered := mdicall(desktop.membership, desktop.mdirevision, desktop.mdi->Register, index + 1, family);
        if (registered.status != desktop.mdi->Ok) {
            raise "fail: initial MDI registration";
        }
        desktop.mdirevision = registered.revision;
    }
    desktop.debugpanes = array[] of {0, 0, 0, 0, 0}; # Stable source/stack/Watch/profile/StyxRPC pane identities.
    desktop.previewanswers = chan[1] of ref VectorPreview;
    desktop.previewbusy = 0;
    desktop.debuganswers = chan[1] of Idedebug->Reply; # One outstanding read/control response.
    desktop.watchslotout = 0; # Zero unless a Watch message is pending, including an empty stop.
    desktop.watchreloaded = 0;
    desktop.watchwriteack = 0;
    desktop.watchreset = 0; # Reset expansion and pins when the selected target changes.
    desktop.debugpoints = ""; # Last confirmed source-point snapshot sent to the paired view.
    desktop.debugpointpartial = 0;
    desktop.debugpointdirty = 0;
    desktop.debugtaskid = ""; # Last viewed task, used to invalidate copied frame identities.
    desktop.debugtasks = ""; # Last copied task rows from the session.
    desktop.debugtaskdirty = 0;
    desktop.debugrebuilding = 0;
    desktop.debugbusy = 0; # An accepted worker operation still owns the endpoint.
    desktop.debugattached = 0; # Enable follow polling only while attached.
    desktop.debugqueued = 0; # Preserve one user command arriving during an observation.
    desktop.debugpending = array[256] of DeferredDebug;
    desktop.debughead = 0;
    desktop.debugcount = 0;
    desktop.debugqueuedpoint = ""; # Source path and caret line captured for that command.
    desktop.debugtick = chan of int; # Timer waits when the application is disconnected.
    desktop.debugclockstop = chan[1] of int; # Retire the helper even if no tick is accepted.
    desktop.quietticks = chan of int; # No sender while periodic observation is disabled.
    spawn debugtimer(desktop.sys, desktop.debugtick, desktop.debugclockstop);
    desktop.profileanswers = chan[1] of Idedebug->Reply; # Holds one result without blocking the debugger.
    desktop.profilepending = 0; # One outstanding read per desktop.
    desktop.clipboard = desktop.clips->start();
    desktop.layout = desktop.desk->start();
    desktop.request = Idedesktop->Request(1, desktop.desk->View, 0, 0, 0, 0, 0, "", "", -1, -1, 0, nil, nil);
    desktop.view = deskcall(desktop.layout, desktop.request);
    desktop.input = chan of array of byte;
    desktop.output = chan of array of byte;
    if (desktop.host->attach(desktop.input, desktop.output) != 0) {
        raise "fail: desktop host registration";
    }
    desktop.width = 960;
    desktop.height = 640;
    desktop.active = 1;
    if (desktop.startpage) {
        desktop.active = 2;
    }
    desktop.buildsource = 0; # Last focused source editor while a tool pane is active.
    desktop.buildinclude = ""; # Include revealed by Build keeps the parent as the next build target.
    desktop.control = 0;
    desktop.shift = 0;
    desktop.recentpaths = desktop.recents->remember(nil, path);
    desktop.lessonlanguage = 0;
    desktop.appearance = readappearance(desktop, paired);
    if (paired) {
        (status, stored) := desktop.files->read(desktop.sys, desktop.recents->Store, 8192);
        if (status == desktop.files->Ok) {
            desktop.recentpaths = desktop.recents->decode(stored);
        } else {
            desktop.recentpaths = desktop.recents->remember(nil, "");
        }
        (status, stored) = desktop.files->read(desktop.sys, desktop.desk->LanguageStore, 1);
        desktop.lessonlanguage = status == desktop.files->Ok && stored == "1";
    }
    desktop.recentlabels = ""; # Last presentation-only labels sent to the layout owner.
    desktop.librarydrafts = array[desktop.desk->MaxWindows] of ref LibraryDraft;
    desktop.objectdrafts = array[desktop.desk->MaxWindows] of ref ObjectDraft;
    desktop.projecttabs = array[desktop.desk->MaxWindows] of ref ProjectTabs;
    desktop.projecttabstamp = 0;
    desktop.draftnames = array[desktop.desk->MaxWindows] of string; # Untitled language hint, never an adopted file path.
    desktop.searchtext = ""; # First stage of Replace; no source mutation until replacement is entered.
    desktop.replacing = 0; # Second-stage replacement field when1.
    desktop.modal = 0;
    desktop.filetarget = 0; # The document slot which requested the modal file operation.
    desktop.closing = 0; # Stable editor slot retained while its dirty-close decision is modal.
    desktop.field = desktop.fields->create();
    desktop.bulk = load Idebulk Idebulk->PATH;
    if (desktop.bulk == nil) {
        raise "fail: bulk sender module";
    }
    desktop.senders = array[8] of chan of ref Idebulk->Job;
    desktop.delivered = chan[8] of int; # Scalar acknowledgements, never geometry buffers.
    desktop.finished = 0;
    desktop.dropack = 0; # Last processed paired drop sequence echoed on the next scene.
    desktop.dropbase = 0; # Correlation ticket for the next placement receipt, or zero.
    desktop.viewportbase = 0; # Correlation ticket for the next camera receipt.
    desktop.focusbase = 0; # Previous layout ticket for the next local focus receipt.
    desktop.refresh = 1; # Geometry-only motion reuses immutable pane snapshots.
    desktop.terminaldirty = 0; # Defer terminal repaints until the current gesture ends.
    desktop.palettebase = 0; # Ticket of the scene to retain for the next palette update, or zero.
    desktop.paletteticket = 0; # Result ticket; a later layout change instead sends the full scene.
    desktop.paletteprevious = 0; # Previous palette action whose toolbar button must be restored.
    desktop.publishedticket = 0; # Ticket of the delivered scene, including confirmed local placements.
    desktop.pointercredit = 0; # Ordinary pointer transition eligible for a same-ticket receipt.
    desktop.fileticket = 0; # Stable chooser request identity even while the layout changes.
    desktop.snapshotmode = "";
    desktop.textjobs = chan of ref PairedText;
    desktop.textpid = 0;
    desktop.analysispids = nil;
    desktop.filewatchstops = nil;
    desktop.actionsPid = 0;
    desktop.sceneLinkPid = 0;
    desktop.debugStatePid = 0;
    desktop.textowners = array[desktop.desk->MaxWindows] of chan of Idedeskpane->Request;
    desktop.textids = array[desktop.desk->MaxWindows] of { * => 0 };
    desktop.textloaded = array[desktop.desk->MaxWindows] of { * => 0 };
    desktop.vectorpublished = nil;
    desktop.vectorserial = 0;
    if (paired) {
        desktop.snapshotmode = desktopsnapshotmode(desktop.sys);
        (desktop.textjobs, desktop.textpid) = starttext(desktop.codec, desktop.scriptcontrol);
        if (desktop.snapshotmode == "paired-as3") {
            desktop.filewatchstops = array[2] of chan of int;
            desktop.analysispids = startanalysis(desktop.codec, desktop.scriptcontrol,
                desktop.desk->MaxWindows, desktop.filewatchstops);
        }
        desktop.actionsPid = startframecompiler(desktop.scriptcontrol);
        desktop.sceneLinkPid = startscenelinker(desktop.scriptcontrol);
        desktop.debugStatePid = startdebugstate(desktop.scriptcontrol);
    }
    return desktop;
}


# EN: Select the bundled SWF 8 or SWF 9 projection contract before opening the first pane.
# RU: Выбрать формат снимка пакета SWF 8 или SWF 9 перед открытием первого окна.
desktopsnapshotmode(sys: Sys): string
{
    movie := sys->open("/ide-assets/desktop-view.swf", Sys->OREAD);
    if (movie == nil) {
        movie = sys->open("desktop-view.swf", Sys->OREAD);
    }
    header := array[4] of byte;
    if (movie != nil && sys->readn(movie, header, len header) == len header && int header[3] >= 9) {
        return "paired-as3";
    }
    return "paired";
}


# EN: Stop the workers and owners held by desktop, wait for their replies and detach the host.
# Runs on the desktop event loop and can block. Invalid shutdown replies raise.
# RU: Остановить процессы и владельцев из desktop, дождаться ответов и отключить хост.
# Вызывается циклом событий и может ждать. Ошибочные ответы вызывают исключение.
stopdesktop(desktop: ref DesktopState)
{
    residents := array[] of {desktop.scriptreader, desktop.textpid, desktop.actionsPid,
        desktop.sceneLinkPid, desktop.debugStatePid};
    desktop.debugclockstop <-= 1;
    stopdebugmonitor(desktop);
    cancelleddebug := desktop.debugbusy || desktop.profilepending;
    if (cancelleddebug) {
        desktop.scriptcontrol->kill(desktop.debugpid);
    }
    for (index := 0; index < len residents; ++index) {
        if (residents[index] != 0) {
            desktop.scriptcontrol->kill(residents[index]);
        }
    }
    for (index = 0; index < len desktop.filewatchstops; index++) {
        stop := desktop.filewatchstops[index];
        stop <-= 1;
        <-stop;
    }
    for (index = 0; index < len desktop.analysispids; index++) {
        desktop.scriptcontrol->kill(desktop.analysispids[index]);
    }
    for (index = 0; index < len desktop.windows; index++) {
        if (desktop.windows[index] != nil) {
            stopped := panecall(desktop.windows[index], desktop.panes->Shutdown, "", nil);
            if (stopped.status != Idecore->Ok) {
                raise "fail: desktop pane shutdown";
            }
        }
    }
    clipcall(desktop.clipboard, desktop.clips->Shutdown, 0, "");
    desktop.request.operation = desktop.desk->Shutdown;
    stopped := deskcall(desktop.layout, desktop.request);
    if (stopped.status != desktop.desk->Ok) {
        raise "fail: desktop layout shutdown";
    }
    mdistopped := mdicall(desktop.membership, desktop.mdirevision, desktop.mdi->Shutdown, 0, 0);
    if (mdistopped.status != desktop.mdi->Ok) {
        raise "fail: MDI registry shutdown";
    }
    for (index = 0; index < len residents; ++index) {
        if (residents[index] != 0) {
            desktop.scriptcontrol->killwait(residents[index]);
        }
    }
    if (cancelleddebug) {
        desktop.scriptcontrol->killwait(desktop.debugpid);
    } else {
        debugreply := chan of Idedebug->Reply;
        desktop.session <-= Idedebug->Request(1, 1, desktop.debugger->Shutdown, nil, nil, nil, debugreply);
        debugstopped := <-debugreply;
        if (debugstopped.status != desktop.debugger->Ok) {
            raise "fail: debugger session shutdown";
        }
    }
    for (index = 0; index < len desktop.senders; index++) {
        if (desktop.senders[index] != nil) {
            desktop.senders[index] <-= nil;
            <-desktop.delivered;
        }
    }
    desktop.host->detach();
    desktop.sys->print("PASS MovieClip desktop: independent panes and acknowledged shutdown\n");
}
