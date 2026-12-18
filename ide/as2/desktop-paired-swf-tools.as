// Copyright (c) 2026 bhgv
// EN: Capture scene and SWL builders for detached workers.
// RU: Передавать сборщики сцены и SWL в отдельные рабочие потоки.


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
    model[14] = [_root.overlayDesktopMovieDrafts, _root.desktopFrameTextBytes];
    var encode = [_root.desktopSWFShape, _root.desktopSWFRecords, _root.desktopSWFAssets,
        _root.desktopSWFImage, false, _root.desktopSWFTimeline, _root.desktopSWFCentering,
        _root.desktopSWFLink];
    encode[8] = _root.desktopSWFLinkText;
    encode[9] = _root.desktopSWFLinkTransfer;
    encode[10] = _root.desktopSWFClipPlan;
    encode[11] = _root.desktopSWFExposureChanges;
    return [model, encode];
};
