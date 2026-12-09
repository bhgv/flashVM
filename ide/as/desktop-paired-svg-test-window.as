// Copyright (c) 2026 bhgv
// EN: Present a frozen test stage in the IDE's independent floating layer.
// RU: Показывать сцену снимка в независимом плавающем слое IDE.


// EN: Fit the stage to the window and replace its bitmap only on guest revision.
// RU: Вписать сцену в окно и менять растр только при смене ревизии гостя.
paintDesktopMovieWindow = function(note) {
    var pane = note.pane;
    var guest = note.preview.sceneMovie;
    var film = pane.getInstanceAtDepth(6);
    pane.details._visible = !guest.image;
    var shelf = 0;
    if (note.preview.sceneDebug) {
        shelf = _root.desktopMovieClipShelfWidth(pane);
        var clipTree = _root.desktopMovieClipTree(note.preview);
        var sidebar = pane.getInstanceAtDepth(32);
        if (!sidebar || sidebar.treeRevision != clipTree.revision) {
            var tree = _root.paintDesktopMovieClipTree(note.preview, pane);
        }
    }
    if (guest.image) {
        var image = guest.image;
        if (!film) {
            film = pane.createEmptyMovieClip("testStage", 6);
            var debug = !!note.preview.sceneDebug;
            var top = 26 + 23 * debug;
            var height = pane._hitHeight - 33 - 45 * debug;
            var zoom = Math.min(Math.max(1, pane._hitWidth - shelf - 16) / image.width, Math.max(1, height) / image.height);
            film._xscale = 100 * zoom;
            film._yscale = 100 * zoom;
            film._x = (pane._hitWidth + shelf - image.width * zoom) / 2;
            film._y = top + (height - image.height * zoom) / 2;
        }
        if (film.previewRevision != guest.revision) {
            var bitmap = film.attachBitmap(image, 1, "never", true);
            film.previewRevision = guest.revision;
        }
        if (note.preview.sceneDebug) {
            var outline = _root.paintDesktopMovieClipBox(note.preview, film);
        }
    } else {
        if (film) {
            var removed = film.removeMovieClip();
        }
    }
    if (note.preview.sceneDebug) {
        var status = _root.paintDesktopMovieDebugStatus(note.preview, pane);
    }
};


// EN: Open, raise or clear this editor's exact test window while the build runs.
// RU: Открыть, поднять либо очистить окно проверки этого редактора на время сборки.
openDesktopMovieWindow = function(editor, text) {
    var title = "Test Movie";
    if (editor.sceneDebug) {
        title = "Debug Movie";
    }
    if (editor.disDisplay) {
        title = "Dis display · " + editor.path.substr(editor.path.lastIndexOf("/") + 1);
    }
    editor.movieWindow = _root.openDesktopFloatingNote(editor.movieWindow, title, text,
        Math.max(90, (desktopFrontWidth - 574) / 2), 64, false, editor);
    var painted = _root.paintDesktopMovieWindow(editor.movieWindow);
    var shown = _root.presentDesktopEditor(editor.movieWindow.pane);
};
