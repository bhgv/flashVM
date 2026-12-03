// Copyright (c) 2026 bhgv
// EN: Stage one coherent desktop snapshot and layer graph.
// RU: Подготовить целостный снимок desktop и его слои.


// EN: Read BeginView from the current wire record and prepare an invisible scene.
// RU: Прочитать BeginView и подготовить невидимый снимок.
function beginDesktopScene() {
    // EN: Unsolicited output can start a scene while regular input is ready.
    // RU: Фоновый вывод может начать снимок при готовом обычном вводе.
    desktopReady = false;
    desktopStagedPaneWorkers = [];
    desktopStagedEditors = [];
    desktopStagedTerminals = [];
    desktopStagedSVG = [];
    desktopStagedField = false;
    desktopStagedEditorClips = [];
    var discarded = _root.discardDesktopPalette();
    var reset = _root.resetDesktopVectorScene();
    // Reuse the hidden depth. Keep the preceding scene visible during transfer.
    // Переиспользовать скрытую глубину, оставляя предыдущую сцену видимой.
    desktopDepth = 21 - desktopFrontDepth;
    desktopStagedActive = 0;
    desktopStagedHelpShown = false;
    desktopPending = _root.createEmptyMovieClip("desktopScene" + desktopDepth, desktopDepth);
    desktopPending._visible = false;
    desktopDragAck = ("0x" + desktopWire.substr(29, 8)) * 1;
    desktopTicket = desktopWire.substr(53, 8);
    desktopExpected = ("0x" + desktopWire.substr(61, 8)) * 1;
    desktopScroll = ("0x" + desktopWire.substr(69, 8)) * 1;
    desktopScale = ("0x" + desktopWire.substr(77, 8)) / 100;
    desktopPan = ("0x" + desktopWire.substr(85, 8)) * 1;
    desktopReveal = desktopWire.substr(93, 8);
    if (desktopSign.indexOf(desktopWire.substr(85, 1)) + 1) {
        desktopPan = desktopPan - 65536 * 65536;
    }
    desktopWidth = ("0x" + desktopWire.substr(37, 8)) * 1;
    desktopHeight = ("0x" + desktopWire.substr(45, 8)) * 1;
    desktopLayersSet = _root.setupDesktopLayers();
    desktopSeen = 0;
    desktopStagedOrder = "";
    desktopEmptySource = "0000000000000000000000000";
    desktopEmptySources = desktopEmptySource + desktopEmptySource + desktopEmptySource + desktopEmptySource;
    desktopSources = desktopEmptySources + desktopEmptySources;
    desktopVectorCount = 0;
    desktopVectorFailed = false;
    desktopVectorSlots = "";
    desktopEmptyCamera = "00000064000001f40000012c0";
    desktopEmptyCameras = desktopEmptyCamera + desktopEmptyCamera + desktopEmptyCamera + desktopEmptyCamera;
    desktopStagedVectorCameras = desktopEmptyCameras + desktopEmptyCameras;
    desktopStagedInkStyles = desktopEmptySources + desktopEmptySources;
    desktopOpen = desktopTicket;
}
