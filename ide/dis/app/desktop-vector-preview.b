# Copyright (c) 2026 bhgv
# EN: Link scene snapshots for export, Test Movie and supervised playback.
# RU: Собирать снимки сцен для экспорта, Test Movie и отладки.


# EN: Read a frozen pane-owned plan and link it on the stock native path.
# RU: Прочитать неизменяемый план владельца окна и собрать его штатным линкером.
linkcurrentvector(desktop: ref DesktopState, slot, revision, as3: int): (array of byte, string)
{
    panes := desktop.panes;
    result := panecall(desktop.windows[slot - 1], panes->VectorControl, "",
        ref Uibridge->Message(desktop.codec->Request, 0, panes->ReadScenePlan, revision, as3*3, 0, ""));
    if (result.status != Idecore->Ok) {
        return (nil, result.transfer);
    }
    return linkvectorplan(desktop.sys, result.transfer, as3);
}


# EN: Assemble a captured SWL plan for the requested ActionScript VM.
# RU: Собрать снимок плана SWL для выбранной версии ActionScript.
linkvectorplan(sys: Sys, transfer: string, as3: int): (array of byte, string)
{
    native := load Fircompiler Fircompiler->PATH;
    if (native == nil) {
        return (nil, "The native SWF linker is unavailable.");
    }
    if (as3) {
        (movie, nil, diagnostic, nil) := compileas3scene(sys, native, transfer, 0);
        return (movie, diagnostic);
    }
    (plan, nil, nil, problem) := compileexportactions(sys, native, transfer, 0);
    if (problem != "") {
        return (nil, problem);
    }
    return native->scene(array of byte plan, Fircompiler->SceneCws);
}


VectorPreview: adt {
    slot: int;                          # Scene slot / номер окна сцены.
    owner: chan of Idedeskpane->Request; # Exact original pane / исходный владелец окна.
    profile: int;                        # ActionScript version / версия ActionScript.
    debug: int;                          # Build with debug symbols / сборка с символами отладки.
    path: string;                        # Original document path / путь документа.
    scene: string;                       # Frozen SVG scene rows / снимок строк сцены SVG.
    movie: array of byte;               # Linked SWF / собранный SWF.
    symbols: array of byte;             # SWD or ABC source index / SWD или индекс исходников ABC.
    sources: string;                    # Debug source map / карта исходников отладки.
    error: string;                      # Linker failure / ошибка сборки.
    location: ref SceneBuildLocation;  # Authored diagnostic / ошибка в авторском исходнике.
};

# EN: Link the pending immutable scene snapshot for Test or Debug on a worker.
# RU: Собрать неизменяемый снимок для теста или отладки в фоновой задаче.
buildvectorpreview(sys: Sys, pending: ref VectorPreview, answers: chan of ref VectorPreview)
{
    {
        vector := load Idevector Idevector->PATH;
        if (vector == nil) {
            pending.error = "The vector scene planner is unavailable.";
        } else {
            as3 := pending.profile == 3;
            profile := as3;
            if (pending.profile == 1) {
                profile = 2;
            }
            (plan, problem) := vector->sceneplan(pending.scene, profile);
            if (problem != "") {
                pending.error = problem;
            } else if (as3) {
                native := load Fircompiler Fircompiler->PATH;
                if (native == nil) {
                    pending.error = "The native SWF linker is unavailable.";
                } else {
                    (pending.movie, pending.symbols, pending.error, pending.location) = compileas3scene(sys, native, plan, pending.debug);
                }
            } else if (pending.debug) {
                (pending.movie, pending.symbols, pending.sources, pending.error) = linkvectordebug(sys, plan);
            } else {
                (pending.movie, pending.error) = linkvectorplan(sys, plan, as3);
            }
        }
    } exception {
        * => pending.error = "The scene preview worker stopped during the build.";
    }
    answers <-= pending;
}


# EN: Capture the revision currently displayed by the scene pane.
# RU: Использовать ревизию сцены, показанную в её окне.
previewswfscene(desktop: ref DesktopState, slot, as3: int)
{
    source := desktop.shown[slot - 1];
    queuevectorpreview(desktop, slot, source.revision, 2 + as3, 0, source.path);
}


# EN: Fetch the exact revision in slot for Test or Debug.
# Reuse the matching linked movie or let the worker build it from scene rows.
# RU: Получить точную ревизию окна для теста или отладки.
# Использовать подходящую сборку из кэша либо собрать строки сцены в фоне.
queuevectorpreview(desktop: ref DesktopState, slot, revision, profile, debug: int, path: string)
{
    if (desktop.previewbusy) {
        previewnotice(desktop, "The scene is building.", "Сцена собирается.");
        return;
    }
    panes := desktop.panes;
    as3 := profile == 3;
    owner := desktop.windows[slot-1];
    snapshot := panecall(owner, panes->VectorControl, "",
        ref Uibridge->Message(Uibridge->Request, 1, panes->ReadScenePlan, revision, as3*3, 0, ""));
    if (snapshot.status != Idecore->Ok) {
        objectnote(desktop, snapshot.transfer, 0);
        return;
    }
    cached := desktop.previewcache;
    if (debug) {
        cached = desktop.debugpreviewcache;
    } else if (as3) {
        cached = desktop.as3previewcache;
    }
    if (cached != nil && cached.profile == profile && cached.scene == snapshot.transfer) {
        publishvectorpreview(desktop, cached, path, owner);
        return;
    }
    desktop.previewbusy = 1;
    previewnotice(desktop, "The scene is building.", "Сцена собирается.");
    spawn buildvectorpreview(desktop.sys,
        ref VectorPreview(slot, owner, profile, debug, path, snapshot.transfer, nil, nil, "", "", nil),
        desktop.previewanswers);
}


