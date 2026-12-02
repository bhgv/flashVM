// Copyright (c) 2026 bhgv
// EN: Drive the displayed Build palette and its named actions.
// RU: Провести команды через видимую палитру Build.


// EN: Advance one step for the given test phase after a committed reply.
// RU: Продвинуть данный этап теста на шаг после завершённого ответа.
function testBuildToolbar(phase, committed, pointer) {
    var saved = toolbarLog.indexOf("Build status=0 stage=0") + 1;
    var focus = !(desktopLocalActive - 2);
    var error = toolbarLog.indexOf("No selectable source error") + 1;
    if (committed * (!phase + !(phase - 2) * saved + !(phase - 4) * saved * focus + !(phase - 6) * error)) {
        toolbarPhase = phase + 1;
        desktopOutgoing = pointer + "000003a4000000a5000000010000000e0000002bffffffff";
    }
    if (committed * (!(phase - 1) + !(phase - 3) + !(phase - 5) + !(phase - 7))) {
        var layer = desktopFront.getInstanceAtDepth(desktopPaletteLayerDepth);
        var menu = layer.getInstanceAtDepth(desktopFrontPaletteDepth);
        if (!(phase - 1) * menu.getChildDepthAtPoint(766, 165)) {
            toolbarPhase = 2;
            desktopOutgoing = pointer + "000002fe000000a5000000010000000100000048ffffffff";
        }
        if (!(phase - 3) * menu.getChildDepthAtPoint(864, 165)) {
            toolbarPhase = 4;
            desktopOutgoing = pointer + "00000360000000a500000001000000010000004affffffff";
        }
        if (!(phase - 5) * menu.getChildDepthAtPoint(815, 165)) {
            toolbarPhase = 6;
            desktopOutgoing = pointer + "0000032f000000a5000000010000000100000049ffffffff";
        }
        if (!(phase - 7) * menu.getChildDepthAtPoint(766, 197)) {
            toolbarPhase = 8;
            desktopOutgoing = pointer + "000002fe000000c500000001000000010000004bffffffff";
        }
    }
}
