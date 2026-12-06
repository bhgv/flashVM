// Copyright (c) 2026 bhgv
// EN: Create the desktop layer MovieClips for one staged scene.
// RU: Создать слои MovieClip для одного снимка desktop.


// EN: Set the table transform from the same anchor and offsets used by Dis hit admission.
// RU: Настроить матрицу стола по той же точке и смещениям, что использует Dis.
function setupDesktopLayers() {
    desktopStageLayer = desktopPending.createEmptyMovieClip("stage", 1);
    var windows = desktopPending.createEmptyMovieClip("windows", 2);
    windows._dragRasterKey = 0 - 1; // EN/RU: All cached panes / все кэшируемые панели.
    desktopTableLayer = windows.createEmptyMovieClip("table", 1);
    desktopLeftLayer = desktopPending.createEmptyMovieClip("leftRail", 3);
    desktopRightLayer = desktopPending.createEmptyMovieClip("rightRail", 4);
    var code = windows.createEmptyMovieClip("floatingCode", 2);
    code._dragRasterKey = 0 - 3; // EN/RU: Start of floating panes / начало плавающих окон.
    desktopOverlayLayer = windows.createEmptyMovieClip("overlay", 3);
    desktopOverlayLayer._dragRasterKey = 0 - 2; // EN/RU: Start of fixed panes / начало неподвижных окон.
    var palettes = desktopPending.createEmptyMovieClip("palettes", desktopPaletteLayerDepth);
    var companions = palettes.createEmptyMovieClip("scenePalettes", 0);
    desktopStagedPalette = palettes.createEmptyMovieClip("drawer1", 1);
    desktopDialogLayer = desktopPending.createEmptyMovieClip("dialogs", desktopDialogLayerDepth);
    desktopTableLayer._xscale = 100 * desktopScale;
    desktopTableLayer._yscale = 100 * desktopScale;
    desktopTableX = 84 * (1 - desktopScale) + desktopPan;
    desktopTableY = 48 * (1 - desktopScale) - desktopScroll;
    desktopTableLayer._x = desktopTableX;
    desktopTableLayer._y = desktopTableY;
    desktopStagedGroups = "000000000000000000000000000000000000000000000000000000000000000000000000";
}


// EN: Resolve a descriptor's logical depth in either staged or displayed chrome.
// RU: Найти слой описателя по логической глубине подготовленной или видимой сцены.
function desktopLayer(scene, depth) {
    var layer = scene.getInstanceAtDepth(depth);
    if (!(depth - 2)) {
        layer = layer.table;
    }
    if (!(depth - 5)) {
        layer = scene.getInstanceAtDepth(2).overlay;
    }
    return layer;
}
