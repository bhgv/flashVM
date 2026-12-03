// Copyright (c) 2026 bhgv
// EN: Create the desktop layer MovieClips for one staged scene.
// RU: Создать слои MovieClip для одного снимка desktop.


// EN: Set the table transform from the same anchor and offsets used by Dis hit admission.
// RU: Настроить матрицу стола по той же точке и смещениям, что использует Dis.
function setupDesktopLayers() {
    desktopStageLayer = desktopPending.createEmptyMovieClip("stage", 1);
    desktopTableLayer = desktopPending.createEmptyMovieClip("table", 2);
    desktopTableLayer._dragRasterKey = 0 - 1;
    desktopLeftLayer = desktopPending.createEmptyMovieClip("leftRail", 3);
    desktopRightLayer = desktopPending.createEmptyMovieClip("rightRail", 4);
    desktopOverlayLayer = desktopPending.createEmptyMovieClip("overlay", 5);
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
