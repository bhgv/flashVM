// Copyright (c) 2026 bhgv
// EN: Check compound paint and animation in the AS2 IDE's own Test Movie guest.
// RU: Проверить составную заливку и движение в Test Movie рабочего стола AS2.

brushPreviewStarted = getTimer();
brushPreviewPhase = 0;
brushPreviewRevision = 0;
brushPreviewFrames = 0;
// EN: Wait for the stock Scene menu and verify its guest's published raster.
// RU: Дождаться штатного меню сцены и проверить растр его гостя.
pollPairedBrushPreview = function() {
    var editor = desktopSVG[1];
    if (!brushPreviewPhase * desktopReady * !!editor.frame * !editor.pending * !editor.queue.length) {
        brushPreviewPhase = 1;
        var tab = _root.pressDesktopSVGScene(editor, 4);
        var test = _root.pressDesktopSVGScene(editor, 62);
    }
    var guest = editor.sceneMovie;
    var image = guest.image;
    if (brushPreviewPhase == 1 && image) {
        var correct = !(image.getPixel(212, 176) - 2382532) * !(image.getPixel(318, 176) - 2382532) *
            !(image.getPixel(402, 176) - 16777215) * !(image.getPixel(450, 176) - 2382532);
        var at = 160;
        while (correct * Math.max(0, 461 - at)) {
            correct = !(image.getPixel(at, 270) - 2382532) *
                !(image.getPixel(at, 324 + (at - 140) / 2) - 2382532);
            at = at + 2;
        }
        if (correct) {
            trace("PASS AS2 shell brush coverage and intentional hole");
        } else {
            trace("FAIL AS2 shell brush coverage at x " + at + " and overlap " + image.getPixel(318, 176));
        }
        brushPreviewPhase = 2;
    }
    if (brushPreviewPhase == 2 && image) {
        var pointer = _root.sendDesktopSVGTestPointer(editor, 1, [true, 480 + getTimer() % 75, 325]);
        if (guest.revision - brushPreviewRevision) {
            brushPreviewRevision = guest.revision;
            brushPreviewFrames = brushPreviewFrames + 1;
        }
        if (!Math.max(0, 8 - brushPreviewFrames)) {
            trace("PASS AS2 shell movie kept publishing during pointer movement");
            brushPreviewPhase = 3;
        }
    }
    if (!Math.max(0, 65000 - getTimer() + brushPreviewStarted) || brushPreviewPhase == 3) {
        if (brushPreviewPhase != 3) {
            trace("FAIL AS2 shell test phase " + brushPreviewPhase + " with " + brushPreviewFrames + " frames " + editor.sceneNotice);
        }
        var closed = _root.stopDesktopSVGTest(editor);
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    } else {
        var scheduled = setTimeout(_root.pollPairedBrushPreview, 40);
    }
};
brushPreviewTimer = setTimeout(_root.pollPairedBrushPreview, 40);
