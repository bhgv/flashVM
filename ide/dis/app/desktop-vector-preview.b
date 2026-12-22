# Copyright (c) 2026 bhgv
# EN: Link scene snapshots for export, Test Movie and supervised AVM1 playback.
# RU: Собирать снимки сцен для экспорта, Test Movie и отладки AVM1.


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
        return compileas3scene(sys, native, transfer);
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
    as3: int;                            # SWF VM profile / профиль SWF.
    path: string;                        # Original document path / путь документа.
    scene: string;                       # Frozen SVG scene rows / снимок строк сцены SVG.
    movie: array of byte;               # Linked SWF / собранный SWF.
    error: string;                      # Linker failure / ошибка сборки.
};

# EN: Link a frozen test snapshot off the desktop input loop.
# RU: Собрать снимок для теста вне цикла ввода рабочего стола.
buildvectorpreview(sys: Sys, pending: ref VectorPreview, answers: chan of ref VectorPreview)
{
    {
        vector := load Idevector Idevector->PATH;
        if (vector == nil) {
            pending.error = "The vector scene planner is unavailable.";
        } else {
            (plan, problem) := vector->sceneplan(pending.scene, pending.as3);
            if (problem != "") {
                pending.error = problem;
            } else {
                (pending.movie, pending.error) = linkvectorplan(sys, plan, pending.as3);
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
    queuevectorpreview(desktop, slot, source.revision, as3, source.path);
}


# EN: Admit one preview from an exact pane revision and hand its plan to the worker.
# RU: Принять один тест заданной ревизии и передать её план потоку сборки.
queuevectorpreview(desktop: ref DesktopState, slot, revision, as3: int, path: string)
{
    if (desktop.previewbusy) {
        objectnote(desktop, frametext(desktop, "Test Movie is building.", "Собирается тестовый ролик."), 1);
        return;
    }
    panes := desktop.panes;
    owner := desktop.windows[slot-1];
    snapshot := panecall(owner, panes->VectorControl, "",
        ref Uibridge->Message(Uibridge->Request, 1, panes->ReadScenePlan, revision, as3*3, 0, ""));
    if (snapshot.status != Idecore->Ok) {
        objectnote(desktop, snapshot.transfer, 0);
        return;
    }
    cached := desktop.previewcache;
    if (cached != nil && cached.as3 == as3 && cached.scene == snapshot.transfer) {
        publishrun(desktop, 2, 0, path, "", nil, cached.movie);
        return;
    }
    desktop.previewbusy = 1;
    objectnote(desktop, frametext(desktop, "Test Movie is building.", "Собирается тестовый ролик."), 1);
    spawn buildvectorpreview(desktop.sys, ref VectorPreview(slot, owner, as3, path, snapshot.transfer, nil, ""),
        desktop.previewanswers);
}


# EN: Link the exact scene with one AVM1 source unit per authored AS2 script.
# RU: Собрать точную сцену с отдельной единицей AVM1 для каждого исходника AS2.
debugvector(desktop: ref DesktopState, slot, revision: int): (array of byte, array of byte, string, string)
{
    panes := desktop.panes;
    snapshot := panecall(desktop.windows[slot-1], panes->VectorControl, "",
        ref Uibridge->Message(Uibridge->Request, 0, panes->ReadScenePlan, revision, 0, 0, ""));
    if (snapshot.status != Idecore->Ok) {
        return (nil, nil, "", snapshot.transfer);
    }
    native := load Fircompiler Fircompiler->PATH;
    if (native == nil) {
        return (nil, nil, "", "The native SWF linker is unavailable.");
    }
    (plan, manifest, sources, problem) := compileexportactions(desktop.sys, native, snapshot.transfer, 1);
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
        return (nil, nil, "", "The scene has no executable AS2 source to debug.");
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
            encoded := line[start:];
            source := framehexsource(array of byte (encoded + "\n"), 0);
            if (source == nil) {
                return ("", "", "", "Invalid frame source in the scene.");
            }
            target := Fircompiler->Actions;
            label := "";
            if (debug && language == Fircompiler->AS2) {
                if (++unit > 4095) {
                    return ("", "", "", "The scene exceeds the AS2 debugger source limit.");
                }
                target = Fircompiler->DebugActions;
                label = string unit;
                path := runhex(array of byte ("/scene/script-" + label + ".as2"));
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
        return ("", "", "", "The scene has no executable AS2 source to debug.");
    }
    return (linked, manifest, sources, "");
}
