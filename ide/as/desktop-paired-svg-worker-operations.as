// Copyright (c) 2026 bhgv
// EN: Collect the editing factories copied into the SVG worker.
// RU: Собрать функции редактирования, передаваемые в поток SVG.


// EN: Copy ordered reducer, artwork, geometry and style factories at worker startup.
// RU: Скопировать функции команд, фигур, геометрии и оформления при запуске потока.
desktopSVGWorkerOperations = function() {
    var merge = [_root.desktopSVGMerge, _root.desktopSVGStrip, _root.desktopSVGClipContour,
        _root.desktopSVGClipEdge, _root.desktopSVGMergeFills];
    var booleanGeometry = [_root.desktopSVGBooleanCoverage, _root.desktopBrushGrid, _root.desktopSVGBooleanTrace];
    var objects = [_root.desktopSVGAlign, _root.desktopSVGBoolean, _root.desktopSVGEdgeParameters,
        _root.desktopSVGBooleanRings, _root.desktopSVGSymbolEdit, _root.desktopSVGStyle,
        _root.desktopSVGCodecPaint, booleanGeometry];
    var construction = [_root.desktopSVGNumeric, _root.desktopSVGSnap, _root.desktopSVGSceneCommands,
        _root.desktopSVGSnapGeometry, _root.moveDesktopSVGPivot, _root.desktopSVGGestureEdits,
        _root.desktopSVGSnapTargets, _root.desktopSVGRegistration];
    construction[8] = [_root.desktopSVGRotationHandle, _root.desktopSVGObjectPick];
    var tools = [_root.desktopSVGTools, _root.desktopSVGGesture, _root.desktopSVGBrush, _root.desktopSVGPlan,
        _root.desktopSVGCommands, merge, objects, construction];
    tools[9] = _root.desktopSVGAffine;
    tools[10] = _root.desktopSVGDrawingDrag;
    return tools;
};
