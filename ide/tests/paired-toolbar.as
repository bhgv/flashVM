// Copyright (c) 2026 bhgv
// EN: Check the displayed Build, Terminal and Debug controls on the paired scene.
// RU: Проверить видимые команды Build, Terminal и Debug в парной сцене.


// EN: Observe each applied reply and advance one step per completed scene.
// RU: Наблюдать применённые ответы и продвигаться на шаг по завершённой сцене.
function onDesktopRecord() {
    var kind = desktopWire.substr(21, 8);
    if (!kind.indexOf("00010021")) {
        toolbarLog = "";
        toolbarTerminal = "";
        toolbarTerminalSlot = "";
        toolbarTerminalFocused = false;
        toolbarDebugger = false;
    }
    if (!kind.indexOf("00010033")) {
        toolbarTerminalSlot = desktopWire.substr(37, 8);
        toolbarTerminalFocused = !desktopWire.substr(53, 8).indexOf("00000001");
    }
    if (!kind.indexOf("00010022")) {
        var caption = desktopWire.substr(125);
        if (!desktopWire.substr(37, 16).indexOf("0000000200000000")) {
            toolbarLog = caption;
        }
        if (!!toolbarTerminalSlot * !desktopWire.substr(37, 8).indexOf(toolbarTerminalSlot) *
            !caption.indexOf("Terminal\n")) {
            toolbarTerminal = caption;
        }
        if (!caption.indexOf("Debug: source\n")) {
            toolbarDebugger = true;
        }
    }
    if (!toolbarPhase) {
        toolbarPhase = 0;
    }
    var phase = toolbarPhase;
    var committed = !kind.indexOf("00010023");
    if (committed * !toolbarScrollbarsChecked) {
        toolbarScrollbarsChecked = true;
        toolbarScrollbarResult = _root.checkPairedScrollbars();
    }
    var pointer = "fvd1:000000010000000100010024" + desktopFrontTicket;
    var testedBuild = _root.testBuildToolbar(phase, committed, pointer);
    var testedShell = _root.testShellToolbar(phase, committed, kind);
    if (committed * !(phase - 14) * (toolbarTerminal.indexOf("[Shell exited]") + 1)) {
        toolbarPhase = 15;
        desktopOutgoing = pointer + "000003a4000000c5000000010000000e0000002dffffffff";
    }
    if (committed * !(phase - 15)) {
        var layer = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
        var menu = layer.getInstanceAtDepth(desktopFrontPaletteDepth);
        if (menu.getChildDepthAtPoint(766, 197)) {
            toolbarPhase = 16;
            desktopOutgoing = pointer + "000002fe000000c5000000010000000100000048ffffffff";
        }
    }
    if (committed * !(phase - 16) * toolbarDebugger) {
        toolbarPhase = 17;
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
}
