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


# EN: Read a staged file under its usual size limit without reserving that entire limit.
# RU: Прочитать подготовленный файл с прежним ограничением, выделив память по его размеру.
readasset(sys: Sys, files: Idefileops, path: string, limit: int): (int, array of byte)
{
    (status, entry) := sys->stat(path);
    if (status < 0 || (entry.mode & Sys->DMDIR) != 0 || entry.length < big 0) {
        return (Idefileops->Io, nil);
    }
    if (entry.length > big limit) {
        return (Idefileops->TooLarge, nil);
    }
    size := int entry.length;
    if (size == 0) {
        size = 1;
    }
    return files->readbytes(sys, path, size);
}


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
    auxiliary := "AuxiliaryWindow.as3";
    menu := "DesktopMenu.as3";
    welcome := "DesktopWelcome.as3";
    tutorial := "DesktopTutorial.as3";
    tutorialassets := "TutorialAssets.as3";
    tutorialpicture := "TutorialPicture.as3";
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
    brush := "BrushOutline.as3";
    shelf := "ShelfPreviews.as3";
    vectorcontrol := "VectorTools.as3";
    timeline := "VectorTimeline.as3";
    diswatch := "DisWatch.as3";
    diswatchdata := "DisWatchData.as3";
    editpreview := "VectorEditPreview.as3";
    (sourceStatus, input) := readasset(sys, files, source, Fircompiler->MaxWorkspaceSource);
    (sceneStatus, layout) := readasset(sys, files, scene, Idefileops->MaxBytes);
    (buttonStatus, control) := readasset(sys, files, button, Fircompiler->MaxWorkspaceSource);
    (paneStatus, window) := readasset(sys, files, pane, Fircompiler->MaxWorkspaceSource);
    (dialogStatus, prompt) := readasset(sys, files, dialog, Fircompiler->MaxWorkspaceSource);
    (readerStatus, snapshots) := readasset(sys, files, reader, Fircompiler->MaxWorkspaceSource);
    (gestureStatus, capture) := readasset(sys, files, gesture, Fircompiler->MaxWorkspaceSource);
    (desktopStatus, composition) := readasset(sys, files, desktop, Fircompiler->MaxWorkspaceSource);
    (auxiliaryStatus, auxiliarybody) := readasset(sys, files, auxiliary, Fircompiler->MaxWorkspaceSource);
    (menuStatus, choices) := readasset(sys, files, menu, Fircompiler->MaxWorkspaceSource);
    (welcomeStatus, launchcard) := readasset(sys, files, welcome, Fircompiler->MaxWorkspaceSource);
    (tutorialStatus, readerpanel) := readasset(sys, files, tutorial, Fircompiler->MaxWorkspaceSource);
    (tutorialassetsStatus, lessonindex) := readasset(sys, files, tutorialassets, Fircompiler->MaxWorkspaceSource);
    (tutorialpictureStatus, lessondiagram) := readasset(sys, files, tutorialpicture, Fircompiler->MaxWorkspaceSource);
    (bufferStatus, sourcebuffer) := readasset(sys, files, buffer, Fircompiler->MaxWorkspaceSource);
    (exchangeStatus, transport) := readasset(sys, files, exchange, Fircompiler->MaxWorkspaceSource);
    (confirmStatus, promptclose) := readasset(sys, files, confirm, Fircompiler->MaxWorkspaceSource);
    (commandsStatus, tools) := readasset(sys, files, commands, Fircompiler->MaxWorkspaceSource);
    (terminalStatus, shell) := readasset(sys, files, terminal, Fircompiler->MaxWorkspaceSource);
    (previewStatus, testmovie) := readasset(sys, files, preview, Fircompiler->MaxWorkspaceSource);
    (inspectorStatus, watch) := readasset(sys, files, inspector, Fircompiler->MaxWorkspaceSource);
    (debugviewStatus, debugsource) := readasset(sys, files, debugview, Fircompiler->MaxWorkspaceSource);
    (watchviewStatus, graph) := readasset(sys, files, watchview, Fircompiler->MaxWorkspaceSource);
    (debugdataStatus, decoder) := readasset(sys, files, debugdata, Fircompiler->MaxWorkspaceSource);
    (groupStatus, tabgroup) := readasset(sys, files, group, Fircompiler->MaxWorkspaceSource);
    (archiveStatus, attached) := readasset(sys, files, archive, Fircompiler->MaxWorkspaceSource);
    (tasksStatus, owners) := readasset(sys, files, tasks, Fircompiler->MaxWorkspaceSource);
    (remoteStatus, remoteview) := readasset(sys, files, remote, Fircompiler->MaxWorkspaceSource);
    (vectorsStatus, registry) := readasset(sys, files, vectors, Fircompiler->MaxWorkspaceSource);
    (vectorStatus, owner) := readasset(sys, files, vector, Fircompiler->MaxWorkspaceSource);
    (drawingStatus, paths) := readasset(sys, files, drawing, Fircompiler->MaxWorkspaceSource);
    (inkStatus, stroke) := readasset(sys, files, ink, Fircompiler->MaxWorkspaceSource);
    (brushStatus, outline) := readasset(sys, files, brush, Fircompiler->MaxWorkspaceSource);
    (shelfStatus, thumbnails) := readasset(sys, files, shelf, Fircompiler->MaxWorkspaceSource);
    (timelineStatus, timelineview) := readasset(sys, files, timeline, Fircompiler->MaxWorkspaceSource);
    (vectorcontrolStatus, vectorbuttons) := readasset(sys, files, vectorcontrol, Fircompiler->MaxWorkspaceSource);
    (diswatchStatus, disinspect) := readasset(sys, files, diswatch, Fircompiler->MaxWorkspaceSource);
    (diswatchdataStatus, disgraph) := readasset(sys, files, diswatchdata, Fircompiler->MaxWorkspaceSource);
    (editpreviewStatus, vectorghost) := readasset(sys, files, editpreview, Fircompiler->MaxWorkspaceSource);
    if (sourceStatus != Idefileops->Ok || sceneStatus != Idefileops->Ok ||
        buttonStatus != Idefileops->Ok || paneStatus != Idefileops->Ok || dialogStatus != Idefileops->Ok ||
        readerStatus != Idefileops->Ok || gestureStatus != Idefileops->Ok ||
        desktopStatus != Idefileops->Ok || auxiliaryStatus != Idefileops->Ok || menuStatus != Idefileops->Ok || welcomeStatus != Idefileops->Ok ||
        tutorialStatus != Idefileops->Ok || tutorialassetsStatus != Idefileops->Ok || tutorialpictureStatus != Idefileops->Ok ||
        bufferStatus != Idefileops->Ok || exchangeStatus != Idefileops->Ok || confirmStatus != Idefileops->Ok ||
        commandsStatus != Idefileops->Ok || terminalStatus != Idefileops->Ok ||
        previewStatus != Idefileops->Ok || inspectorStatus != Idefileops->Ok ||
        debugviewStatus != Idefileops->Ok || watchviewStatus != Idefileops->Ok ||
        debugdataStatus != Idefileops->Ok || groupStatus != Idefileops->Ok ||
        archiveStatus != Idefileops->Ok || tasksStatus != Idefileops->Ok || remoteStatus != Idefileops->Ok ||
        vectorsStatus != Idefileops->Ok || vectorStatus != Idefileops->Ok ||
        drawingStatus != Idefileops->Ok || inkStatus != Idefileops->Ok || brushStatus != Idefileops->Ok || shelfStatus != Idefileops->Ok ||
        timelineStatus != Idefileops->Ok || vectorcontrolStatus != Idefileops->Ok || diswatchStatus != Idefileops->Ok ||
        diswatchdataStatus != Idefileops->Ok || editpreviewStatus != Idefileops->Ok) {
        raise "read AS3 desktop source, scene or control";
    }
    sourcePath := "/project/" + source;
    inputs := array[] of {("/project/" + scene, layout), ("/project/desktop/" + button, control),
        ("/project/desktop/" + pane, window), ("/project/desktop/" + dialog, prompt),
        ("/project/desktop/" + reader, snapshots), ("/project/desktop/" + gesture, capture), ("/project/desktop/" + desktop, composition), ("/project/desktop/" + auxiliary, auxiliarybody),
        ("/project/desktop/" + menu, choices), ("/project/desktop/" + welcome, launchcard),
        ("/project/desktop/" + tutorial, readerpanel), ("/project/desktop/" + tutorialassets, lessonindex),
        ("/project/desktop/" + tutorialpicture, lessondiagram), ("/project/desktop/" + buffer, sourcebuffer),
        ("/project/desktop/" + exchange, transport), ("/project/desktop/" + confirm, promptclose),
        ("/project/desktop/" + commands, tools), ("/project/desktop/" + terminal, shell),
        ("/project/desktop/" + preview, testmovie), ("/project/desktop/" + inspector, watch),
        ("/project/desktop/" + debugview, debugsource), ("/project/desktop/" + watchview, graph),
        ("/project/desktop/" + debugdata, decoder), ("/project/desktop/" + group, tabgroup),
        ("/project/desktop/" + archive, attached), ("/project/desktop/" + tasks, owners),
        ("/project/desktop/" + remote, remoteview), ("/project/desktop/" + vectors, registry),
        ("/project/desktop/" + vector, owner), ("/project/desktop/" + drawing, paths),
        ("/project/desktop/" + ink, stroke), ("/project/desktop/" + brush, outline), ("/project/desktop/" + shelf, thumbnails),
        ("/project/desktop/" + timeline, timelineview), ("/project/desktop/" + vectorcontrol, vectorbuttons), ("/project/desktop/" + diswatch, disinspect),
        ("/project/desktop/" + diswatchdata, disgraph), ("/project/desktop/" + editpreview, vectorghost)};
    (stage, movie, nil, diagnostic, nil, line, nil, nil, location, detail) :=
        native->compileproject(1, 0, input, sourcePath, shelfinputs(sys, files, inputs));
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