# EN: Start a linked preview for path, with source and symbols for Debug.
# RU: Запустить собранную сцену для path, передав исходники и символы для отладки.
publishvectorpreview(desktop: ref DesktopState, preview: ref VectorPreview, path: string, owner: chan of Idedeskpane->Request)
{
    if (preview.debug) {
        if (desktop.snapshotmode == "paired-as3") {
            metadata := debugscenelayers(desktop.sys, preview.scene);
            for (slot := 1; slot <= len desktop.windows; slot++) {
                draft := objectdraft(desktop, slot);
                if (draft == nil || draft.parent != owner) {
                    continue;
                }
                row := "D|" + string slot;
                if (preview.profile == 3) {
                    if (draft.profile == 3) {
                        path := "/project/VectorScene-frame-" + string draft.serial + ".as3";
                        if (draft.clip) {
                            path = "/project/VectorClip" + string draft.clip + ".as3";
                        }
                        metadata = row + "|" + path + "\n" + metadata;
                    }
                } else if (draft.profile != 3) {
                    clip := draft.clip;
                    frame := draft.frame;
                    if (clip > 0) {
                        frame = 1;
                    }
                    path := "/scene/timeline-" + string clip + "-frame-" + string frame + ".as" + string draft.profile;
                    metadata = row + "|" + path + "\n" + metadata;
                }
            }
            data := runhex(array of byte path) + "\n" + runhex(array of byte preview.sources) + "\n" +
                runhex(preview.symbols) + "\n" + runhex(preview.movie) + "\n" + runhex(array of byte metadata);
            sendrun(desktop, RunBoundDebug, data);
        } else {
            publishrun(desktop, RunBoundDebug, 0, path, preview.sources, preview.symbols, preview.movie);
        }
        previewnotice(desktop, "Debug Movie started.", "Отладочный ролик запущен.");
    } else {
        publishrun(desktop, 2, 0, path, "", nil, preview.movie);
        previewnotice(desktop, "Test Movie started.", "Тестовый ролик запущен.");
    }
}


# EN: Copy only authored layer headers from the frozen scene, in timeline order.
# RU: Скопировать только заголовки слоёв неизменяемой сцены в порядке таймлайнов.
debugscenelayers(sys: Sys, scene: string): string
{
    (unused, rows) := sys->tokenize(scene, "\n");
    data := "";
    clip := "";
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row < 3 || row[1] != '|') {
            continue;
        }
        case row[0] {
        'T' =>
            (count, fields) := sys->tokenize(row[2:], "|");
            if (count >= 2) {
                clip = hd tl fields;
            }
        'E' =>
            clip = "";
        'L' =>
            data += "L|" + clip + "|" + row[2:] + "\n";
        }
    }
    return data;
}


# EN: Post a launch status without replacing the AS3 Build console pane.
# The paired view displays the notice on the current desktop ticket.
# RU: Показать состояние запуска без замены окна журнала сборки AS3.
# Парное представление показывает сообщение на текущем билете стола.
previewnotice(desktop: ref DesktopState, english, russian: string)
{
    note := frametext(desktop, english, russian);
    if (desktop.snapshotmode == "paired-as3") {
        desktop.objectmessage = note;
        desktop.objectaccepted = 1;
    } else {
        objectnote(desktop, note, 1);
    }
}


# EN: Link the SWL plan with a source unit for each AVM1 script. Return the movie,
# symbols and source map, or a diagnostic on failure. Runs on the build worker.
# RU: Собрать план SWL с единицей на каждый скрипт AVM1. Вернуть ролик, символы
# и карту исходников либо ошибку. Выполняется фоновым сборщиком.
linkvectordebug(sys: Sys, transfer: string): (array of byte, array of byte, string, string)
{
    native := load Fircompiler Fircompiler->PATH;
    if (native == nil) {
        return (nil, nil, "", "The native SWF linker is unavailable.");
    }
    (plan, manifest, sources, problem) := compileexportactions(sys, native, transfer, 1);
    if (problem != "") {
        return (nil, nil, "", problem);
    }
    (bundle, diagnostic) := native->scene(array of byte (manifest + "\n" + plan), Fircompiler->SceneDebug);
    if (bundle == nil) {
        return (nil, nil, "", diagnostic);
    }
    if (len bundle < 8 || string bundle[:3] != "FWS") {
        return (nil, nil, "", "Invalid linked debug movie.");
    }
    size := int bundle[4] | (int bundle[5] << 8) | (int bundle[6] << 16) | (int bundle[7] << 24);
    if (size < 8 || size >= len bundle) {
        return (nil, nil, "", "The scene has no executable AVM1 source to debug.");
    }
    return (bundle[:size], bundle[size:], sources, "");
}


