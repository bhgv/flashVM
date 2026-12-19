# Copyright (c) 2026 bhgv
# EN: Build the AS3 desktop entry and scene snapshots with the DisVM compiler service.
# RU: Собрать входной AS3-модуль и снимок сцены IDE сервисом компиляции DisVM.

implement DesktopAs3Build;
include "sys.m";
include "fircompiler.m";
include "idefileops.m";


DesktopAs3Build: module
{
    init: fn(); # Build from the staged inputs and write the private SWF output.
};


# EN: Compile and link the staged desktop sources, then export the complete movie.
# RU: Скомпилировать и связать подготовленные исходники IDE, затем записать готовый фильм.
init()
{
    sys := load Sys Sys->PATH;
    native := load Fircompiler Fircompiler->PATH;
    files := load Idefileops Idefileops->PATH;
    if (native == nil || files == nil) {
        raise sys->sprint("load desktop AS3 compiler services: %r");
    }
    source := "DesktopView.as3";
    scene := "DesktopView.swlp";
    button := "ToolbarButton.as3";
    pane := "DesktopPane.as3";
    dialog := "WorkspaceDialog.as3";
    reader := "WorkspaceSources.as3";
    gesture := "PaneGesture.as3";
    desktop := "WorkspaceLayout.as3";
    menu := "DesktopMenu.as3";
    buffer := "WorkspaceSource.as3";
    exchange := "SourceExchange.as3";
    confirm := "WorkspaceConfirm.as3";
    commands := "DesktopCommands.as3";
    terminal := "WorkspaceTerminal.as3";
    preview := "WorkspaceMovie.as3";
    inspector := "MovieInspector.as3";
    debugview := "MovieSource.as3";
    watchview := "MovieWatch.as3";
    debugdata := "MovieDebugData.as3";
    group := "WorkspaceGroup.as3";
    archive := "AttachedSources.as3";
    tasks := "MovieTasks.as3";
    remote := "AttachedInspector.as3";
    vectors := "WorkspaceVectors.as3";
    vector := "WorkspaceVector.as3";
    drawing := "VectorDrawing.as3";
    ink := "VectorInk.as3";
    shelf := "ShelfPreviews.as3";
    vectorcontrol := "VectorTools.as3";
    (sourceStatus, input) := files->readbytes(sys, source, Fircompiler->MaxWorkspaceSource);
    (sceneStatus, layout) := files->readbytes(sys, scene, Idefileops->MaxBytes);
    (buttonStatus, control) := files->readbytes(sys, button, Fircompiler->MaxWorkspaceSource);
    (paneStatus, window) := files->readbytes(sys, pane, Fircompiler->MaxWorkspaceSource);
    (dialogStatus, prompt) := files->readbytes(sys, dialog, Fircompiler->MaxWorkspaceSource);
    (readerStatus, snapshots) := files->readbytes(sys, reader, Fircompiler->MaxWorkspaceSource);
    (gestureStatus, capture) := files->readbytes(sys, gesture, Fircompiler->MaxWorkspaceSource);
    (desktopStatus, composition) := files->readbytes(sys, desktop, Fircompiler->MaxWorkspaceSource);
    (menuStatus, choices) := files->readbytes(sys, menu, Fircompiler->MaxWorkspaceSource);
    (bufferStatus, sourcebuffer) := files->readbytes(sys, buffer, Fircompiler->MaxWorkspaceSource);
    (exchangeStatus, transport) := files->readbytes(sys, exchange, Fircompiler->MaxWorkspaceSource);
    (confirmStatus, promptclose) := files->readbytes(sys, confirm, Fircompiler->MaxWorkspaceSource);
    (commandsStatus, tools) := files->readbytes(sys, commands, Fircompiler->MaxWorkspaceSource);
    (terminalStatus, shell) := files->readbytes(sys, terminal, Fircompiler->MaxWorkspaceSource);
    (previewStatus, testmovie) := files->readbytes(sys, preview, Fircompiler->MaxWorkspaceSource);
    (inspectorStatus, watch) := files->readbytes(sys, inspector, Fircompiler->MaxWorkspaceSource);
    (debugviewStatus, debugsource) := files->readbytes(sys, debugview, Fircompiler->MaxWorkspaceSource);
    (watchviewStatus, graph) := files->readbytes(sys, watchview, Fircompiler->MaxWorkspaceSource);
    (debugdataStatus, decoder) := files->readbytes(sys, debugdata, Fircompiler->MaxWorkspaceSource);
    (groupStatus, tabgroup) := files->readbytes(sys, group, Fircompiler->MaxWorkspaceSource);
    (archiveStatus, attached) := files->readbytes(sys, archive, Fircompiler->MaxWorkspaceSource);
    (tasksStatus, owners) := files->readbytes(sys, tasks, Fircompiler->MaxWorkspaceSource);
    (remoteStatus, remoteview) := files->readbytes(sys, remote, Fircompiler->MaxWorkspaceSource);
    (vectorsStatus, registry) := files->readbytes(sys, vectors, Fircompiler->MaxWorkspaceSource);
    (vectorStatus, owner) := files->readbytes(sys, vector, Fircompiler->MaxWorkspaceSource);
    (drawingStatus, paths) := files->readbytes(sys, drawing, Fircompiler->MaxWorkspaceSource);
    (inkStatus, stroke) := files->readbytes(sys, ink, Fircompiler->MaxWorkspaceSource);
    (shelfStatus, thumbnails) := files->readbytes(sys, shelf, Fircompiler->MaxWorkspaceSource);
    (vectorcontrolStatus, vectorbuttons) := files->readbytes(sys, vectorcontrol, Fircompiler->MaxWorkspaceSource);
    if (sourceStatus != Idefileops->Ok || sceneStatus != Idefileops->Ok ||
        buttonStatus != Idefileops->Ok || paneStatus != Idefileops->Ok || dialogStatus != Idefileops->Ok ||
        readerStatus != Idefileops->Ok || gestureStatus != Idefileops->Ok ||
        desktopStatus != Idefileops->Ok || menuStatus != Idefileops->Ok ||
        bufferStatus != Idefileops->Ok || exchangeStatus != Idefileops->Ok || confirmStatus != Idefileops->Ok ||
        commandsStatus != Idefileops->Ok || terminalStatus != Idefileops->Ok ||
        previewStatus != Idefileops->Ok || inspectorStatus != Idefileops->Ok ||
        debugviewStatus != Idefileops->Ok || watchviewStatus != Idefileops->Ok ||
        debugdataStatus != Idefileops->Ok || groupStatus != Idefileops->Ok ||
        archiveStatus != Idefileops->Ok || tasksStatus != Idefileops->Ok || remoteStatus != Idefileops->Ok ||
        vectorsStatus != Idefileops->Ok || vectorStatus != Idefileops->Ok ||
        drawingStatus != Idefileops->Ok || inkStatus != Idefileops->Ok || shelfStatus != Idefileops->Ok ||
        vectorcontrolStatus != Idefileops->Ok) {
        raise "read AS3 desktop source, scene or control";
    }
    sourcePath := "/project/" + source;
    inputs := array[] of {("/project/" + scene, layout), ("/project/desktop/" + button, control),
        ("/project/desktop/" + pane, window), ("/project/desktop/" + dialog, prompt),
        ("/project/desktop/" + reader, snapshots), ("/project/desktop/" + gesture, capture), ("/project/desktop/" + desktop, composition),
        ("/project/desktop/" + menu, choices), ("/project/desktop/" + buffer, sourcebuffer),
        ("/project/desktop/" + exchange, transport), ("/project/desktop/" + confirm, promptclose),
        ("/project/desktop/" + commands, tools), ("/project/desktop/" + terminal, shell),
        ("/project/desktop/" + preview, testmovie), ("/project/desktop/" + inspector, watch),
        ("/project/desktop/" + debugview, debugsource), ("/project/desktop/" + watchview, graph),
        ("/project/desktop/" + debugdata, decoder), ("/project/desktop/" + group, tabgroup),
        ("/project/desktop/" + archive, attached), ("/project/desktop/" + tasks, owners),
        ("/project/desktop/" + remote, remoteview), ("/project/desktop/" + vectors, registry),
        ("/project/desktop/" + vector, owner), ("/project/desktop/" + drawing, paths),
        ("/project/desktop/" + ink, stroke), ("/project/desktop/" + shelf, thumbnails),
        ("/project/desktop/" + vectorcontrol, vectorbuttons)};
    (stage, movie, nil, diagnostic, nil, line, nil, nil, location, detail) :=
        native->compileproject(1, 0, input, sourcePath, inputs);
    if (stage != Fircompiler->Ok) {
        if (location == nil) {
            location = source;
        }
        if (detail == nil) {
            detail = diagnostic;
        }
        raise sys->sprint("%s:%d: %s", location, line, detail);
    }
    if (files->writebytes(sys, "desktop-view.swf", movie, 1) != Idefileops->Ok) {
        raise sys->sprint("write desktop-view.swf: %r");
    }
}