# EN: Include the shelf controller and the byte-exact installed menu descriptors.
# RU: Подключить контроллер полки и точные тексты установленных дескрипторов.
shelfinputs(sys: Sys, files: Idefileops, inputs: array of (string, array of byte)):
    array of (string, array of byte)
{
    classes := array[] of {"MovieControls.as3", "Viewer3D.as3", "WorkspaceFiles.as3", "WorkspaceFileJob.as3", "WorkspaceFileWatch.as3", "WorkspaceFileReply.as3", "WorkspaceDirectory.as3", "FileDialog.as3", "FileRowView.as3", "FileScroll.as3", "FileTable.as3", "ViewerModels.as3", "Mesh3D.as3", "RigMesh3D.as3", "SmdRig3D.as3", "RigPose3D.as3", "RigSpline3D.as3", "BvhMotion3D.as3", "AmcMotion3D.as3", "Md5Motion3D.as3", "IqeMotion3D.as3", "XMotion3D.as3", "ViewerMotion3D.as3", "ViewerLayout3D.as3", "Polygon3D.as3", "AsciiStl3D.as3", "MeshProjection.as3", "MeshViewRenderer.as3", "DisEditorDebug.as3",
        "BrushDraft.as3", "BrushHistory.as3", "BrushTransform.as3", "BrushPath.as3", "BrushFitQueue.as3", "BrushProtection.as3", "TimelineBrush.as3", "BrushNodes.as3", "BrushNodeCommands.as3", "BrushSamples.as3", "BrushSurface.as3", "SourceDiagnostic.as3", "SourceDiagnosticBalloon.as3", "ShelfMenuSpec.as3", "ShelfActions.as3", "WorkspaceFrame.as3", "SceneObjectMenu.as3", "RightShelf.as3", "VectorRasters.as3", "VectorScope.as3", "WorkspaceCrashReport.as3", "CrashSource.as3", "InspectorShelf.as3", "InspectorHelp.as3", "WatchValueFormat.as3", "VectorGuides.as3", "VectorGuideControls.as3", "VectorGeometry.as3", "VectorTransfer.as3", "VectorBoolean.as3", "WatchPaths.as3", "SourceCondition.as3", "SourceSymbols.as3", "SourceNavigation.as3", "SourceNavigationIndex.as3", "SourceEditorKeys.as3", "SourceTabHistory.as3", "SourceTabMenu.as3", "SourceTabCloseBatch.as3", "ProjectShelf.as3", "ProjectResultRows.as3", "ProjectShelfScan.as3", "SourceGutter.as3", "SourceDebugBar.as3", "MovieBreakpoints.as3", "MovieBreakpointList.as3", "MovieSourceWatches.as3", "SourceLineMarks.as3", "SourceEditHistory.as3", "SourceBreakpoints.as3", "SourceDivider.as3", "HelpReaderLayout.as3", "HelpArticle.as3", "HelpMarkdown.as3", "HelpSearch.as3", "HelpExampleActions.as3", "SourceChoices.as3", "SourceCompletion.as3", "SourceCatalog.as3", "SourceReferenceMenu.as3", "SourceEditMenu.as3", "MovieLaunch.as3", "MovieEditorDebug.as3", "MovieWatchTabs.as3", "MovieWatchCanvas.as3", "MovieWatchCard.as3", "MovieWatchHistory.as3", "MovieWatchViewport.as3", "WatchDragLayers.as3", "MovieWatchTools.as3", "SourceTextDrag.as3", "WheelPreview.as3", "ShapePicker.as3", "WatchFormula.as3", "WatchGraph.as3", "ProjectSearch.as3", "DesktopAtlas.as3", "DesktopSkin.as3", "ScenePalette.as3", "ScenePaletteDrawing.as3", "VectorPath.as3", "VectorTransform.as3"};
    combined := array[len inputs + len classes + 1] of (string, array of byte);
    combined[:] = inputs;
    for (i := 0; i < len classes; i++) {
        (status, data) := readasset(sys, files, classes[i], Fircompiler->MaxWorkspaceSource);
        if (status != Idefileops->Ok) {
            raise "read AS3 shelf source " + classes[i];
        }
        combined[len inputs + i] = ("/project/desktop/" + classes[i], data);
    }
    profiles := array[] of {"desktop", "source", "clip-source", "vector", "scene", "clip-timeline", "clip-artwork", "clip-preview", "terminal", "inspector",
        "debug-dis", "debug-remote", "debug-movie", "debug-stack", "debug-dis-watch", "debug-remote-watch", "debug-movie-watch", "debug-edit", "debug-source", "debug-archive"};
    # EN: Isolate generated XML from the shelf code within the compiler's per-unit source budget.
    # RU: Вынести сгенерированный XML из полки в отдельный модуль в пределах лимита компилятора.
    source := "package desktop { public final class ShelfProfiles { public static function description(profile:String):String {\n";
    # EN: Give each descriptor its own FIR expression table, independent of the other menus.
    # RU: Выделить каждому описанию свою таблицу выражений FIR независимо от остальных меню.
    methods := "";
    for (i = 0; i < len profiles; i++) {
        path := "shelf/" + profiles[i] + ".xml";
        (status, data) := readasset(sys, files, path, 8192);
        if (status != Idefileops->Ok || len data == 0) {
            raise "read right shelf descriptor " + path;
        }
        method := "menu" + string i;
        source += "if (profile == \"" + profiles[i] + "\") { return ShelfProfiles." + method + "(); }\n";
        methods += "public static function " + method + "():String { return " + shelfstring(string data) + "; }\n";
    }
    source += "return \"\"; }\n" + methods + "} }";
    combined[len combined - 1] = ("/project/desktop/ShelfProfiles.as3", array of byte source);
    return combined;
}


ShelfLiteralScalars: con 48; # XML scalars per AS3 literal, including multi-byte UTF-8 / скаляры XML в литерале AS3.

# EN: Quote exact XML in UTF-8 chunks below the AS3 token limit.
# RU: Перенести точный UTF-8 XML частями в пределах размера токена AS3.
shelfstring(data: string): string
{
    result := "\"";
    for (i := 0; i < len data; i++) {
        if (i > 0 && i % ShelfLiteralScalars == 0) {
            result += "\" + \"";
        }
        case data[i] {
        '\n' => result += "\\n";
        '\r' => result += "\\r";
        '\t' => result += "\\t";
        '"' or '\\' => result += "\\" + data[i:i+1];
        * => result += data[i:i+1];
        }
    }
    return result + "\"";
}
