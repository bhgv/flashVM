// Copyright (c) 2026 bhgv
// EN: Export an ordered SVG scene snapshot on an independent VFS worker.
// RU: Экспортировать упорядоченный снимок сцены SVG отдельным потоком VFS.


// EN: Build and verify the movie before opening a new workspace file.
// RU: Собрать и проверить ролик перед созданием нового файла.
asinc function writeDesktopSVGMovie(path, source, modelTools, exportTools) {
    var makeModel = modelTools[0];
    var makeTimeline = modelTools[1];
    var makeTween = modelTools[2];
    var makeMovie = modelTools[3];
    var makeSymbols = modelTools[4];
    var compile = modelTools[5];
    var fileTools = modelTools[6];
    var makeGroups = fileTools[0];
    var makeCodec = fileTools[1];
    var makeSceneFile = fileTools[2];
    var makeActions = fileTools[3];
    var compileAction = fileTools[4];
    var scriptBytes = fileTools[5];
    var makeSceneRead = fileTools[6];
    var model = makeModel();
    var timeline = makeTimeline(model);
    var sampler = makeTween(model);
    var movie = makeMovie(model);
    var frameScripts = makeActions(model);
    var symbols = makeSymbols(model, exportTools[2]);
    var groups = makeGroups(model, exportTools[2]);
    var codec = makeCodec();
    var fileCodec = makeSceneFile(model, codec, false, makeSceneRead);
    var readScene = fileCodec[0];
    var scene = readScene(source);
    if (!scene) {
        var readPaths = codec[1];
        model.shapes = readPaths(source);
        var tagged = model.identify(model.shapes);
        scene = model.sceneValue();
    }
    var frames = model.actionFrames(scene);
    var actions = [];
    var failure = "";
    var index = 0;
    while (!failure * Math.max(0, frames.length - index)) {
        var frame = frames[index];
        var result = compileAction(vfs, String, scriptBytes(scene[2][frame]));
        if (result[0]) {
            actions[frame] = result[0];
        } else {
            failure = "Frame " + frame + " " + result[1];
        }
        index = index + 1;
    }
    var parts = false;
    if (!failure) {
        var decoder = exportTools.push(flash.display.BitmapData);
        parts = compile(model, scene, exportTools, actions);
    }
    var size = 0;
    if (parts) {
        var file = vfs.open(path, "wx");
        var at = 0;
        var valid = true;
        while (valid * Math.max(0, parts.length - at)) {
            var part = parts[at];
            var offset = 0;
            while (valid * Math.max(0, part.length - offset)) {
                var bytes = part.slice(offset, offset + 2048);
                var count = file.write(bytes);
                valid = !(count - bytes.length);
                offset = offset + bytes.length;
                size = size + bytes.length;
            }
            at = at + 1;
        }
        var flushed = file.flush();
        var closed = file.close();
        size = size * valid * !!flushed * !!closed;
    }
    var outcome = size;
    if (failure) {
        outcome = "!" + failure;
    }
    return outcome;
}


// EN: Admit one explicit export in document order; retain later edits in the editor.
// RU: Принять один явный экспорт по порядку правок и сохранить последующие правки.
exportDesktopSVGMovie = function(editor, path) {
    var suffix = path.substr(Math.max(0, path.length - 4));
    if (Math.max(0, path.length - 4) * !suffix.indexOf(".swf") * !editor.sceneExport) {
        editor.sceneExport = true;
        editor.sceneNotice = "Exporting SWF";
        var queued = _root.queueDesktopEditorJob(editor, ["movieSnapshot"], function(reply) {
            var task = _root.writeDesktopSVGMovie(path, reply[2],
                [_root.desktopSVGModel, _root.desktopSVGTimeline, _root.desktopSVGTween,
                    _root.desktopSVGMovie, _root.desktopSVGSymbols, _root.desktopSWFMovie,
                    [_root.desktopSVGGroups, _root.desktopSVGCodec, _root.desktopSVGSceneFile,
                        _root.desktopSVGFrameModel, _root.desktopCompileFrame, _root.desktopFrameBytes,
                        _root.desktopSVGSceneRead]],
                [_root.desktopSWFBits, _root.desktopSWFShape, _root.desktopSVGBounds,
                    _root.desktopSWFCubic, _root.desktopSWFRecords, _root.desktopSWFAssets, _root.desktopSWFImage]);
            editor.sceneExport = task;
            var watched = task.onDone(function(result) {
                editor.sceneExport = false;
                if (!editor.closed) {
                    editor.sceneNotice = "Export failed. Check the artwork and choose a new .swf path.";
                    if (!result.status * !!result.value) {
                        var outcome = "" + result.value;
                        if (!outcome.indexOf("!")) {
                            editor.sceneNotice = outcome.substr(1);
                        } else {
                            editor.sceneNotice = "SWF saved (" + outcome + " bytes)";
                        }
                    }
                    var painted = _root.paintDesktopSVGScenePanel(editor);
                    var shown = _root.presentDesktopEditor(editor.pane);
                }
            });
        });
    } else {
        editor.sceneNotice = "Choose a new .swf path when export is idle.";
    }
    var painted = _root.paintDesktopSVGScenePanel(editor);
    var shown = _root.presentDesktopEditor(editor.pane);
};
