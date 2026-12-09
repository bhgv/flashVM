// Copyright (c) 2026 bhgv
// EN: Handle scene, palette and input admission records.
// RU: Обработать записи сцены, палитры и допуска ввода.


function applyDesktopMetadata(kind) {
    var terminal = _root.desktopShellMetadata(kind, desktopWire);
    var svg = _root.stageDesktopSVG(kind, desktopWire);
    if (!kind.indexOf("00010021")) {
        desktopBegan = _root.beginDesktopScene();
    }
    if (!kind.indexOf("0001002b")) {
        desktopBegan = _root.beginDesktopPalette();
    }
    if (!kind.indexOf("0001002c")) {
        var received = _root.receiveDesktopDrops();
    }
    if (!kind.indexOf("0001002e")) {
        var viewport = _root.acknowledgeDesktopViewport();
    }
    if (!kind.indexOf("0001002f")) {
        desktopRecentLabels = desktopWire.substr(53);
        if (!desktopWire.substr(37, 8).indexOf("00000001")) {
            desktopWelcome = true;
        }
        if (desktopInputEnabled * desktopMenuOpen) {
            var drawer = _root.showDesktopMenu(desktopMenuOpen, desktopMenuBody, desktopMenuOffset);
            desktopPresentation = desktopPresentation + 1;
            var presented = hostInput.publishFrame(desktopPresentation, true);
        }
    }
    if (!kind.indexOf("0001002d") * !(desktopWire.length - 53) * !desktopOpen *
        !desktopWire.substr(29, 8).indexOf(desktopFrontTicket)) {
        desktopReady = !desktopInkSending * !desktopDragInFlight;
        desktopEditorInputHeld = false;
    }
    if (!kind.indexOf("00010032") * !desktopWire.substr(29, 8).indexOf(desktopFrontTicket)) {
        var searched = _root.queueDesktopEditorSearch(desktopWire);
    }
    if (!kind.indexOf("00010036") * !!desktopOpen * !desktopWire.substr(29, 8).indexOf(desktopTicket)) {
        var marked = ("0x" + desktopWire.substr(37, 8)) * 1;
        var slot = Math.floor(marked / 262144);
        marked = marked - slot * 262144;
        var mode = Math.floor(marked / 65536);
        var initial = desktopWire.substr(53);
        var ticket = 0;
        if (mode) {
            ticket = ("0x" + initial.substr(0, 8)) * 1;
            initial = initial.substr(8);
        }
        desktopStagedField = [initial, ("0x" + desktopWire.substr(45, 8)) * 1,
            marked - mode * 65536, mode, slot, ticket];
    }
    if (!kind.indexOf("00010037")) {
        var edited = _root.acknowledgeDesktopFileEdit(desktopWire);
    }
    if (!kind.indexOf("00010038")) {
        var refused = _root.refuseDesktopWorkspacePath(desktopWire);
    }
    if (!kind.indexOf("00010039")) {
        var watch = _root.recvDesktopWatch(desktopWire);
    }
    if (kind == "0001003a") {
        var points = _root.recvDesktopBreakpointView(desktopWire);
    }
    if (kind == "0001003c") {
        var sources = _root.recvDesktopDebugCatalog(desktopWire);
    }
    if (kind == "0001003d") {
        var launch = _root.recvDesktopRunAsset(desktopWire);
    }
    if (!kind.indexOf("0001003b")) {
        var tasks = _root.recvDesktopDebugTasks(desktopWire.substr(53), ("0x" + desktopWire.substr(29, 8)) * 1);
    }
}
