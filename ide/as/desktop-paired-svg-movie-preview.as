// Copyright (c) 2026 bhgv
// EN: Run a frozen SWF in test mode and present its frames over the authoring page.
// RU: Проигрывать снимок SWF в проверке и показывать кадры поверх листа редактора.


// EN: Build the same bytes as export and return a copied primitive to the owner.
// RU: Собрать байты экспорта и вернуть владельцу копию в виде строки.
asinc function buildDesktopSVGTest(source, build, tools, encode, focus) {
    var built = build(source, tools[0], tools[1], vfs, String, flash.display.BitmapData, focus);
    var parts = built[0];
    var result = "!Could not build the test movie";
    if (built[1]) {
        result = "!" + built[1];
    }
    if (parts) {
        var blocks = [];
        var index = 0;
        while (Math.max(0, parts.length - index)) {
            var part = parts[index];
            var offset = 0;
            while (Math.max(0, part.length - offset)) {
                var bytes = part.slice(offset, offset + 2048);
                var added = blocks.push(encode(bytes));
                offset = offset + bytes.length;
            }
            index = index + 1;
        }
        result = blocks.join("");
    }
    return result;
}


// EN: Close this pane's exact guest and invalidate delayed compilation callbacks.
// RU: Закрыть гостя данной панели и отменить отложенные ответы компиляции.
stopDesktopSVGTest = function(editor) {
    if (editor.sceneTesting) {
        editor.sceneTesting = false;
        editor.movieTicket = editor.movieTicket + 1;
        if (editor.movieTask) {
            var cancelled = editor.movieTask.cancel();
            editor.movieTask = false;
        }
        if (editor.movieTimer) {
            var cleared = clearTimeout(editor.movieTimer);
            editor.movieTimer = false;
        }
        if (editor.sceneMovie) {
            var closed = editor.sceneMovie.close();
            editor.sceneMovie = false;
        }
        var overlay = editor.paper.getInstanceAtDepth(20);
        if (overlay) {
            var removed = overlay.removeMovieClip();
        }
        if (!!desktopSVGMoviePress * !(desktopSVGMoviePress[0].slot - editor.slot)) {
            desktopSVGRelease = [desktopSVGMoviePress[1], desktopSVGMoviePress[2]];
            desktopSVGMoviePress = false;
        }
        if (!!desktopSVGMovieHover * !(desktopSVGMovieHover.slot - editor.slot)) {
            desktopSVGMovieHover = false;
        }
        editor.sceneNotice = "";
    }
};


// EN: Paint one frame using an immutable bitmap from the guest. Placement
// follows the page and stays independent of the authoring camera.
// RU: Показать кадр по неизменяемому растру гостя. Позиция следует за листом
// независимо от камеры редактора.
paintDesktopSVGTest = function(editor) {
    var guest = editor.sceneMovie;
    if (!!guest.image * !!editor.paper) {
        var clip = editor.paper.getInstanceAtDepth(20);
        if (!clip) {
            clip = editor.paper.createEmptyMovieClip("moviePreview", 20);
        }
        clip._xscale = editor.scale * 100;
        clip._yscale = editor.scale * 100;
        if (!clip.previewRevision + !!(clip.previewRevision - guest.revision)) {
            var bitmap = clip.attachBitmap(guest.image, 1, "never", true);
            clip.previewRevision = guest.revision;
        }
    }
};


// EN: Retire a failed guest and keep the authoring page and controls usable.
// RU: Закрыть отказавшего гостя, сохраняя доступность листа и инструментов.
failDesktopSVGTest = function(editor, message) {
    var stopped = _root.stopDesktopSVGTest(editor);
    editor.sceneNotice = message;
    var drawn = _root.paintDesktopSVGScenePanel(editor);
    var shown = _root.finishDesktopSVGFrame(editor);
};


// EN: Step the guest once and schedule the next tick at its frozen frame rate.
// RU: Выполнить такт гостя и назначить следующий с частотой снимка ролика.
advanceDesktopSVGTest = function(editor) {
    var guest = editor.sceneMovie;
    if (!!guest * !editor.closed) {
        if (guest.tick()) {
            var overlay = editor.paper.getInstanceAtDepth(20);
            var changed = !overlay + !!(overlay.previewRevision - guest.revision);
            var frame = guest.frame;
            if (changed + !!(frame - editor.movieFrame)) {
                editor.movieFrame = frame;
                var painted = _root.paintDesktopSVGTest(editor);
                var controls = _root.paintDesktopSVGScenePanel(editor);
                var shown = _root.presentDesktopEditor(editor.pane);
            }
            editor.movieTimer = setTimeout(function() {
                editor.movieTimer = false;
                var next = _root.advanceDesktopSVGTest(editor);
            }, 1000 / editor.sceneMovieRate);
        } else {
            var failed = _root.failDesktopSVGTest(editor,
                "Test stopped near frame " + Math.max(1, editor.movieFrame));
        }
    }
};


// EN: Freeze prior edits, compile off-owner and start a fresh test on frame one.
// RU: Зафиксировать предыдущие правки, собрать в фоне и начать с первого кадра.
testDesktopSVGMovie = function(editor, slot) {
    if (editor.sceneTesting) {
        var stopped = _root.stopDesktopSVGTest(editor);
    } else {
        if (hostInput.openMoviePreview) {
            editor.sceneTesting = true;
            editor.movieFrame = 0;
            editor.movieTicket = editor.movieTicket + 1;
            var ticket = editor.movieTicket;
            editor.sceneNotice = "Building test movie";
            var ordered = _root.stopDesktopSVGPlayback(editor);
            var focus = editor.frame[9][12];
            if (slot) {
                focus = slot;
            }
            var queued = _root.queueDesktopEditorJob(editor, ["movieSnapshot"], function(reply) {
                if (!editor.closed * editor.sceneTesting * !(ticket - editor.movieTicket)) {
                    editor.sceneMovieRate = reply[3]; // EN/RU: Guest FPS from snapshot / кадров/с снимка.
                    var task = _root.buildDesktopSVGTest(reply[2], _root.buildDesktopSVGMovie,
                        _root.desktopSVGMovieTools(), _root.desktopFrameHex, focus);
                    editor.movieTask = task;
                    var watched = task.onDone(function(result) {
                        if (!editor.closed * editor.sceneTesting * !(ticket - editor.movieTicket)) {
                            editor.movieTask = false;
                            if (!result.status * !!result.value) {
                                var data = result.value;
                                if (data.indexOf("!")) {
                                    editor.sceneMovie = hostInput.openMoviePreview(data);
                                    if (editor.sceneMovie) {
                                        editor.sceneNotice = "";
                                        var played = _root.advanceDesktopSVGTest(editor);
                                    } else {
                                        var failed = _root.failDesktopSVGTest(editor, "Could not open the test movie");
                                    }
                                } else {
                                    var failed = _root.failDesktopSVGTest(editor, data.substr(1));
                                }
                            } else {
                                var failed = _root.failDesktopSVGTest(editor, "Could not build the test movie");
                            }
                        }
                    });
                }
            });
        } else {
            editor.sceneNotice = "Test requires a graphical player";
        }
    }
};
