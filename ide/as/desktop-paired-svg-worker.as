// Copyright (c) 2026 bhgv
// EN: Run one sleeping system thread for each live SVG document.
// RU: Запускать по одному ожидающему системному потоку на живой SVG-документ.


// EN: Start the pane worker with copied factories and an ordered file snapshot.
// RU: Запустить поток панели со скопированными функциями и снимком файла.
startDesktopSVG = function(editor, source) {
    var command = false;
    var response = false;
    var work = asinc function(builders, operations, nativeGeometry, scene) {
        var prepare = builders[7];
        var run = prepare(builders, operations, nativeGeometry, scene);
        var sequence = 0;
        while (true) {
            var job = command;
            if (!!job * Math.max(0, job[0] - sequence)) {
                sequence = job[0];
                // EN: The private job retains the request through run.
                // RU: Частная задача удерживает запрос до выхода из run.
                command = false;
                response = run(job);
            } else {
                var wake = Async.wait();
            }
        }
    };
    editor.sequence = 0;
    editor.movieTicket = 0;
    editor.send = function(message) {
        command = message;
    };
    var observed = response.onChangeVarAsinc(function(previous, current) {
        if (!!current * !editor.closed * !!editor.pending * !(editor.sequence - current[0])) {
            response = false;
            var job = editor.pending;
            editor.pending = false;
            if (job[1]) {
                var callback = job[1];
                var received = callback(current);
            } else {
                var applied = _root.applyDesktopSVG(editor, current);
            }
            var next = _root.sendDesktopEditorJob(editor);
            var preview = _root.pumpDesktopSVGOnion(editor);
        }
    });
    var at = 0;
    var opening = [];
    while (Math.max(0, source.length - at)) {
        var part = source.substr(at, 16384);
        at = at + part.length;
        var queued = opening.push([["load", part, !(at - source.length)], false]);
    }
    editor.queue = opening.concat(editor.queue);
    editor.task = work([_root.desktopSVGModel, _root.desktopSVGCodec, _root.desktopSVGPrimitives,
        _root.desktopSVGCamera, _root.desktopSVGSelection, _root.desktopSVGNodes, _root.desktopSVGNames,
        _root.desktopSVGDocument],
        [_root.desktopSVGTools, _root.desktopSVGGesture, _root.desktopSVGBrush, _root.desktopSVGPlan,
            _root.desktopSVGCommands,
            [_root.desktopSVGMerge, _root.desktopSVGStrip, _root.desktopSVGClipContour, _root.desktopSVGClipEdge,
                _root.desktopSVGMergeFills],
            [_root.desktopSVGAlign, _root.desktopSVGBoolean, _root.desktopSVGEdgeParameters, _root.desktopSVGBooleanRings,
                _root.desktopSVGSymbolEdit, _root.desktopSVGStyle, _root.desktopSVGCodecPaint,
                [_root.desktopSVGBooleanCoverage, _root.desktopBrushGrid, _root.desktopSVGBooleanTrace]]],
        [_root.desktopSVGBounds, _root.desktopSVGAnchor, _root.desktopSVGTransform, _root.desktopSVGCapsule,
            [_root.desktopSVGPathPlan, _root.desktopSVGOnionModel], _root.desktopSVGSelectionHints,
            [_root.desktopSVGNodeMutation, _root.desktopSVGTransformPoint, _root.desktopSVGPicker, _root.desktopSVGMarquee,
                _root.desktopSVGJoinEnds, _root.desktopSVGPathPen],
            [_root.desktopSVGNodeArms, _root.desktopSVGReflectHandle, _root.desktopSVGNodeCut, _root.desktopSVGNodeMotion,
                _root.desktopSVGPolygons, _root.desktopSVGInside, _root.desktopSVGContourHit]],
        [[_root.desktopSVGTimeline, _root.desktopSVGShapeTween,
            [_root.desktopSVGShapeResample, _root.desktopSVGPolygons, _root.desktopSVGContourSamples]],
            _root.desktopSVGSceneLimits, _root.desktopSVGSymbols,
            _root.desktopSVGSceneCover, _root.desktopSVGSceneFile, [_root.desktopSVGLayerActions, _root.desktopSVGKeyRetime],
            [_root.desktopSVGLibraryActions, _root.desktopSVGLibraryPlace,
                [_root.desktopSVGClipModel, _root.desktopSVGClipProperties, _root.desktopSVGClipClipboard,
                    _root.desktopSVGClipTimeline, _root.desktopSVGAssetFrames, _root.desktopSVGLibraryRemove]],
            [_root.desktopSVGClipboardModel, _root.desktopSVGTween, _root.desktopSVGMovie,
                _root.desktopSVGGroups, _root.desktopSVGAssetOrder, _root.desktopSVGFrameModel,
                [_root.desktopSVGSceneRead, _root.desktopSVGSceneRecordRead], _root.desktopSVGFrameLabels]]);
    var watched = editor.task.onDone(function(result) {
        editor.task = false;
        editor.pending = false;
        var removed = response.onChangeVarAsinc(null);
        if (!editor.closed) {
            var failed = _root.desktopEditorError(editor, "SVG editor stopped");
        }
    });
    var sent = _root.sendDesktopEditorJob(editor);
};
