// Copyright (c) 2026 bhgv
// EN: Sample live MovieClip rotation and the presented Test Movie bitmap.
// RU: Проверить вращение MovieClip и показанный растр окна Test Movie.

movieRotationStage = 0; // EN/RU: Last requested UI step / последняя команда интерфейса.
movieRotationDeadline = getTimer() + 18000; // EN/RU: Bound the owner-loop check / предел ожидания.
movieRotationSource = "this._rotation += 2;\n\nthis.gotoAndPlay(1);\ntrace(\"ROTATE \" + Math.round(this._rotation));";


// EN: Sample the left artwork region of the guest image at a fixed grid of pixel coordinates.
// RU: Снять отсчёты левой области рисунка гостя по фиксированной сетке пикселей.
movieRotationRaster = function(image) {
    var pixels = [];
    var y = 52;
    while (y <= 186 && y < image.height) {
        var x = 68;
        while (x <= 226 && x < image.width) {
            var sampled = pixels.push(image.getPixel(x, y));
            x = x + 7;
        }
        y = y + 7;
    }
    return pixels.join(",");
};


// EN: Check the document worker still holds the accepted code and type a deliberately invalid draft.
// RU: Проверить принятый код у потока документа и ввести заведомо неверный черновик.
checkPairedMovieRotationAccepted = function(editor, draft) {
    var checked = _root.queueDesktopEditorJob(editor, ["clipSourceRead", 1], function(reply) {
        if (reply[2][2] == movieRotationAccepted && draft.synced == movieRotationRevision &&
            _root.dirtyDesktopClipDraft(draft)) {
            trace("PASS Run Test restarted with the latest draft and preserved accepted source");
            movieRotationTypedRevision = draft.frame[6];
            movieRotationStage = 7;
            var typed = _root.handleDesktopClipWindowKey(draft, 4, 0, 0, "\nvar broken = ;", false);
        }
    });
};


// EN: Open the code window, optionally type the draft, and issue the real shelf Test command.
// RU: Открыть окно кода, при необходимости ввести черновик и вызвать штатный Test с полки.
startPairedMovieRotation = function(editor, draft, step) {
    if (step == 0 && desktopReady && editor.frame && !editor.pending && !editor.queue.length) {
        movieRotationStage = 1;
        var focused = _root.focusDesktopSVG(editor, false);
        var opened = _root.openDesktopClipSource(editor, 1);
    }
    if (step == 1 && draft.frame && !draft.pending) {
        movieRotationStage = 2;
        movieRotationDraft = !draft.original;
        if (movieRotationDraft) {
            var typed = _root.handleDesktopClipWindowKey(draft, 4, 0, 0, movieRotationSource, false);
        }
    }
    if (step == 2 && !draft.pending && !draft.queue.length && (!movieRotationDraft || _root.dirtyDesktopClipDraft(draft))) {
        movieRotationStage = 3;
        movieRotationAccepted = draft.original;
        movieRotationRevision = draft.synced;
        var tested = _root.dispatchDesktopChromeCommand(1, 62);
    }
};


// EN: Await successive angles and a changed bitmap that reached the floating Test window.
// RU: Дождаться последовательных углов и изменённого растра в плавающем окне Test.
observePairedMovieRotation = function(editor, draft) {
    var guest = editor.sceneMovie;
    var stage = editor.movieWindow.pane.getInstanceAtDepth(6);
    if (stage.previewRevision == guest.revision && guest.revision != movieRotationImageRevision) {
        movieRotationImageRevision = guest.revision;
        var sample = _root.movieRotationRaster(guest.image);
        if (!movieRotationFirstRaster) {
            movieRotationFirstRaster = sample;
        } else {
            if (sample != movieRotationFirstRaster) {
                movieRotationChanged = true;
            }
        }
    }
    if (guest.output.indexOf("ROTATE 2\nROTATE 4\nROTATE 6") >= 0 && movieRotationChanged &&
        !draft.closed && draft.original == movieRotationAccepted && draft.synced == movieRotationRevision &&
        _root.dirtyDesktopClipDraft(draft) == movieRotationDraft) {
        trace("PASS Run Test advanced the one-frame MovieClip rotation");
        trace("PASS Run Test presented a changed raster");
        trace("PASS Run Test preserved the open MovieClip source");
        if (movieRotationDraft) {
            movieRotationStage = 4;
            movieRotationGuest = guest;
            movieRotationTypedRevision = draft.frame[6];
            var typed = _root.handleDesktopClipWindowKey(draft, 4, 0, 0, "\ntrace(\"SECOND SOURCE\");", false);
        } else {
            movieRotationStage = 9;
        }
    }
};


// EN: Restart through the shelf twice and distinguish fresh text from stale compilation output.
// RU: Дважды перезапустить с полки и различить свежий текст и результат прежней сборки.
restartPairedMovieRotation = function(editor, draft, step) {
    if (step == 4 && draft.frame[6] > movieRotationTypedRevision && !draft.pending && !draft.queue.length) {
        movieRotationStage = 5;
        var restarted = _root.dispatchDesktopChromeCommand(1, 62);
    }
    if (step == 5 && editor.sceneMovie != movieRotationGuest && editor.sceneMovie.output &&
        editor.sceneMovie.output.indexOf("SECOND SOURCE") >= 0) {
        movieRotationStage = 6;
        var checked = _root.checkPairedMovieRotationAccepted(editor, draft);
    }
    if (step == 7 && draft.frame[6] > movieRotationTypedRevision && !draft.pending && !draft.queue.length) {
        movieRotationStage = 8;
        var restarted = _root.dispatchDesktopChromeCommand(1, 62);
    }
    if (step == 8 && !editor.sceneTesting && editor.movieOutput.indexOf("Actor frame 1") >= 0 &&
        !draft.closed && _root.dirtyDesktopClipDraft(draft)) {
        trace("PASS Run Test reported the invalid draft instead of running the old movie");
        movieRotationStage = 9;
    }
};


// EN: Drive each observation from an owner-loop timer, then retire the guest and draft.
// RU: Выполнять наблюдения по таймеру владельца, затем закрыть проигрыватель и черновик.
pollPairedMovieRotation = function() {
    var editor = desktopSVG[1];
    var draft = editor.clipDrafts[1];
    var step = movieRotationStage;
    if (step < 3) {
        var started = _root.startPairedMovieRotation(editor, draft, step);
    } else {
        if (step == 3 && editor.sceneMovie.image) {
            var frame = _root.observePairedMovieRotation(editor, draft);
        }
        if (step >= 4) {
            var restarted = _root.restartPairedMovieRotation(editor, draft, step);
        }
    }
    if (movieRotationStage < 9 && getTimer() < movieRotationDeadline) {
        var timer = setTimeout(_root.pollPairedMovieRotation, 15);
    } else {
        if (movieRotationStage != 9) {
            trace("FAIL Run Test rotation at step " + movieRotationStage + " · " + editor.movieOutput);
            trace("Raster changed=" + !!movieRotationChanged + " · draft=" + !!movieRotationDraft);
        }
        var stopped = _root.stopDesktopSVGTest(editor);
        var closed = _root.closeDesktopClipWindow(draft);
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    }
};

movieRotationTimer = setTimeout(_root.pollPairedMovieRotation, 15); // EN/RU: First owner-loop probe / первый опрос владельца.
