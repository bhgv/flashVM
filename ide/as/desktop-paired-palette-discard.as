// Copyright (c) 2026 bhgv
// EN: Stage and publish drawer and toolbar changes on a retained desktop scene.
// RU: Подготовить и показать изменения палитры на существующей сцене desktop.


// [GC:] EN: Remove the incomplete drawer clip and forget its menu records.
// RU: Удалить незавершённый клип палитры и забыть его записи.
function discardDesktopPalette() {
    if (desktopPaletteUpdate) {
        if (desktopPaletteUpdate.clip) {
            var removed = desktopPaletteUpdate.clip.removeMovieClip();
        }
        desktopPaletteUpdate = false;
    }
}
