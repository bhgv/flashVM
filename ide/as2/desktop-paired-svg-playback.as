// Copyright (c) 2026 bhgv
// EN: Play authored timeline frames on a dedicated timer without advancing the editor SWF.
// RU: Показывать кадры авторского таймлайна по своему таймеру без продвижения SWF редактора.


// EN: Retire any timer belonging to this pane's current preview.
// RU: Освободить таймер текущего просмотра панели.
stopDesktopSVGPlayback = function(editor) {
    editor.scenePlaying = false;
    if (editor.sceneTimer) {
        var cleared = clearTimeout(editor.sceneTimer);
        editor.sceneTimer = false;
    }
};


// EN: Wait one authored interval after a rendered exposure, then seek
// the same pane by worker message. The owner never accumulates pending seeks.
// RU: Выждать интервал с частотой сцены после показа экспозиции и поставить
// переход в очередь потока панели. Запросы перехода не накапливаются.
scheduleDesktopSVGPlayback = function(editor) {
    if (editor.scenePlaying * !editor.sceneTimer * !editor.closed) {
        editor.sceneTimer = setTimeout(function() {
            editor.sceneTimer = false;
            if (editor.scenePlaying * !editor.closed) {
                var view = editor.frame[9];
                var next = (view[0] + 1) * Math.max(0, Math.min(1, view[4] - view[0])) +
                    !Math.max(0, view[4] - view[0]);
                var revealed = _root.revealDesktopSVGTimelineFrame(editor, next);
                var moved = _root.queueDesktopEditorJob(editor, ["scene", "seek", next], false);
            }
        }, 1000 / editor.frame[9][11][0]);
    }
};
