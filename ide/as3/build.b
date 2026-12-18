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
    (sourceStatus, input) := files->readbytes(sys, source, Fircompiler->MaxWorkspaceSource);
    (sceneStatus, layout) := files->readbytes(sys, scene, Idefileops->MaxBytes);
    (buttonStatus, control) := files->readbytes(sys, button, Fircompiler->MaxWorkspaceSource);
    (paneStatus, window) := files->readbytes(sys, pane, Fircompiler->MaxWorkspaceSource);
    (dialogStatus, prompt) := files->readbytes(sys, dialog, Fircompiler->MaxWorkspaceSource);
    (readerStatus, snapshots) := files->readbytes(sys, reader, Fircompiler->MaxWorkspaceSource);
    (gestureStatus, capture) := files->readbytes(sys, gesture, Fircompiler->MaxWorkspaceSource);
    (desktopStatus, composition) := files->readbytes(sys, desktop, Fircompiler->MaxWorkspaceSource);
    (menuStatus, choices) := files->readbytes(sys, menu, Fircompiler->MaxWorkspaceSource);
    if (sourceStatus != Idefileops->Ok || sceneStatus != Idefileops->Ok ||
        buttonStatus != Idefileops->Ok || paneStatus != Idefileops->Ok || dialogStatus != Idefileops->Ok ||
        readerStatus != Idefileops->Ok || gestureStatus != Idefileops->Ok ||
        desktopStatus != Idefileops->Ok || menuStatus != Idefileops->Ok) {
        raise "read AS3 desktop source, scene or control";
    }
    sourcePath := "/project/" + source;
    inputs := array[] of {("/project/" + scene, layout), ("/project/desktop/" + button, control),
        ("/project/desktop/" + pane, window), ("/project/desktop/" + dialog, prompt),
        ("/project/desktop/" + reader, snapshots), ("/project/desktop/" + gesture, capture), ("/project/desktop/" + desktop, composition),
        ("/project/desktop/" + menu, choices)};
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
