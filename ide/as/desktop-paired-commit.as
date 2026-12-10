// Copyright (c) 2026 bhgv
// EN: Publish a complete, validated scene while keeping the current native viewport.
// RU: Показать проверенный снимок с сохранением текущих размеров нативного окна.


// EN: Transfer visible scene ownership to the staged MovieClip and wake the raster worker.
// RU: Передать видимый снимок подготовленному MovieClip и разбудить поток растера.
function commitDesktopScene() {
    if (desktopFront) {
        desktopFront._visible = false;
    }
    if (desktopResizeEnabled * (!desktopResizeWidth +
        !(Math.abs(desktopResizeWidth - desktopWidth) + Math.abs(desktopResizeHeight - desktopHeight)))) {
        if (!desktopFrontWidth + Math.abs(desktopWidth - desktopFrontWidth)
            + Math.abs(desktopHeight - desktopFrontHeight)) {
            var viewport = hostInput.commitViewport(desktopWidth, desktopHeight);
        }
    }
    var positions = _root.replayDesktopDrops(desktopDragAck, desktopPending);
    desktopFront = desktopPending;
    desktopFrontDepth = desktopDepth;
    desktopFrontPaletteDepth = 1;
    desktopFront._visible = true;
    desktopFrontOrder = desktopStagedOrder;
    desktopFrontTicket = desktopTicket;
    desktopFrontWidth = desktopWidth;
    desktopFrontHeight = desktopHeight;
    desktopFrontSources = desktopSources;
    desktopFrontGroups = desktopStagedGroups;
    desktopFrontTableX = desktopTableX;
    desktopFrontTableY = desktopTableY;
    desktopFrontTableScale = desktopScale;
    desktopFrontVectorCameras = desktopStagedVectorCameras;
    desktopFrontVectorSlots = desktopVectorSlots;
    desktopFrontInkStyles = desktopStagedInkStyles;
    // EN: A new scene acknowledges that a quit request left the desktop open.
    // RU: Новый снимок подтверждает, что после запроса выхода рабочий стол остался открыт.
    desktopQuitPending = false;
    if (desktopInputEnabled) {
        var editors = _root.commitDesktopEditors();
        var terminals = _root.commitDesktopShells();
        var watch = _root.paintDesktopWatch();
        var drawings = _root.commitDesktopSVG();
        var attachedSource = _root.bindDesktopAttachedSource(desktopFrontWidth, desktopFrontHeight);
        var editableSources = _root.bindDesktopDebugEdits(desktopFrontWidth, desktopFrontHeight);
        var notes = _root.bindDesktopFloatingNotes(desktopFrontWidth, desktopFrontHeight);
        var resizedWindow = _root.rebindDesktopResizeOutline();
        var field = _root.commitDesktopField();
        var files = _root.paintDesktopFileDialog();
        var tutorials = _root.commitDesktopTutorial();
        var welcome = _root.paintDesktopWelcome();
    }
    if (desktopInkClip) {
        desktopInkDiscarded = _root.discardDesktopInk();
    }
    desktopReady = !desktopInkSending * !desktopDragInFlight;
    desktopEditorInputHeld = false;
    if (desktopResizeWidth) {
        var difference = Math.abs(desktopResizeWidth - desktopWidth)
            + Math.abs(desktopResizeHeight - desktopHeight);
        desktopResizePending = !(!difference);
        if (desktopResizePending * desktopResizeEnabled) {
            var preview = _root.previewDesktopViewport(desktopResizeWidth, desktopResizeHeight);
        }
    }
    if (desktopLocalChrome) {
        desktopLocalActive = desktopStagedActive;
        desktopFocusFlight = false;
        desktopHelpShown = desktopStagedHelpShown;
        // EN: An explicit reveal, such as opening the terminal, places its pane.
        // RU: Явное открытие окна, например терминала, задаёт положение стола.
        if (desktopReveal.indexOf(desktopFrontReveal)) {
            desktopFrontReveal = desktopReveal;
            desktopTableOwned = false;
            desktopViewportPending = false;
            desktopViewportFlight = false;
        }
        if (desktopViewportFlight) {
            desktopViewportFlight = false;
        }
        if (desktopMaximizeFlight) {
            var key = desktopMaximizeFlight[0];
            var pending = desktopMaximizePending[key];
            if (!(!pending) * !(pending[0] - desktopMaximizeFlight[1])) {
                desktopMaximizePending[key] = false;
            }
            desktopMaximizeFlight = false;
        }
        var chrome = _root.configureDesktopChrome(desktopPan, desktopScroll);
    }
    if (desktopInputEnabled) {
        var marker = _root.paintDesktopFocusMarker();
        desktopPresentation = desktopPresentation + 1;
        desktopScenePalettesDirty = false;
        desktopPresented = hostInput.publishFrame(desktopPresentation);
    }
    desktopVectorCache = desktopVectorNextCache;
    var retired = _root.retireDesktopPanes();
    desktopSceneEnded = false;
}
