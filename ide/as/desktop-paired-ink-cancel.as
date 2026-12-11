// Copyright (c) 2026 bhgv
// EN: Release the transitory stroke display on cancellation or scene replacement.
// RU: Снять временное отображение при отмене или смене снимка.


// EN: Drop the live overlay, optionally presenting its pane after removal.
// RU: Убрать живое наложение и при необходимости показать панель после удаления.
function discardDesktopInk(present) {
    var pane = desktopInkPane;
    desktopInkRemoved = desktopInkClip.removeMovieClip();
    desktopInkClip = false;
    desktopInkSamples = false;
    desktopInkPane = false;
    desktopInkViewport = false;
    if (present) {
        desktopInkPresented = _root.publishDesktopInk(pane, false);
    }
}