# EN: Resolve exact scene frame sources with the stock AVM1 frame compiler.
# RU: Собрать точные исходники кадров штатным компилятором кадров AVM1.
compileexportactions(sys: Sys, native: Fircompiler, plan: string, debug: int): (string, string, string, string)
{
    (unused, lines) := sys->tokenize(plan, "\n");
    linked := "";
    manifest := "";
    sources := "ABC1\n";
    unit := 0;
    for (; lines != nil; lines = tl lines) {
        line := hd lines;
        if (len line > 3 && line[:3] == "A @") {
            language := Fircompiler->AS2;
            start := 3;
            if (len line > 5 && line[:5] == "A @1 ") {
                language = Fircompiler->AS1;
                start = 5;
            }
            (fields, words) := sys->tokenize(line[start:], " ");
            if (fields < 1 || fields > 2) {
                return ("", "", "", "Invalid frame source in the scene.");
            }
            encoded := hd words;
            source := framehexsource(array of byte (encoded + "\n"), 0);
            if (source == nil) {
                return ("", "", "", "Invalid frame source in the scene.");
            }
            target := Fircompiler->Actions;
            label := "";
            if (debug) {
                if (++unit > 4095) {
                    return ("", "", "", "The scene exceeds the AVM1 debugger source limit.");
                }
                target = Fircompiler->DebugActions;
                label = string unit;
                suffix := ".as2";
                if (language == Fircompiler->AS1) {
                    suffix = ".as1";
                }
                path := "/scene/script-" + label + suffix;
                if (fields == 2) {
                    path = hd tl words;
                }
                path = runhex(array of byte path);
                manifest += label + " " + encoded + " " + path + "\n";
                sources += path + " " + encoded + "\n";
            }
            (status, actions, nil, diagnostic, nil, number, nil, nil, nil, note) :=
                native->compile(language, target, 0, source, label);
            if (status != Fircompiler->Ok) {
                if (note != "") {
                    diagnostic = note;
                }
                return ("", "", "", "Frame script line " + string number + " " + diagnostic);
            }
            line = "A " + runhex(actions);
        }
        linked += line + "\n";
    }
    if (debug && !unit) {
        return ("", "", "", "The scene has no executable AVM1 source to debug.");
    }
    return (linked, manifest, sources, "");
}


# EN: Reveal only a draft that still matches the failed scene snapshot.
# RU: Открыть ошибку только в черновике, который совпадает со снимком сборки.
revealvectorfailure(desktop: ref DesktopState, preview: ref VectorPreview)
{
    location := preview.location;
    if (location == nil || desktop.modal || desktop.closing) {
        return;
    }
    panes := desktop.panes;
    for (slot := 1; slot <= len desktop.windows; slot++) {
        draft := objectdraft(desktop, slot);
        if (draft != nil && draft.parent == preview.owner && draft.profile == 3 &&
            draft.clip == location.clip && (draft.clip > 0 && location.frame == 1 || draft.frame == location.frame)) {
            if (markvectorfailure(desktop, slot, preview)) {
                return;
            }
        }
    }
    if (location.clip != 0) {
        return;
    }
    info := panecall(preview.owner, panes->VectorControl, "", ref Uibridge->Message(Uibridge->Request, 1,
        panes->ReadFrameSource, desktop.shown[preview.slot-1].revision, 3, location.frame, ""));
    if (info.status != Idecore->Ok) {
        return;
    }
    (count, fields) := desktop.sys->tokenize(info.transfer, "|");
    if (count != 5 || hd tl tl tl tl fields != runhex(array of byte location.source)) {
        return;
    }
    (opened, nil) := registerscript(desktop, preview.slot, 3, location.frame, info.transfer);
    if (opened != 0) {
        markvectorfailure(desktop, opened, preview);
    }
}


# EN: Retain the current draft and require the compiler's exact text when marking it.
# RU: Сохранить текущий черновик и сверить точный текст сборки перед отметкой.
markvectorfailure(desktop: ref DesktopState, slot: int, preview: ref VectorPreview): int
{
    location := preview.location;
    panes := desktop.panes;
    editor := desktop.windows[slot-1];
    source := panecall(editor, panes->FetchSource, "", nil);
    if (source.status != Idecore->Ok || source.transfer != location.source) {
        return 0;
    }
    result := panecall(editor, panes->MarkDiagnostic, preview.error, ref Uibridge->Message(Uibridge->Request, 2,
        location.line, source.revision, location.offset, location.span, location.source));
    if (result.status != Idecore->Ok && location.offset >= 0) {
        result = panecall(editor, panes->MarkDiagnostic, preview.error, ref Uibridge->Message(Uibridge->Request, 2,
            location.line, source.revision, -1, 0, location.source));
    }
    if (result.status == Idecore->Ok) {
        focusobjectdraft(desktop, slot);
        desktop.refresh = 1;
        return 1;
    }
    return 0;
}
