// Copyright (c) 2026 bhgv
// EN: Compile a frozen SVG to the common SWF used for file export and playback.
// RU: Собрать общий SWF для записи файла и просмотра из снимка SVG.


// EN: Build one movie from source on a detached context using its VFS and
// standard classes. Return parts or a diagnostic before opening a destination.
// RU: Собрать фильм из исходника в отдельном контексте с его VFS и классами.
// Вернуть блоки либо ошибку до открытия файла назначения.
buildDesktopSVGMovie = function(source, modelTools, exportTools, files, strings, bitmap, focus, uncompressed) {
    var makeModel = modelTools[0];
    var makeTimeline = modelTools[1][0];
    var makeTween = modelTools[2];
    var makeMovie = modelTools[3];
    var makeSymbols = modelTools[4];
    var compile = modelTools[5];
    var fileTools = modelTools[6];
    var makeGroups = fileTools[0];
    var makeCodec = fileTools[1][0];
    var makeSceneFile = fileTools[2];
    var makeActions = fileTools[3];
    var compileAction = fileTools[4];
    var makeSceneRead = fileTools[5];
    var compileClips = fileTools[6];
    var checked = modelTools[9];
    var cache = modelTools[8].slice();


    // EN: Keep the output in the linker's hex representation and reuse exact
    // sources across root and MovieClip frames of this build.
    // RU: Хранить результат в hex для линкера и переиспользовать точные
    // исходники между кадрами сцены и MovieClip данной сборки.
    var compileFrame = function(hex) {
        var ready = checked(cache, hex);
        var result = [ready, ""];
        if (!ready) {
            result = compileAction(files, strings, hex, true);
            if (result[0]) {
                var block = files.hexBytes(result[0]);
                var stored = cache.unshift([hex, block]);
                if (Math.max(0, cache.length - 16)) {
                    var removed = cache.pop();
                }
                result[0] = block;
            }
        }
        return result;
    };
    var model = makeModel();
    var makeClipTimeline = modelTools[7];
    var clipTimeline = makeClipTimeline(model);
    var timeline = makeTimeline(model);
    var codec = makeCodec(fileTools[1][1], true);
    var makeBounds = modelTools[12];
    var geometry = makeBounds(files, strings, exportTools[7], exportTools[8], exportTools[9],
        codec[0], modelTools[10]);
    var sampleShape = modelTools[1][1];
    var materialize = geometry[1];

    // EN: Keep the original shape tween after materializing its two inputs.
    // RU: Использовать прежнее вычисление промежуточной фигуры после чтения двух контуров.
    var samples = function(before, after, phase, fallback) {
        var left = materialize(before);
        var right = materialize(after);
        return sampleShape(before, after, phase, fallback);
    };
    var sampler = makeTween(model, samples, modelTools[1][2]);
    var movie = makeMovie(model);
    var frameScripts = makeActions(model);
    var symbols = makeSymbols(model, geometry[0], modelTools[11]);
    var groups = makeGroups(model, geometry[0]);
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
        var result = compileFrame(scene[2][frame]);
        if (result[0]) {
            actions[frame] = result[0];
        } else {
            failure = "Frame " + frame + " " + result[1];
        }
        index = index + 1;
    }
    var parts = false;
    if (!failure) {
        var scripts = compileClips(model, scene, compileFrame);
        failure = scripts[0];
        actions.clips = scripts[1];
    }
    if (!failure) {
        exportTools[4] = bitmap;
        var path = codec[3];
        var plan = compile(model, scene, exportTools, actions, focus, path);
        if (plan) {
            var link = exportTools[7];
            var linked = link(files, strings, exportTools[8], exportTools[9], plan, !uncompressed * 1);
            parts = linked[0];
            failure = linked[1];
        } else {
            failure = "Could not plan the frozen scene";
        }
    }
    return [parts, failure];
};


// EN: Capture the same compiler factories for the test and export workers.
// RU: Скопировать одни фабрики компиляции для предпросмотра и экспорта.
desktopSVGMovieTools = function(cache) {
    var model = [_root.desktopSVGModel, [_root.desktopSVGTimeline, _root.desktopSVGShapeTween,
        [_root.desktopSVGShapeResample, _root.desktopSVGPolygons, _root.desktopSVGContourSamples]], _root.desktopSVGTween,
        _root.desktopSVGMovie, _root.desktopSVGSymbols, _root.desktopSWFMovie,
        [_root.desktopSVGGroups, [_root.desktopSVGCodec, _root.desktopSVGCodecPaint], _root.desktopSVGSceneFile,
            _root.desktopSVGFrameModel, _root.desktopCompileFrame,
            [_root.desktopSVGSceneRead, _root.desktopSVGSceneRecordRead], _root.desktopSVGClipActions],
        _root.desktopSVGClipTimeline];
    model[8] = cache;
    model[9] = _root.desktopCheckedFrameActions;
    model[10] = _root.desktopSVGBounds;
    model[11] = _root.desktopSVGRegistration;
    model[12] = _root.desktopSWFBounds;
    var encode = [_root.desktopSWFShape, _root.desktopSWFRecords, _root.desktopSWFAssets,
        _root.desktopSWFImage, false, _root.desktopSWFTimeline, _root.desktopSWFCentering,
        _root.desktopSWFLink];
    encode[8] = _root.desktopSWFLinkText;
    encode[9] = _root.desktopSWFLinkTransfer;
    return [model, encode];
};


// EN: Compile and create path using the selected framing. Only the worker opens the new file.
// RU: Собрать фильм выбранного формата. Новый файл path открывает только поток сборки.
asinc function writeDesktopSVGMovie(path, source, build, tools, uncompressed) {
    var built = build(source, tools[0], tools[1], vfs, String, flash.display.BitmapData, 0, uncompressed);
    var parts = built[0];
    var size = 0;
    if (parts) {
        var file = vfs.open(path, "wx");
        var at = 0;
        var valid = true;
        while (valid * Math.max(0, parts.length - at)) {
            var part = parts[at];
            var count = file.write(part);
            valid = !(count - part.length);
            size = size + part.length;
            at = at + 1;
        }
        var flushed = file.flush();
        var closed = file.close();
        size = size * valid * !!flushed * !!closed;
    }
    var outcome = size;
    if (built[1]) {
        outcome = "!" + built[1];
    }
    return outcome;
}


// EN: Admit one explicit export in document order; retain later edits in the editor.
// RU: Принять один явный экспорт по порядку правок и сохранить последующие правки.
exportDesktopSVGMovie = function(editor, path, uncompressed) {
    var suffix = path.substr(Math.max(0, path.length - 4));
    if (Math.max(0, path.length - 4) * !suffix.indexOf(".swf") * !editor.sceneExport) {
        editor.sceneExport = true;
        editor.sceneNotice = "Exporting SWF";
        var queued = _root.queueDesktopEditorJob(editor, ["movieSnapshot"], function(reply) {
            var task = _root.writeDesktopSVGMovie(path, reply[2], _root.buildDesktopSVGMovie,
                _root.desktopSVGMovieTools(editor.frameActions), !!uncompressed);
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
